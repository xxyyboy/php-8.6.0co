/*
   +----------------------------------------------------------------------+
   | Native coroutines: scheduler and request coroutines                  |
   +----------------------------------------------------------------------+
   | See PHPCO.md at the top of the source tree for the design.           |
   +----------------------------------------------------------------------+
*/

#ifndef PHP_CORO_H
#define PHP_CORO_H

#include "php.h"
#include "php_poll.h"

#ifdef PHP_COROUTINE

/*
 * One coroutine runs one request. It owns
 *   - a C stack (mmap'ed, with a guard page; mappings are pooled across coroutines), and
 *   - a TSRM context (see tsrm_ctx_*), i.e. a complete private set of EG/CG/PG/SG, module globals and
 *     thread-local engine state.
 * so nothing has to be saved or restored on a switch except the TSRM context itself.
 *
 * Everything here runs on ONE thread (the thread that called php_coro_init()), under a single scheduler.
 * The scheduler runs on the thread's own stack with the thread's primary TSRM context. A coroutine
 * yields by switching back to it; the scheduler never runs PHP code.
 *
 * The scheduler's own bookkeeping is plain static memory. It must never live in a ZEND_TLS variable
 * (those are swapped with the TSRM context) and never in emalloc() memory (that belongs to whichever
 * request happens to be current).
 */

typedef struct _php_coro php_coro;
typedef void (*php_coro_fn)(void *arg);
typedef bool (*php_coro_io_cancel_callback)(void *arg);

/* Result of a wait. */
#define PHP_CORO_READY    0		/* the awaited condition holds (or the sleep elapsed) */
#define PHP_CORO_TIMEOUT  1		/* the timeout elapsed first */
#define PHP_CORO_CANCEL   2		/* the fd was closed / the scheduler is shutting down */
#define PHP_CORO_SIGNAL   3		/* an interrupting signal woke an interruptible wait */
#define PHP_CORO_ERROR   -1		/* cannot wait: not in a coroutine, switching blocked, or fd not pollable */

/* Event bits for php_coro_wait_fd() / php_coro_watch_fd(): PHP_POLL_READ, PHP_POLL_WRITE. */

#define PHP_CORO_DEFAULT_STACK_SIZE (8 * 1024 * 1024)
/* How many finished coroutine stacks a worker keeps mapped for reuse (see co_stack_alloc()). */
#define PHP_CORO_STACK_POOL_SIZE 4
/* Dense fd tables are capped to bound memory use; larger descriptors are not coroutine-tracked. */
#define PHP_CORO_MAX_TRACKED_FD (1U << 20)

typedef void (*php_coro_watch_cb)(int fd, uint32_t revents, void *arg);

typedef struct {
	uint64_t spawned;			/* coroutines created */
	uint64_t finished;			/* coroutines that returned */
	uint64_t switches;			/* context switches (both directions) */
	uint64_t contexts_created;	/* TSRM contexts created (the rest were taken from the pool) */
	uint64_t timers_fired;
	uint64_t fd_wakeups;
	size_t pending_timers;
	uint64_t max_live;
	size_t live;				/* coroutines alive now */
	size_t pooled_contexts;		/* idle TSRM contexts */
	uint64_t stacks_created;	/* stacks mmap'ed (the rest were taken from the pool) */
	uint64_t stacks_reused;		/* coroutines that ran on a pooled stack */
	size_t pooled_stacks;		/* idle stacks kept mapped */
} php_coro_stats;

/* Lifecycle. Must be called from the thread's primary TSRM context, outside any coroutine and scheduler run. */
PHPAPI bool php_coro_init(size_t stack_size);	/* 0 = default */
PHPAPI void php_coro_shutdown(void);			/* frees pooled contexts; requires no live coroutine */

/* Create a coroutine that will call fn(arg) inside a TSRM context of its own. fn is expected to run a whole
 * request: php_request_startup() ... php_request_shutdown(). Returns NULL if no context or stack is available.
 * The coroutine first runs when the scheduler gets control. May be called from the scheduler, a watcher
 * callback or another coroutine. */
PHPAPI php_coro *php_coro_spawn(php_coro_fn fn, void *arg);

/* Run the scheduler until php_coro_stop() is called, or until nothing is left (no coroutine, no watcher). */
PHPAPI void php_coro_run(void);
PHPAPI void php_coro_stop(void);

/* Inside a coroutine. All return PHP_CORO_ERROR when php_coro_can_yield() is false. */
PHPAPI bool php_coro_can_yield(void);			/* in a coroutine, on the scheduler thread, not in a forked child */
PHPAPI bool php_coro_on_sched_thread(void);		/* the scheduler thread (also true outside coroutines and in a forked child) */
PHPAPI php_coro *php_coro_current(void);
PHPAPI uint64_t php_coro_current_id(void);		/* 0 outside a coroutine */
PHPAPI int php_coro_sleep_ms(int ms);			/* ms <= 0: just let the others run */
PHPAPI int php_coro_sleep_ms_interruptible(int ms); /* like sleep_ms, but can return PHP_CORO_SIGNAL */
PHPAPI int php_coro_wait_fd(int fd, uint32_t events, int timeout_ms);	/* timeout_ms < 0: forever */
PHPAPI int php_coro_wait_fd_interruptible(int fd, uint32_t events, int timeout_ms); /* may return PHP_CORO_SIGNAL */
PHPAPI void php_coro_yield(void);
/* Optional request-local cancellation predicate checked by interruptible hook waits until explicitly cleared. */
PHPAPI bool php_coro_set_io_cancel_callback(php_coro_io_cancel_callback callback, void *arg);
PHPAPI bool php_coro_io_cancel_callback_enabled(void);
PHPAPI bool php_coro_io_cancel_pending(void);

/* Wait for any of several fds (what poll() and select() need). events: PHP_POLL_READ/WRITE; entries with a
 * negative fd or no usable event are ignored. On return revents holds the poller's view (PHP_POLL_* bits); callers
 * that need exact poll() semantics re-read the kernel state, which is what the libc hooks do. Returns PHP_CORO_ERROR
 * when no fd could be waited for (for example only regular files), so the caller can fall back to a real poll(). */
typedef struct {
	int fd;
	uint32_t events;
	uint32_t revents;
} php_coro_waitfd;
PHPAPI int php_coro_wait_fds(php_coro_waitfd *w, int n, int timeout_ms);
PHPAPI int php_coro_wait_fds_interruptible(php_coro_waitfd *w, int n, int timeout_ms); /* may return PHP_CORO_SIGNAL */

/* The fd was (or is about to be) closed: wake everybody waiting on it with PHP_CORO_CANCEL. */
PHPAPI void php_coro_fd_closed(int fd);

/* Scheduler-level interest in an fd (the FPM listen socket). cb runs on the scheduler, outside any request. */
PHPAPI zend_result php_coro_watch_fd(int fd, uint32_t events, php_coro_watch_cb cb, void *arg);
PHPAPI void php_coro_unwatch_fd(int fd);

PHPAPI void php_coro_get_stats(php_coro_stats *out);

/* ---- libc hooks (coro_hook.c) ----
 *
 * The php binary (or libphp.so) defines poll(), select(), read(), recv(), connect(), sleep(), flock(), ... with the
 * libc names. They behave exactly like libc unless the caller is a coroutine, so PHP code, extensions and
 * shared libraries such as libcurl and libssl do not know anything about coroutines. See PHPCO.md section 4. */
typedef struct {
	uint64_t yields;			/* a hook suspended the calling coroutine */
	uint64_t sync_waits;		/* a hook had to wait with a real poll() (caller could not yield) */
	uint64_t fds_registered;	/* fds the hooks took over (set O_NONBLOCK, virtualised flags) */
	uint64_t poll_fallbacks;	/* poll()/select() fell back to a blocking libc call (fd the poller cannot take) */
	uint64_t flock_polls;		/* flock() retries that yielded instead of blocking the worker */
} php_coro_hook_stats;

PHPAPI void php_coro_hook_get_stats(php_coro_hook_stats *out);
struct timeval;
PHPAPI int php_coro_hook_timeval_ms_for_test(const struct timeval *tv); /* checked timeout saturation */
PHPAPI void php_coro_hook_set_enabled(bool on);	/* default on; off = every hook is a plain pass-through */
PHPAPI bool php_coro_hook_fd_registered(int fd);	/* for tests */
PHPAPI bool php_coro_hook_fd_blocking(int fd);	/* registered, and the program believes it is blocking */
PHPAPI size_t php_coro_hook_fd_table_len(void);	/* for tests: how far the fd table has grown (realloc moves it) */
PHPAPI size_t php_coro_hook_fd_table_shrink(void);	/* for tests: realloc the table back to a small size, returns the new len */

#endif /* PHP_COROUTINE */

#endif /* PHP_CORO_H */
