/*
   +----------------------------------------------------------------------+
   | Native coroutines: scheduler and request coroutines                  |
   +----------------------------------------------------------------------+
*/

#include "php.h"
#include "php_coro.h"

#ifdef PHP_COROUTINE

#include "zend_globals.h"
#include "zend_call_stack.h"
#include "zend_signal.h"
#include "TSRM.h"

#include <errno.h>
#include <pthread.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

#ifdef __SANITIZE_ADDRESS__
/* AddressSanitizer tracks "the current stack" itself: tell it about every stack switch (same calls as
 * zend_fibers.c), otherwise it reports the frames on a coroutine stack as stack-buffer-overflow. */
#include <sanitizer/asan_interface.h>
#endif
#include <unistd.h>

#if defined(__CET__) && (__CET__ & 2)
# error "native coroutines do not support CET shadow stacks yet"
#endif

ZEND_TSRMLS_CACHE_EXTERN()

/* ---- machine context switch: the assembler from Zend/asm (boost.context), same ABI as zend_fibers.c ---- */

typedef struct {
	void *handle;	/* saved context of whoever jumped to us */
	void *data;		/* what it passed: the php_coro it was running */
} co_xfer;

extern void *make_fcontext(void *sp, size_t size, void (*fn)(co_xfer));
extern ZEND_INDIRECT_RETURN co_xfer jump_fcontext(void *to, void *data);

/* ---- data ---- */

enum { CO_READY = 1, CO_RUNNING, CO_WAITING, CO_DEAD };

/* One (coroutine, fd) pair being waited on. The records of one wait live in an array on the waiting
 * coroutine's own stack, which stays valid while it is suspended. */
typedef struct co_wait co_wait;
struct co_wait {
	php_coro *co;
	co_wait *next;				/* other waiters of the same fd */
	int fd;
	int idx;					/* position in the caller's php_coro_waitfd array */
	uint32_t events;
	uint32_t revents;
};

struct _php_coro {
	void *handle;				/* where to resume it while it is not running */
	void *rc;					/* its TSRM context */
	char *map;					/* mmap'ed region including the guard page */
	size_t map_size;
	char *stack_lo;				/* lowest usable stack address */
	size_t stack_size;
	php_coro_fn fn;
	void *arg;
	uint64_t id;
	uint64_t gen;				/* bumped on every wake-up */
	size_t timer_index;
	uint64_t timer_gen;
	bool timer_armed;
	int state;
	int wake_reason;
	bool sleep_interruptible;
	bool poll_interruptible;
	bool io_interruptible;
	php_coro *next;				/* ready queue */
	php_coro *wake_next;		/* list of coroutines to wake after one batch of poller events */
	bool wake_queued;
	php_coro_io_cancel_callback io_cancel_callback;
	void *io_cancel_arg;
	co_wait *waits;				/* what it is waiting on while WAITING */
	int nwaits;
};

typedef struct co_fdent {
	int fd;
	uint64_t generation; /* invalidates poll events collected before close/reuse */
	co_wait *waiters;
	bool registered;			/* known to the poller */
	uint32_t armed;				/* events registered */
	php_coro_watch_cb watch_cb;
	void *watch_arg;
	uint32_t watch_events;
} co_fdent;

typedef struct {
	int64_t at;					/* CLOCK_MONOTONIC, ns */
	php_coro *co;
	uint64_t gen;
} co_timer;

/* Everything below is plain static memory on purpose, see php_coro.h. */
static bool co_inited;
static bool co_forked;				/* we are in a child created by fork(): the epoll instance is shared with the parent */
static bool co_atfork_done;
static pthread_t co_thread;
static void *co_primary_rc;
static php_coro co_sched;			/* stands for the scheduler's own context */
static php_coro *co_cur;
static php_coro *co_ready_head, *co_ready_tail;
static size_t co_live;
static size_t co_nwatch;
static bool co_stop;
static bool co_running;
static size_t co_stack_size = PHP_CORO_DEFAULT_STACK_SIZE;
static uint64_t co_next_id = 1;
static php_coro_stats co_stats;

static php_poll_ctx *co_poll;
static co_fdent **co_fdtab;
static size_t co_fdtab_len;

static co_timer *co_heap;
static size_t co_heap_len, co_heap_cap;

static void **co_pool;
static size_t co_pool_len, co_pool_cap;

/* ---- time ---- */

static int64_t co_now_ns(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (int64_t) ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

/* ---- ready queue ---- */

static void co_ready_push(php_coro *c)
{
	c->next = NULL;
	if (co_ready_tail) {
		co_ready_tail->next = c;
	} else {
		co_ready_head = c;
	}
	co_ready_tail = c;
}

static php_coro *co_ready_pop(void)
{
	php_coro *c = co_ready_head;

	if (c) {
		co_ready_head = c->next;
		if (!co_ready_head) {
			co_ready_tail = NULL;
		}
		c->next = NULL;
	}
	return c;
}

/* ---- timer min-heap (each coroutine owns at most one indexed timer) ---- */

static void co_timer_set_index(const co_timer *timer, size_t index)
{
	if (timer->co->timer_armed && timer->co->timer_gen == timer->gen) {
		timer->co->timer_index = index;
	}
}

static void co_timer_swap(size_t a, size_t b)
{
	co_timer timer = co_heap[a];
	co_heap[a] = co_heap[b];
	co_heap[b] = timer;
	co_timer_set_index(&co_heap[a], a);
	co_timer_set_index(&co_heap[b], b);
}

static void co_timer_sift_up(size_t index)
{
	while (index > 0) {
		size_t parent = (index - 1) / 2;
		if (co_heap[parent].at <= co_heap[index].at) {
			break;
		}
		co_timer_swap(parent, index);
		index = parent;
	}
}

static void co_timer_sift_down(size_t index)
{
	for (;;) {
		size_t left = 2 * index + 1, right = left + 1, smallest = index;
		if (left < co_heap_len && co_heap[left].at < co_heap[smallest].at) {
			smallest = left;
		}
		if (right < co_heap_len && co_heap[right].at < co_heap[smallest].at) {
			smallest = right;
		}
		if (smallest == index) {
			break;
		}
		co_timer_swap(index, smallest);
		index = smallest;
	}
}

static void co_timer_remove_at(size_t index)
{
	co_timer removed;
	size_t last;

	if (index >= co_heap_len) {
		return;
	}
	removed = co_heap[index];
	last = --co_heap_len;
	if (removed.co->timer_armed && removed.co->timer_gen == removed.gen) {
		removed.co->timer_armed = false;
	}
	if (index == last) {
		return;
	}
	co_heap[index] = co_heap[last];
	co_timer_set_index(&co_heap[index], index);
	if (index > 0 && co_heap[index].at < co_heap[(index - 1) / 2].at) {
		co_timer_sift_up(index);
	} else {
		co_timer_sift_down(index);
	}
}

static bool co_timer_push(int64_t at, php_coro *c)
{
	if (c->timer_armed) {
		return false;
	}
	if (co_heap_len == co_heap_cap) {
		size_t cap = co_heap_cap ? co_heap_cap * 2 : 64;
		co_timer *h = realloc(co_heap, cap * sizeof(*h));

		if (!h) {
			return false;
		}
		co_heap = h;
		co_heap_cap = cap;
	}

	size_t index = co_heap_len++;
	co_heap[index] = (co_timer) { at, c, c->gen };
	c->timer_index = index;
	c->timer_gen = c->gen;
	c->timer_armed = true;
	co_timer_sift_up(index);
	return true;
}

static void co_timer_cancel(php_coro *c)
{
	size_t index;

	if (!c || !c->timer_armed) {
		return;
	}
	index = c->timer_index;
	if (index < co_heap_len && co_heap[index].co == c && co_heap[index].gen == c->timer_gen) {
		co_timer_remove_at(index);
		return;
	}
	for (index = 0; index < co_heap_len; index++) {
		if (co_heap[index].co == c && co_heap[index].gen == c->timer_gen) {
			co_timer_remove_at(index);
			return;
		}
	}
	c->timer_armed = false;
}

static void co_timer_pop(void)
{
	co_timer_remove_at(0);
}

static bool co_timer_stale(const co_timer *t)
{
	return t->gen != t->co->gen || t->co->state != CO_WAITING;
}

/* ---- fd table ---- */

static co_fdent *co_fd_get(int fd, bool create)
{
	if (fd < 0 || (unsigned int) fd >= PHP_CORO_MAX_TRACKED_FD) {
		return NULL;
	}
	if ((size_t) fd >= co_fdtab_len) {
		if (!create) {
			return NULL;
		}
		size_t len = co_fdtab_len ? co_fdtab_len : 64;

		while (len <= (size_t) fd) {
			len *= 2;
		}
		co_fdent **t = realloc(co_fdtab, len * sizeof(*t));

		if (!t) {
			return NULL;
		}
		memset(t + co_fdtab_len, 0, (len - co_fdtab_len) * sizeof(*t));
		co_fdtab = t;
		co_fdtab_len = len;
	}
	if (!co_fdtab[fd] && create) {
		co_fdtab[fd] = calloc(1, sizeof(co_fdent));
		if (co_fdtab[fd]) {
			co_fdtab[fd]->fd = fd;
		}
	}
	return co_fdtab[fd];
}

/* Bring the poller's registration of e in line with what is wanted. Entries are never freed, because the
 * poller may still hand out a pointer to one in the batch of events being dispatched. */
static bool co_fd_sync(co_fdent *e)
{
	uint32_t want = e->watch_cb ? e->watch_events : 0;

	for (co_wait *w = e->waiters; w; w = w->next) {
		want |= w->events;
	}
	want &= (PHP_POLL_READ | PHP_POLL_WRITE);

	if (want == 0) {
		if (e->registered) {
			(void) php_poll_remove(co_poll, e->fd);
			e->registered = false;
		}
		e->armed = 0;
		return true;
	}
	if (e->registered && e->armed == want) {
		return true;
	}

	zend_result r;

	if (e->registered) {
		r = php_poll_modify(co_poll, e->fd, want, e);
		if (r == FAILURE) {
			/* the kernel dropped it (the fd was closed and the number reused) */
			r = php_poll_add(co_poll, e->fd, want, e);
		}
	} else {
		r = php_poll_add(co_poll, e->fd, want, e);
		if (r == FAILURE) {
			r = php_poll_modify(co_poll, e->fd, want, e);
		}
	}
	if (r == FAILURE) {
		e->registered = false;
		e->armed = 0;
		return false;
	}
	e->registered = true;
	e->armed = want;
	return true;
}

/* Remove every wait of c from the fd lists, and let the poller drop registrations nobody needs any more. */
static void co_waits_unlink(php_coro *c)
{
	for (int i = 0; i < c->nwaits; i++) {
		co_wait *w = &c->waits[i];
		co_fdent *e = co_fd_get(w->fd, false);

		if (!e) {
			continue;
		}
		for (co_wait **pp = &e->waiters; *pp; pp = &(*pp)->next) {
			if (*pp == w) {
				*pp = w->next;
				break;
			}
		}
		w->next = NULL;
		co_fd_sync(e);
	}
	c->waits = NULL;
	c->nwaits = 0;
}

/* ---- TSRM context pool ---- */

static void *co_rc_acquire(void)
{
	if (co_pool_len) {
		return co_pool[--co_pool_len];
	}

	HashTable *ini_directives = EG(ini_directives);

	if (ini_directives) {
		zend_ini_copy_source_begin(ini_directives);
	}
	void *rc = tsrm_ctx_new();
	zend_ini_copy_source_end();

	if (rc) {
		co_stats.contexts_created++;
	}
	return rc;
}

static bool co_rc_init_signal_context(void *rc)
{
#ifdef ZEND_SIGNALS
	void *current_rc = tsrm_ctx_current();
	sigset_t set, oldset;

	if (!current_rc) {
		return false;
	}
	sigemptyset(&set);
#ifdef SIGQUIT
	sigaddset(&set, SIGQUIT);
#endif
	if (sigprocmask(SIG_BLOCK, &set, &oldset) != 0) {
		return false;
	}

	tsrm_ctx_switch(rc);
	zend_signal_context_init();
	tsrm_ctx_switch(current_rc);

	if (sigprocmask(SIG_SETMASK, &oldset, NULL) != 0) {
		return false;
	}
#else
	(void) rc;
#endif
	return true;
}

static void co_rc_release(void *rc)
{
	if (co_pool_len == co_pool_cap) {
		size_t cap = co_pool_cap ? co_pool_cap * 2 : 16;
		void **p = realloc(co_pool, cap * sizeof(*p));

		if (!p) {
			/* cannot keep it: free it. We are on the scheduler stack, under the primary context. */
			(void) tsrm_ctx_free(rc);
			return;
		}
		co_pool = p;
		co_pool_cap = cap;
	}
	co_pool[co_pool_len++] = rc;
}

/* ---- stacks ---- */

/* A finished coroutine hands its mapping to this pool instead of unmapping it, and the next coroutine takes it
 * back. A fresh mapping is expensive: the first touch of a new stack faults its pages in (with transparent
 * huge pages enabled that is a 2 MiB page the kernel has to zero first), and FPM pays that once per request
 * because every request is a new coroutine. A pooled stack is not cleared: like the native stack of an
 * ordinary FPM worker it just keeps whatever frames the previous request left behind. The guard page stays
 * in place. Mappings beyond PHP_CORO_STACK_POOL_SIZE are unmapped, which bounds what a worker keeps this way.
 * The stack size is fixed by php_coro_init() and the pool is emptied by php_coro_shutdown(), so a pooled
 * mapping always has the size being asked for. */
typedef struct {
	void *map;
	size_t map_size;
	char *stack_lo;
	size_t stack_size;
} co_stack_slot;

static co_stack_slot *co_stack_pool;
static size_t co_stack_pool_len, co_stack_pool_cap;

static bool co_stack_size_round(size_t requested, size_t *rounded, size_t *page_size)
{
	long page_value = sysconf(_SC_PAGESIZE);
	if (page_value <= 0) {
		return false;
	}
	const size_t page = (size_t) page_value;
	if (requested == 0 || requested > SIZE_MAX - (page - 1)) {
		return false;
	}
	const size_t size = ((requested + page - 1) / page) * page;
	if (size > SIZE_MAX - page) {
		return false;
	}
	*rounded = size;
	if (page_size) {
		*page_size = page;
	}
	return true;
}

static bool co_stack_alloc(php_coro *c, size_t size)
{
	size_t page;
	if (!co_stack_size_round(size, &size, &page)) {
		return false;
	}

	if (co_stack_pool_len) {
		co_stack_slot *s = &co_stack_pool[--co_stack_pool_len];

		c->map = s->map;
		c->map_size = s->map_size;
		c->stack_lo = s->stack_lo;
		c->stack_size = s->stack_size;
		co_stats.stacks_reused++;
		return true;
	}

	const size_t total = size + page;	/* one guard page at the low end */
	void *p = mmap(NULL, total, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK | MAP_NORESERVE, -1, 0);

	if (p == MAP_FAILED) {
		return false;
	}
	if (mprotect(p, page, PROT_NONE) != 0) {
		munmap(p, total);
		return false;
	}
	c->map = p;
	c->map_size = total;
	c->stack_lo = (char *) p + page;
	c->stack_size = size;
	co_stats.stacks_created++;
	return true;
}

static void co_stack_release(php_coro *c)
{
#ifdef __SANITIZE_ADDRESS__
	/* Clear the shadow before the mapping is handed to the next coroutine (or unmapped). */
	__asan_unpoison_memory_region(c->map, c->map_size);
#endif
	if (co_stack_pool_len < PHP_CORO_STACK_POOL_SIZE) {
		if (co_stack_pool_len == co_stack_pool_cap) {
			size_t cap = co_stack_pool_cap ? co_stack_pool_cap * 2 : PHP_CORO_STACK_POOL_SIZE;
			co_stack_slot *p = realloc(co_stack_pool, cap * sizeof(*p));

			if (!p) {
				goto unmap;
			}
			co_stack_pool = p;
			co_stack_pool_cap = cap;
		}
		co_stack_pool[co_stack_pool_len++] = (co_stack_slot) { c->map, c->map_size, c->stack_lo, c->stack_size };
		return;
	}
unmap:
	munmap(c->map, c->map_size);
}

static void co_stack_pool_drain(void)
{
	while (co_stack_pool_len) {
		co_stack_slot *s = &co_stack_pool[--co_stack_pool_len];

		munmap(s->map, s->map_size);
	}
	free(co_stack_pool);
	co_stack_pool = NULL;
	co_stack_pool_cap = 0;
}

/* The request that runs on this stack must see this stack's limits, not the thread's. */
static void co_set_stack_limit(const php_coro *c)
{
#ifdef ZEND_CHECK_STACK_LIMIT
	void *top = c->stack_lo + c->stack_size;

	switch (EG(max_allowed_stack_size)) {
		case ZEND_MAX_ALLOWED_STACK_SIZE_UNCHECKED:
			EG(stack_base) = (void *) 0;
			EG(stack_limit) = (void *) 0;
			break;
		case ZEND_MAX_ALLOWED_STACK_SIZE_DETECT:
			EG(stack_base) = top;
			EG(stack_limit) = zend_call_stack_limit(top, c->stack_size, EG(reserved_stack_size));
			break;
		default: {
			size_t size = (size_t) EG(max_allowed_stack_size);

			if (size > c->stack_size) {
				size = c->stack_size;
			}
			EG(stack_base) = top;
			EG(stack_limit) = zend_call_stack_limit(top, size, EG(reserved_stack_size));
			break;
		}
	}
#else
	(void) c;
#endif
}

/* ---- switching ---- */

/* Suspend `from` and run `to`. TSRM is switched first, so by the time `to` runs (and when `from` is resumed
 * later by somebody doing the same) EG() and every thread-local engine variable already describe its own
 * request. No other state needs to be saved: each request has its own EG. */
static void co_transfer(php_coro *from, php_coro *to)
{
	const int saved_errno = errno;

	co_stats.switches++;
	if (from->rc != to->rc) {
		tsrm_ctx_switch(to->rc);
	}

#ifdef __SANITIZE_ADDRESS__
	void *fake_stack = NULL;
	__sanitizer_start_switch_fiber(from->state != CO_DEAD ? &fake_stack : NULL, to->stack_lo, to->stack_size);
#endif
	co_xfer x = jump_fcontext(to->handle, from);

	/* Resumed. Whoever jumped here passed itself; its handle is where it has to be resumed. */
	php_coro *resumer = (php_coro *) x.data;
	resumer->handle = x.handle;
#ifdef __SANITIZE_ADDRESS__
	__sanitizer_finish_switch_fiber(fake_stack, (const void **) &resumer->stack_lo, &resumer->stack_size);
#endif
	errno = saved_errno;
}

static ZEND_NORETURN void co_trampoline(co_xfer x)
{
	php_coro *self = co_cur;

	php_coro *resumer = (php_coro *) x.data;
	resumer->handle = x.handle;
#ifdef __SANITIZE_ADDRESS__
	__sanitizer_finish_switch_fiber(NULL, (const void **) &resumer->stack_lo, &resumer->stack_size);
#endif
	co_set_stack_limit(self);

	self->fn(self->arg);

	self->state = CO_DEAD;
	co_transfer(self, &co_sched);
	abort();	/* a dead coroutine is never resumed */
}

/* ---- waking and parking ---- */

static void co_wake(php_coro *c, int reason)
{
	if (c->state != CO_WAITING) {
		return;
	}
	co_timer_cancel(c);
	c->gen++;
	c->wake_reason = reason;
	if (c->nwaits) {
		co_waits_unlink(c);
	}
	c->state = CO_READY;
	co_ready_push(c);
}

static int co_park(php_coro *me, int timeout_ms)
{
	me->state = CO_WAITING;
	if (timeout_ms >= 0 && !co_timer_push(co_now_ns() + (int64_t) timeout_ms * 1000000LL, me)) {
		/* cannot arm the timer: do not wait for something that will never wake us */
		me->state = CO_RUNNING;
		if (me->nwaits) {
			co_waits_unlink(me);
		}
		return PHP_CORO_ERROR;
	}
	co_transfer(me, &co_sched);
	return me->wake_reason;
}

static void co_reap(php_coro *c)
{
	co_timer_cancel(c);
	co_stack_release(c);
	co_rc_release(c->rc);
	co_live--;
	co_stats.finished++;
	free(c);
}

static void co_resume(php_coro *t)
{
	co_cur = t;
	t->state = CO_RUNNING;
	co_transfer(&co_sched, t);
	co_cur = NULL;

	if (t->state == CO_DEAD) {
		co_reap(t);
	}
}

/* ---- fork ---- */

/* A forked child shares the parent's epoll instance (same open file description). Anything it did to it,
 * epoll_ctl(DEL) in a close() hook above all, would silently change what the PARENT is waiting for. So the
 * child never touches the poller and never yields; it keeps running as an ordinary process. proc_open() and
 * popen() children exec() almost immediately, which is the case this exists for. */
static void co_atfork_child(void)
{
	co_forked = true;
}

/* ---- public: lifecycle ---- */

PHPAPI bool php_coro_init(size_t stack_size)
{
	if (co_inited) {
		return pthread_equal(pthread_self(), co_thread)
			&& !co_cur && tsrm_ctx_current() == co_primary_rc;
	}
	if (!tsrm_ctx_current()) {
		return false;
	}

	size_t stack_size_rounded;
	const size_t requested_stack_size = stack_size ? stack_size : PHP_CORO_DEFAULT_STACK_SIZE;
	if (!co_stack_size_round(requested_stack_size, &stack_size_rounded, NULL)) {
		return false;
	}

	php_poll_backend_type backend = php_poll_is_backend_available(PHP_POLL_BACKEND_EPOLL)
		? PHP_POLL_BACKEND_EPOLL : PHP_POLL_BACKEND_AUTO;

	co_poll = php_poll_create(backend, PHP_POLL_FLAG_PERSISTENT);
	if (!co_poll || php_poll_init(co_poll) == FAILURE) {
		if (co_poll) {
			php_poll_destroy(co_poll);
			co_poll = NULL;
		}
		return false;
	}

	memset(&co_stats, 0, sizeof(co_stats));
	co_primary_rc = tsrm_ctx_current();
	memset(&co_sched, 0, sizeof(co_sched));
	co_sched.rc = co_primary_rc;
	co_sched.state = CO_RUNNING;
	co_thread = pthread_self();
	co_stack_size = stack_size_rounded;
	co_cur = NULL;
	co_stop = false;
	co_forked = false;
	if (!co_atfork_done) {
		co_atfork_done = (pthread_atfork(NULL, NULL, co_atfork_child) == 0);
	}
	co_inited = true;
	return true;
}

PHPAPI void php_coro_shutdown(void)
{
	if (!co_inited || !pthread_equal(pthread_self(), co_thread)
		|| co_running || co_cur || co_live || tsrm_ctx_current() != co_primary_rc) {
		return;
	}
	while (co_pool_len) {
		(void) tsrm_ctx_free(co_pool[--co_pool_len]);
	}
	free(co_pool);
	co_pool = NULL;
	co_pool_cap = 0;
	co_stack_pool_drain();

	for (size_t i = 0; i < co_fdtab_len; i++) {
		free(co_fdtab[i]);
	}
	free(co_fdtab);
	co_fdtab = NULL;
	co_fdtab_len = 0;

	free(co_heap);
	co_heap = NULL;
	co_heap_len = co_heap_cap = 0;

	php_poll_destroy(co_poll);
	co_poll = NULL;
	co_nwatch = 0;
	co_inited = false;
}

PHPAPI php_coro *php_coro_spawn(php_coro_fn fn, void *arg)
{
	if (!co_inited || !pthread_equal(pthread_self(), co_thread)) {
		return NULL;
	}

	php_coro *c = calloc(1, sizeof(*c));

	if (!c) {
		return NULL;
	}
	c->rc = co_rc_acquire();
	if (!c->rc) {
		free(c);
		return NULL;
	}
	if (!co_rc_init_signal_context(c->rc)) {
		co_rc_release(c->rc);
		free(c);
		return NULL;
	}
	if (!co_stack_alloc(c, co_stack_size)) {
		co_rc_release(c->rc);
		free(c);
		return NULL;
	}
	c->handle = make_fcontext(c->stack_lo + c->stack_size, c->stack_size, co_trampoline);
	c->fn = fn;
	c->arg = arg;
	c->id = co_next_id++;
	c->state = CO_READY;
	co_ready_push(c);

	co_live++;
	co_stats.spawned++;
	if (co_live > co_stats.max_live) {
		co_stats.max_live = co_live;
	}
	return c;
}

/* ---- public: scheduler ---- */

static void co_interrupt_one_wait(void)
{
	php_coro *target = NULL;
	int64_t earliest = INT64_MAX;

	for (size_t i = 0; i < co_heap_len; i++) {
		co_timer *timer = &co_heap[i];
		php_coro *c = timer->co;
		if (timer->gen == c->gen && c->state == CO_WAITING
				&& (c->sleep_interruptible || c->poll_interruptible || c->io_interruptible)
				&& timer->at < earliest) {
			earliest = timer->at;
			target = c;
		}
	}
	if (!target) {
		for (size_t i = 0; i < co_fdtab_len && !target; i++) {
			co_fdent *entry = co_fdtab[i];
			for (co_wait *wait = entry ? entry->waiters : NULL; wait; wait = wait->next) {
				if (wait->co->state == CO_WAITING
						&& (wait->co->poll_interruptible || wait->co->io_interruptible)) {
					target = wait->co;
					break;
				}
			}
		}
	}
	if (target) {
		co_wake(target, PHP_CORO_SIGNAL);
	}
}

static void co_fire_timers(int64_t now)
{
	while (co_heap_len) {
		co_timer t = co_heap[0];

		if (co_timer_stale(&t)) {
			co_timer_pop();
			continue;
		}
		if (t.at > now) {
			break;
		}
		co_timer_pop();
		co_stats.timers_fired++;
		co_wake(t.co, PHP_CORO_TIMEOUT);
	}
}

static void co_dispatch(const php_poll_event *ev, uint64_t generation, php_coro **wake_queue)
{
	co_fdent *e = ev->data;
	if (e->generation != generation) {
		return;
	}
	const uint32_t re = ev->revents;
	const bool bad = (re & (PHP_POLL_ERROR | PHP_POLL_HUP | PHP_POLL_RDHUP)) != 0;

	/* Defer waking until the whole poll batch is dispatched: waking here would unlink this coroutine's waits
	 * on other ready fds before those events can contribute their revents. */
	for (co_wait *w = e->waiters; w; w = w->next) {
		if (bad || (re & w->events)) {
			w->revents |= re & (w->events | PHP_POLL_ERROR | PHP_POLL_HUP | PHP_POLL_RDHUP);
			if (!w->co->wake_queued) {
				w->co->wake_queued = true;
				w->co->wake_next = *wake_queue;
				*wake_queue = w->co;
			}
		}
	}
	if (e->watch_cb && (bad || (re & e->watch_events))) {
		e->watch_cb(e->fd, re, e->watch_arg);
	}
	co_fd_sync(e);
}

PHPAPI void php_coro_run(void)
{
	if (!co_inited || co_forked || co_cur || co_running || !pthread_equal(pthread_self(), co_thread)) {
		return;
	}
	co_running = true;
	co_stop = false;

	php_poll_event events[128];
	uint64_t event_generations[128];

	while (!co_stop) {
		php_coro *t;
		int ready_budget = 64;

		while (ready_budget-- > 0 && !co_stop && (t = co_ready_pop()) != NULL) {
			co_resume(t);
		}
		if (co_stop) {
			break;
		}

		co_fire_timers(co_now_ns());
		if (co_live == 0 && co_nwatch == 0) {
			break;
		}

		/* Bound ready work so timers, fd readiness and scheduler watchers make progress under yielding load. */
		struct timespec ts = {0, 0}, *tsp = co_ready_head ? &ts : NULL;

		while (co_heap_len && co_timer_stale(&co_heap[0])) {
			co_timer_pop();
		}
		if (co_heap_len && !co_ready_head) {
			int64_t d = co_heap[0].at - co_now_ns();

			if (d < 0) {
				d = 0;
			}
			ts.tv_sec = (time_t) (d / 1000000000LL);
			ts.tv_nsec = (long) (d % 1000000000LL);
			tsp = &ts;
		}

		int n = php_poll_wait(co_poll, events, (int) (sizeof(events) / sizeof(events[0])), tsp);

		if (n < 0) {
			if (errno == EINTR) {
				co_interrupt_one_wait();
				continue;
			}
			/* A dead poller cannot be recovered from; do not spin. */
			break;
		}
		php_coro *wake_queue = NULL;
		for (int i = 0; i < n; i++) {
			event_generations[i] = ((co_fdent *) events[i].data)->generation;
		}
		for (int i = 0; i < n; i++) {
			co_dispatch(&events[i], event_generations[i], &wake_queue);
		}
		while (wake_queue) {
			php_coro *c = wake_queue;
			wake_queue = c->wake_next;
			c->wake_next = NULL;
			c->wake_queued = false;
			co_stats.fd_wakeups++;
			co_wake(c, PHP_CORO_READY);
		}
	}
	co_running = false;
}

PHPAPI void php_coro_stop(void)
{
	co_stop = true;
}

/* ---- public: inside a coroutine ---- */

PHPAPI bool php_coro_can_yield(void)
{
	/* zend_fiber_switch_blocked() is deliberately NOT consulted. It is a per-context flag that exists to keep
	 * Fibers from switching during destructors, and zend_fiber_shutdown() sets it at the end of every request;
	 * only the next zend_fiber_init() clears it. A pooled context therefore says "blocked" for the whole window
	 * before php_request_startup() (reading the FastCGI request) and after php_request_shutdown() (writing the
	 * response), exactly where a request has to yield. Coroutines do not share an executor, so a yield is safe
	 * wherever the code is not holding something process-wide. */
	return co_inited && !co_forked && co_cur != NULL && pthread_equal(pthread_self(), co_thread);
}

PHPAPI php_coro *php_coro_current(void)
{
	return (co_inited && pthread_equal(pthread_self(), co_thread)) ? co_cur : NULL;
}

PHPAPI uint64_t php_coro_current_id(void)
{
	php_coro *c = php_coro_current();

	return c ? c->id : 0;
}

PHPAPI void php_coro_yield(void)
{
	if (!php_coro_can_yield()) {
		return;
	}

	php_coro *me = co_cur;

	me->state = CO_READY;
	co_ready_push(me);
	co_transfer(me, &co_sched);
}

PHPAPI bool php_coro_set_io_cancel_callback(php_coro_io_cancel_callback callback, void *arg)
{
	if (!php_coro_can_yield()) {
		return false;
	}
	co_cur->io_cancel_callback = callback;
	co_cur->io_cancel_arg = callback ? arg : NULL;
	return true;
}

PHPAPI bool php_coro_io_cancel_callback_enabled(void)
{
	return php_coro_can_yield() && co_cur->io_cancel_callback != NULL;
}

PHPAPI bool php_coro_io_cancel_pending(void)
{
	return php_coro_io_cancel_callback_enabled()
		&& co_cur->io_cancel_callback(co_cur->io_cancel_arg);
}

PHPAPI int php_coro_sleep_ms(int ms)
{
	if (!php_coro_can_yield()) {
		return PHP_CORO_ERROR;
	}
	if (ms <= 0) {
		php_coro_yield();
		return PHP_CORO_READY;
	}

	int r = co_park(co_cur, ms);

	return r == PHP_CORO_TIMEOUT ? PHP_CORO_READY : r;
}

PHPAPI int php_coro_sleep_ms_interruptible(int ms)
{
	if (!php_coro_can_yield()) {
		return PHP_CORO_ERROR;
	}
	if (ms <= 0) {
		php_coro_yield();
		return PHP_CORO_READY;
	}

	php_coro *me = co_cur;
	me->sleep_interruptible = true;
	int r = co_park(me, ms);
	me->sleep_interruptible = false;

	return r == PHP_CORO_TIMEOUT ? PHP_CORO_READY : r;
}

static int co_wait_fds(php_coro_waitfd *wf, int n, int timeout_ms, bool interruptible)
{
	if (!php_coro_can_yield() || n <= 0 || n > 65536) {
		return PHP_CORO_ERROR;
	}

	php_coro *me = co_cur;
	co_wait stackbuf[16];
	co_wait *waits = n <= 16 ? stackbuf : malloc((size_t) n * sizeof(*waits));
	int k = 0;

	if (!waits) {
		return PHP_CORO_ERROR;
	}
	for (int i = 0; i < n; i++) {
		const uint32_t ev = wf[i].events & (PHP_POLL_READ | PHP_POLL_WRITE);

		wf[i].revents = 0;
		if (wf[i].fd < 0 || !ev) {
			continue;
		}

		co_fdent *e = co_fd_get(wf[i].fd, true);

		if (!e) {
			goto fail;
		}
		waits[k] = (co_wait) { .co = me, .next = e->waiters, .fd = wf[i].fd, .idx = i, .events = ev, .revents = 0 };
		e->waiters = &waits[k];
		k++;
		me->waits = waits;
		me->nwaits = k;
	}
	if (k == 0) {
		goto fail;
	}
	for (int j = 0; j < k; j++) {
		if (!co_fd_sync(co_fd_get(waits[j].fd, false))) {
			/* not pollable (a regular file), or out of resources */
			goto fail;
		}
	}

	if (timeout_ms == 0) {
		struct pollfd stack_pollfds[16];
		struct pollfd *pollfds = k <= 16 ? stack_pollfds : malloc((size_t) k * sizeof(*pollfds));
		if (!pollfds) {
			goto fail;
		}
		for (int j = 0; j < k; j++) {
			pollfds[j] = (struct pollfd) {
				.fd = waits[j].fd,
				.events = (short) (((waits[j].events & PHP_POLL_READ) ? POLLIN : 0)
					| ((waits[j].events & PHP_POLL_WRITE) ? POLLOUT : 0)),
			};
		}
		int ready = poll(pollfds, (nfds_t) k, 0);
		if (ready > 0) {
			for (int j = 0; j < k; j++) {
				short revents = pollfds[j].revents;
				php_coro_waitfd *wait = &wf[waits[j].idx];
				if (revents & POLLIN) wait->revents |= PHP_POLL_READ;
				if (revents & POLLOUT) wait->revents |= PHP_POLL_WRITE;
				if (revents & (POLLERR | POLLNVAL)) wait->revents |= PHP_POLL_ERROR;
				if (revents & POLLHUP) wait->revents |= PHP_POLL_HUP;
#ifdef POLLRDHUP
				if (revents & POLLRDHUP) wait->revents |= PHP_POLL_RDHUP;
#endif
			}
		}
		if (pollfds != stack_pollfds) {
			free(pollfds);
		}
		co_waits_unlink(me);
		for (int j = 0; j < k; j++) {
			wf[waits[j].idx].revents |= waits[j].revents;
		}
		if (waits != stackbuf) {
			free(waits);
		}
		if (ready < 0) {
			return interruptible && errno == EINTR ? PHP_CORO_SIGNAL : PHP_CORO_ERROR;
		}
		return ready > 0 ? PHP_CORO_READY : PHP_CORO_TIMEOUT;
	}

	me->poll_interruptible = interruptible;
	int r = co_park(me, timeout_ms);
	me->poll_interruptible = false;

	for (int j = 0; j < k; j++) {
		wf[waits[j].idx].revents |= waits[j].revents;
	}
	if (waits != stackbuf) {
		free(waits);
	}
	return r;

fail:
	if (me->nwaits) {
		co_waits_unlink(me);
	}
	if (waits != stackbuf) {
		free(waits);
	}
	return PHP_CORO_ERROR;
}

PHPAPI int php_coro_wait_fds(php_coro_waitfd *wf, int n, int timeout_ms)
{
	return co_wait_fds(wf, n, timeout_ms, false);
}

PHPAPI int php_coro_wait_fds_interruptible(php_coro_waitfd *wf, int n, int timeout_ms)
{
	return co_wait_fds(wf, n, timeout_ms, true);
}

PHPAPI int php_coro_wait_fd(int fd, uint32_t events, int timeout_ms)
{
	php_coro_waitfd w = { fd, events, 0 };

	return php_coro_wait_fds(&w, 1, timeout_ms);
}

PHPAPI int php_coro_wait_fd_interruptible(int fd, uint32_t events, int timeout_ms)
{
	php_coro_waitfd w = { fd, events, 0 };

	return php_coro_wait_fds_interruptible(&w, 1, timeout_ms);
}

PHPAPI bool php_coro_on_sched_thread(void)
{
	return co_inited && pthread_equal(pthread_self(), co_thread);
}

PHPAPI void php_coro_fd_closed(int fd)
{
	co_fdent *e = (co_inited && !co_forked) ? co_fd_get(fd, false) : NULL;

	if (!e) {
		return;
	}
	if (++e->generation == 0) {
		e->generation++;
	}
	while (e->waiters) {
		co_wake(e->waiters->co, PHP_CORO_CANCEL);
	}
	if (e->watch_cb) {
		e->watch_cb = NULL;
		e->watch_arg = NULL;
		e->watch_events = 0;
		co_nwatch--;
	}
	if (e->registered) {
		(void) php_poll_remove(co_poll, e->fd);
		e->registered = false;
		e->armed = 0;
	}
}

/* ---- public: watchers ---- */

PHPAPI zend_result php_coro_watch_fd(int fd, uint32_t events, php_coro_watch_cb cb, void *arg)
{
	if (!(events & (PHP_POLL_READ | PHP_POLL_WRITE))) {
		return FAILURE;
	}
	co_fdent *e = co_inited ? co_fd_get(fd, true) : NULL;

	if (!e || !cb) {
		return FAILURE;
	}
	if (!e->watch_cb) {
		co_nwatch++;
	}
	e->watch_cb = cb;
	e->watch_arg = arg;
	e->watch_events = events & (PHP_POLL_READ | PHP_POLL_WRITE);
	if (!co_fd_sync(e)) {
		e->watch_cb = NULL;
		co_nwatch--;
		return FAILURE;
	}
	return SUCCESS;
}

PHPAPI void php_coro_unwatch_fd(int fd)
{
	co_fdent *e = co_inited ? co_fd_get(fd, false) : NULL;

	if (e && e->watch_cb) {
		e->watch_cb = NULL;
		e->watch_events = 0;
		co_nwatch--;
		co_fd_sync(e);
	}
}

PHPAPI void php_coro_get_stats(php_coro_stats *out)
{
	*out = co_stats;
	out->live = co_live;
	out->pending_timers = co_heap_len;
	out->pooled_contexts = co_pool_len;
	out->stacks_created = co_stats.stacks_created;
	out->stacks_reused = co_stats.stacks_reused;
	out->pooled_stacks = co_stack_pool_len;
}

#endif /* PHP_COROUTINE */
