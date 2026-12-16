/*
   +----------------------------------------------------------------------+
   | Native coroutines: libc hooks                                        |
   +----------------------------------------------------------------------+
   | This file defines poll(), select(), read(), recv(), connect(), ...   |
   | with the libc names. See PHPCO.md section 4.                         |
   |                                                                      |
   | Rules every function here follows:                                   |
   |  - Outside the scheduler thread, or with hooks disabled, do not     |
   |    yield or change kernel flags; dup may save alias metadata.       |
   |  - Never read or write a ZEND_TLS / __thread variable: the whole TLS |
   |    segment is swapped when the coroutine context changes (TSRM.c).   |
   |  - Never allocate with emalloc(): that memory belongs to whichever   |
   |    request is current. Plain malloc() only.                          |
   |  - Never call another hooked function while holding hook state.      |
   +----------------------------------------------------------------------+
*/

#include "php.h"
#include "php_coro.h"

#ifdef PHP_COROUTINE

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CO_HOOK __attribute__((visibility("default")))

/* ---- the real functions, resolved lazily ---- */

static int (*real_poll)(struct pollfd *, nfds_t, int);
static int (*real_select)(int, fd_set *, fd_set *, fd_set *, struct timeval *);
static unsigned int (*real_sleep)(unsigned int);
static int (*real_usleep)(useconds_t);
static int (*real_nanosleep)(const struct timespec *, struct timespec *);
static int (*real_clock_nanosleep)(clockid_t, int, const struct timespec *, struct timespec *);
static ssize_t (*real_read)(int, void *, size_t);
static ssize_t (*real_write)(int, const void *, size_t);
static ssize_t (*real_readv)(int, const struct iovec *, int);
static ssize_t (*real_writev)(int, const struct iovec *, int);
static ssize_t (*real_recv)(int, void *, size_t, int);
static ssize_t (*real_send)(int, const void *, size_t, int);
static ssize_t (*real_recvfrom)(int, void *__restrict, size_t, int, __SOCKADDR_ARG, socklen_t *__restrict);
static ssize_t (*real_sendto)(int, const void *, size_t, int, __CONST_SOCKADDR_ARG, socklen_t);
static ssize_t (*real_recvmsg)(int, struct msghdr *, int);
static ssize_t (*real_sendmsg)(int, const struct msghdr *, int);
static int (*real_connect)(int, __CONST_SOCKADDR_ARG, socklen_t);
static int (*real_accept)(int, __SOCKADDR_ARG, socklen_t *__restrict);
static int (*real_accept4)(int, __SOCKADDR_ARG, socklen_t *__restrict, int);
static int (*real_close)(int);
static int (*real_dup)(int);
static int (*real_dup2)(int, int);
static int (*real_dup3)(int, int, int);
static int (*real_fcntl)(int, int, ...);
static int (*real_ioctl)(int, unsigned long, ...);
static int (*real_setsockopt)(int, int, int, const void *, socklen_t);
static int (*real_flock)(int, int);
static pid_t (*real_waitpid)(pid_t, int *, int);

static volatile bool co_hook_resolved;
static bool co_hook_enabled = true;
static php_coro_hook_stats co_hstats;

static void co_hook_resolve(void)
{
#define CO_RESOLVE(n) do { \
		*(void **) &real_##n = dlsym(RTLD_NEXT, #n); \
		if (!real_##n) { \
			fprintf(stderr, "coroutine hooks: cannot resolve libc function %s\n", #n); \
			abort(); \
		} \
	} while (0)

	CO_RESOLVE(poll); CO_RESOLVE(select);
	CO_RESOLVE(sleep); CO_RESOLVE(usleep); CO_RESOLVE(nanosleep); CO_RESOLVE(clock_nanosleep);
	CO_RESOLVE(read); CO_RESOLVE(write); CO_RESOLVE(readv); CO_RESOLVE(writev);
	CO_RESOLVE(recv); CO_RESOLVE(send); CO_RESOLVE(recvfrom); CO_RESOLVE(sendto);
	CO_RESOLVE(recvmsg); CO_RESOLVE(sendmsg);
	CO_RESOLVE(connect); CO_RESOLVE(accept); CO_RESOLVE(accept4);
	CO_RESOLVE(close); CO_RESOLVE(dup); CO_RESOLVE(dup2); CO_RESOLVE(dup3);
	CO_RESOLVE(fcntl); CO_RESOLVE(ioctl); CO_RESOLVE(setsockopt);
	CO_RESOLVE(flock); CO_RESOLVE(waitpid);
#undef CO_RESOLVE
	__sync_synchronize();
	co_hook_resolved = true;
}

/* Resolving only reads libc symbols and stores pointers, so racing threads store the same values. */
static inline void co_hook_init(void)
{
	if (UNEXPECTED(!co_hook_resolved)) {
		co_hook_resolve();
	}
}

/* The only gate: the scheduler thread. No TLS involved. */
static inline bool co_hooks_on(void)
{
	return co_hook_enabled && php_coro_on_sched_thread();
}

PHPAPI void php_coro_hook_set_enabled(bool on)
{
	co_hook_enabled = on;
}

PHPAPI void php_coro_hook_get_stats(php_coro_hook_stats *out)
{
	*out = co_hstats;
}

/* ---- time ---- */

static int64_t co_h_now_ns(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (int64_t) ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

/* -1: no deadline */
static int64_t co_h_deadline(int timeout_ms)
{
	return timeout_ms < 0 ? -1 : co_h_now_ns() + (int64_t) timeout_ms * 1000000LL;
}

/* -1: forever; otherwise whole milliseconds, rounded up so that we never wake before the deadline */
static int co_h_remaining_ms(int64_t deadline)
{
	if (deadline < 0) {
		return -1;
	}

	int64_t d = deadline - co_h_now_ns();

	if (d <= 0) {
		return 0;
	}
	d = (d + 999999) / 1000000;
	return d > INT_MAX ? INT_MAX : (int) d;
}

static int co_h_timeval_to_ms(const struct timeval *tv)
{
	if (tv->tv_sec < 0 || tv->tv_usec < 0 || tv->tv_sec > INT_MAX / 1000) {
		return tv->tv_sec < 0 || tv->tv_usec < 0 ? 0 : INT_MAX;
	}
	const int64_t ms = (int64_t) tv->tv_sec * 1000;
	const int64_t fraction_ms = tv->tv_usec / 1000 + (tv->tv_usec % 1000 != 0);
	return fraction_ms > INT_MAX - ms ? INT_MAX : (int) (ms + fraction_ms);
}

static int co_h_timeval_ms(const struct timeval *tv)
{
	if (tv->tv_sec == 0 && tv->tv_usec == 0) {
		return -1; /* SO_RCVTIMEO of 0 means "no timeout" */
	}
	return co_h_timeval_to_ms(tv);
}

PHPAPI int php_coro_hook_timeval_ms_for_test(const struct timeval *tv)
{
	return co_h_timeval_to_ms(tv);
}

/* ---- the fd table ----
 *
 * Coroutine-used fds are registered here; dup aliases created earlier have pending metadata only, so lazy
 * registration still avoids changing O_NONBLOCK on socket()/pipe() creation (including proc_open() child ends).
 * Registration sets O_NONBLOCK on the kernel fd and remembers what the caller believes, so fcntl(F_GETFL) stays truthful. */

typedef struct {
	bool reg;
	bool alias_pending;		/* duplicated before a coroutine registered the open file description */
	bool user_nb;			/* what the program thinks: O_NONBLOCK set */
	int rcv_ms;				/* emulated SO_RCVTIMEO, -1 = none */
	int snd_ms;				/* emulated SO_SNDTIMEO, -1 = none */
	uint64_t alias_group;	/* descriptors duplicated from the same open file description */
} co_hfd;

static co_hfd *co_hfds;
static size_t co_hfds_len;
static uint64_t co_hfd_next_alias_group = 1;

static co_hfd *hfd_find(int fd)
{
	if (fd >= 0 && (size_t) fd < co_hfds_len && co_hfds[fd].reg) {
		return &co_hfds[fd];
	}
	return NULL;
}

static co_hfd *hfd_find_pending(int fd)
{
	if (fd >= 0 && (size_t) fd < co_hfds_len && co_hfds[fd].alias_pending) {
		return &co_hfds[fd];
	}
	return NULL;
}

/* Pending metadata of fd, but only while another descriptor of the recorded open file is still open and fd really is
 * a duplicate of it. The metadata is keyed by fd number only, and numbers are reused for unrelated sockets (FPM's
 * listener is such a dup). */
static co_hfd *hfd_pending_of(int fd)
{
	co_hfd *p = hfd_find_pending(fd);
	struct stat st, other;

	if (!p || fstat(fd, &st) != 0) {
		return NULL;
	}
	for (size_t i = 0; i < co_hfds_len; i++) {
		/* Two live sockets never share st_ino; a FIFO opened again does, so compare the open file itself too. */
		if (i == (size_t) fd || !(co_hfds[i].reg || co_hfds[i].alias_pending)
				|| co_hfds[i].alias_group != p->alias_group
				|| fstat((int) i, &other) != 0 || other.st_dev != st.st_dev || other.st_ino != st.st_ino) {
			continue;
		}
#ifdef SYS_kcmp
#ifndef KCMP_FILE
#define KCMP_FILE 0
#endif
		errno = 0;
		long same = syscall(SYS_kcmp, getpid(), getpid(), KCMP_FILE, fd, (int) i);

		if (same == 0 || (same < 0 && (errno == ENOSYS || errno == EPERM))) {
			return p;			/* without kcmp the inode comparison above is all there is */
		}
		return NULL;
#else
		return p;
#endif
	}
	return NULL;
}

static co_hfd *hfd_find_group(uint64_t alias_group)
{
	for (size_t i = 0; i < co_hfds_len; i++) {
		if (co_hfds[i].reg && co_hfds[i].alias_group == alias_group) {
			return &co_hfds[i];
		}
	}
	return NULL;
}

/* The table is a plain realloc'ed array: a co_hfd pointer is only valid until the next hfd_slot() call, and any
 * function that can yield may be followed by another coroutine registering an fd. So never keep one across a
 * yield; copy the fields you need first. */
static co_hfd *hfd_slot(int fd)
{
	if (fd < 0 || (unsigned int) fd >= PHP_CORO_MAX_TRACKED_FD) {
		return NULL;
	}
	if ((size_t) fd >= co_hfds_len) {
		size_t len = co_hfds_len ? co_hfds_len : 64;

		while (len <= (size_t) fd) {
			len *= 2;
		}

		co_hfd *t = realloc(co_hfds, len * sizeof(*t));

		if (!t) {
			return NULL;
		}
		memset(t + co_hfds_len, 0, (len - co_hfds_len) * sizeof(*t));
		co_hfds = t;
		co_hfds_len = len;
	}
	return &co_hfds[fd];
}

static void hfd_forget(int fd)
{
	if (fd >= 0 && (size_t) fd < co_hfds_len) {
		memset(&co_hfds[fd], 0, sizeof(co_hfds[fd]));
	}
}

static co_hfd *hfd_lookup(int fd);

static void hfd_copy(int from, int to)
{
	co_hfd *src = hfd_lookup(from);
	co_hfd copy;

	if (src) {
		copy = *src;
		/* hfd_lookup() only skips registration of new fds while hooks are off; an already registered
		 * source must not make the dup look registered either. Keep its alias metadata for later. */
		if (!co_hooks_on()) {
			copy.reg = false;
			copy.alias_pending = true;
		}
	} else {
		if (from < 0 || (size_t) from >= co_hfds_len || !co_hfds[from].alias_pending) {
			struct stat st;
			if (fstat(from, &st) != 0 || (!S_ISSOCK(st.st_mode) && !S_ISFIFO(st.st_mode))) {
				return;
			}
			int flags = real_fcntl(from, F_GETFL);
			if (flags < 0) {
				return;
			}
			memset(&copy, 0, sizeof(copy));
			copy.alias_pending = true;
			copy.user_nb = (flags & O_NONBLOCK) != 0;
			copy.rcv_ms = copy.snd_ms = -1;
			copy.alias_group = co_hfd_next_alias_group++;
			if (!copy.alias_group) {
				copy.alias_group = co_hfd_next_alias_group++;
			}
		} else {
			copy = co_hfds[from];
		}
		co_hfd *source_slot = hfd_slot(from);
		if (source_slot) {
			*source_slot = copy;
		}
	}

	co_hfd *dst = hfd_slot(to);
	if (dst) {
		*dst = copy;
	}
}

static void hfd_set_user_nb(co_hfd *h, bool user_nb)
{
	uint64_t alias_group = h->alias_group;
	for (size_t i = 0; i < co_hfds_len; i++) {
		if ((co_hfds[i].reg || co_hfds[i].alias_pending) && co_hfds[i].alias_group == alias_group) {
			co_hfds[i].user_nb = user_nb;
		}
	}
}

static void hfd_set_timeout(co_hfd *h, int opt, int timeout_ms)
{
	uint64_t alias_group = h->alias_group;
	for (size_t i = 0; i < co_hfds_len; i++) {
		if ((co_hfds[i].reg || co_hfds[i].alias_pending) && co_hfds[i].alias_group == alias_group) {
			if (opt == SO_RCVTIMEO) {
				co_hfds[i].rcv_ms = timeout_ms;
			} else {
				co_hfds[i].snd_ms = timeout_ms;
			}
		}
	}
}

/* The entry for fd, creating it on first use inside a coroutine. NULL: leave the fd alone. */
static co_hfd *hfd_lookup(int fd)
{
	co_hfd *h = hfd_find(fd);

	/* With hooks disabled everything is a plain pass-through: hfd_copy() (dup/F_DUPFD) may still save
	 * alias metadata, but it must not register the fd or change kernel O_NONBLOCK. */
	if (h || !co_hooks_on() || !php_coro_can_yield()) {
		return h;
	}

	struct stat st;

	if (fstat(fd, &st) != 0 || (!S_ISSOCK(st.st_mode) && !S_ISFIFO(st.st_mode))) {
		return NULL;					/* regular files, ttys, ...: cannot be polled, stay blocking */
	}

	const int fl = real_fcntl(fd, F_GETFL);

	if (fl < 0) {
		return NULL;
	}

	h = hfd_slot(fd);
	if (!h) {
		return NULL;
	}
	const bool alias_pending = h->alias_pending && hfd_pending_of(fd) == h;
	bool user_nb = alias_pending ? h->user_nb : (fl & O_NONBLOCK) != 0;
	uint64_t alias_group = alias_pending ? h->alias_group : 0;
	if (alias_pending) {
		co_hfd *registered_alias = hfd_find_group(alias_group);
		if (registered_alias) {
			user_nb = registered_alias->user_nb;
		}
	} else {
		alias_group = co_hfd_next_alias_group++;
		if (!alias_group) {
			alias_group = co_hfd_next_alias_group++;
		}
		h->rcv_ms = h->snd_ms = -1;
	}
	h->user_nb = user_nb;
	h->alias_group = alias_group;
	if (S_ISSOCK(st.st_mode)) {
		struct timeval tv;
		socklen_t len = sizeof(tv);

		if (getsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, &len) == 0 && len >= sizeof(tv)) {
			h->rcv_ms = co_h_timeval_ms(&tv);
		}
		len = sizeof(tv);
		if (getsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, &len) == 0 && len >= sizeof(tv)) {
			h->snd_ms = co_h_timeval_ms(&tv);
		}
	}
	if (!h->user_nb && real_fcntl(fd, F_SETFL, fl | O_NONBLOCK) != 0) {
		return NULL;
	}
	h->reg = true;
	h->alias_pending = false;
	co_hstats.fds_registered++;
	return h;
}

/* ---- waiting ---- */

/* Wait for fd to become readable (POLLIN) or writable (POLLOUT).
 * 1: ready (or woken early; the caller retries), 0: deadline passed, -1: closed/error, -2: signal interruption. */
static int co_io_wait(int fd, short ev, int64_t deadline)
{
	const int ms = co_h_remaining_ms(deadline);

	if (deadline >= 0 && ms == 0) {
		return 0;
	}
	if (php_coro_can_yield()) {
		co_hstats.yields++;

		switch (php_coro_wait_fd_interruptible(fd,
			ev == POLLIN ? PHP_POLL_READ : PHP_POLL_WRITE, ms)) {
			case PHP_CORO_READY:
				return 1;
			case PHP_CORO_TIMEOUT:
				return 0;
			case PHP_CORO_CANCEL:
				errno = EBADF;
				return -1;
			case PHP_CORO_SIGNAL:
				errno = EINTR;
				return -2;
			default:
				break;					/* the poller cannot take this fd: wait the old way */
		}
	}

	/* The caller cannot yield (scheduler stack, forked child): the fd is non-blocking in the kernel, so give the
	 * caller back the blocking behaviour it expects with a real poll(). */
	struct pollfd p = { fd, ev, 0 };

	co_hstats.sync_waits++;

	int r = real_poll(&p, 1, ms);

	if (r > 0) {
		return 1;
	}
	if (r == 0) {
		return 0;
	}
	return errno == EINTR ? 1 : -1;
}

/* Run expr (a libc call on fd) until it stops failing with EAGAIN, waiting for ev in between. */
#define CO_RETRY_UNTIL(fd, ev, deadline, expr) ({ \
		ssize_t _res; \
		const int64_t _dl = (deadline); \
		for (;;) { \
			_res = (expr); \
			if (_res >= 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) { \
				break; \
			} \
			int _wait_ms = co_h_remaining_ms(_dl); \
			bool _interruptible = php_coro_io_cancel_callback_enabled(); \
			int64_t _wait_deadline = _dl; \
			if (_interruptible && (_wait_ms < 0 || _wait_ms > 20)) { \
				_wait_deadline = co_h_deadline(20); \
			} \
			int _w = co_io_wait((fd), (ev), _wait_deadline); \
			if (_w == -2) { \
				errno = EINTR; \
				_res = -1; \
				break; \
			} \
			if (_w == 0) { \
				if (_interruptible && (_dl < 0 || co_h_remaining_ms(_dl) > 0)) { \
					if (php_coro_io_cancel_pending()) { \
						errno = ECANCELED; \
						_res = -1; \
						break; \
					} \
					continue; \
				} \
				errno = EAGAIN; \
				_res = -1; \
				break; \
			} \
			if (_w < 0) { \
				_res = -1; \
				break; \
			} \
		} \
		_res; \
	})
#define CO_RETRY(fd, ev, tmo_ms, expr) \
	CO_RETRY_UNTIL(fd, ev, co_h_deadline(tmo_ms), expr)

/* ================= sleeping ================= */

static int co_h_poll_sleep_ms_interruptible(int ms)
{
	co_hstats.yields++;
	int result = php_coro_sleep_ms_interruptible(ms);
	if (result == PHP_CORO_SIGNAL) {
		errno = EINTR;
	}
	return result;
}

static int co_h_sleep_ms_interruptible(int64_t ms)
{
	const bool cancel_enabled = php_coro_io_cancel_callback_enabled();
	if (cancel_enabled && php_coro_io_cancel_pending()) {
		errno = ECANCELED;
		return PHP_CORO_CANCEL;
	}
	if (ms <= 0) {
		co_hstats.yields++;
		int result = php_coro_sleep_ms_interruptible(0);
		if (result == PHP_CORO_READY && cancel_enabled && php_coro_io_cancel_pending()) {
			errno = ECANCELED;
			return PHP_CORO_CANCEL;
		}
		return result;
	}
	while (ms > 0) {
		int slice = ms > INT_MAX ? INT_MAX : (int) ms;
		if (cancel_enabled && slice > 20) {
			slice = 20;
		}
		co_hstats.yields++;
		int result = php_coro_sleep_ms_interruptible(slice);
		if (result != PHP_CORO_READY) {
			return result;
		}
		ms -= slice;
		if (cancel_enabled && php_coro_io_cancel_pending()) {
			errno = ECANCELED;
			return PHP_CORO_CANCEL;
		}
	}
	return PHP_CORO_READY;
}

static bool co_h_timespec_to_ms(const struct timespec *req, int64_t *ms)
{
	const int64_t fraction_ms = (req->tv_nsec + 999999) / 1000000;
	const uintmax_t seconds = (uintmax_t) req->tv_sec;
	if (seconds > (uintmax_t) (INT64_MAX - fraction_ms) / 1000) {
		return false;
	}
	*ms = (int64_t) seconds * 1000 + fraction_ms;
	return true;
}

static void co_h_timespec_remaining(const struct timespec *requested, int64_t start_ns, struct timespec *rem)
{
	int64_t elapsed_ns = co_h_now_ns() - start_ns;
	if (elapsed_ns < 0) {
		elapsed_ns = 0;
	}
	int64_t remaining_sec = (int64_t) requested->tv_sec - elapsed_ns / 1000000000LL;
	int64_t remaining_nsec = requested->tv_nsec - elapsed_ns % 1000000000LL;
	if (remaining_nsec < 0) {
		remaining_sec--;
		remaining_nsec += 1000000000LL;
	}
	if (remaining_sec < 0 || (remaining_sec == 0 && remaining_nsec == 0)) {
		rem->tv_sec = 0;
		rem->tv_nsec = 0;
		return;
	}
	rem->tv_sec = (time_t) remaining_sec;
	rem->tv_nsec = (long) remaining_nsec;
}

static unsigned int co_h_sleep_remaining_seconds(unsigned int requested, int64_t start_ns)
{
	const int64_t requested_ns = (int64_t) requested * 1000000000LL;
	const int64_t elapsed_ns = co_h_now_ns() - start_ns;
	if (elapsed_ns >= requested_ns) {
		return 0;
	}
	const int64_t remaining_ns = requested_ns - elapsed_ns;
	return (unsigned int) ((remaining_ns + 999999999LL) / 1000000000LL);
}

CO_HOOK unsigned int sleep(unsigned int seconds)
{
	co_hook_init();
	if (co_hooks_on() && php_coro_can_yield()) {
		const int64_t start_ns = co_h_now_ns();
		int result = co_h_sleep_ms_interruptible((int64_t) seconds * 1000);
		if (result == PHP_CORO_READY) {
			return 0;
		}
		const unsigned int remaining = co_h_sleep_remaining_seconds(seconds, start_ns);
		if (result == PHP_CORO_SIGNAL || result == PHP_CORO_CANCEL) {
			return remaining;
		}
		return real_sleep(remaining);
	}
	return real_sleep(seconds);
}

CO_HOOK int usleep(useconds_t us)
{
	co_hook_init();
	if (co_hooks_on() && php_coro_can_yield()) {
		int result = co_h_sleep_ms_interruptible(((int64_t) us + 999) / 1000);
		if (result == PHP_CORO_READY) {
			return 0;
		}
		if (result == PHP_CORO_SIGNAL) {
			errno = EINTR;
			return -1;
		}
		if (result == PHP_CORO_CANCEL) {
			errno = ECANCELED;
			return -1;
		}
	}
	return real_usleep(us);
}

CO_HOOK int nanosleep(const struct timespec *req, struct timespec *rem)
{
	co_hook_init();
	if (req && req->tv_sec >= 0 && req->tv_nsec >= 0 && req->tv_nsec < 1000000000L
			&& co_hooks_on() && php_coro_can_yield()) {
		int64_t ms;
		if (!co_h_timespec_to_ms(req, &ms)) {
			return real_nanosleep(req, rem);
		}
		const int64_t start_ns = co_h_now_ns();
		int result = co_h_sleep_ms_interruptible(ms);

		if (result == PHP_CORO_READY) {
			if (rem) {
				rem->tv_sec = 0;
				rem->tv_nsec = 0;
			}
			return 0;
		}
		if (result == PHP_CORO_SIGNAL) {
			if (rem) {
				co_h_timespec_remaining(req, start_ns, rem);
			}
			errno = EINTR;
			return -1;
		}
		if (result == PHP_CORO_CANCEL) {
			if (rem) {
				co_h_timespec_remaining(req, start_ns, rem);
			}
			errno = ECANCELED;
			return -1;
		}
		if (rem) {
			co_h_timespec_remaining(req, start_ns, rem);
			return real_nanosleep(rem, NULL);
		}
		struct timespec fallback;
		co_h_timespec_remaining(req, start_ns, &fallback);
		return real_nanosleep(&fallback, NULL);
	}
	return real_nanosleep(req, rem);
}

CO_HOOK int clock_nanosleep(clockid_t clock, int flags, const struct timespec *req, struct timespec *rem)
{
	const int saved_errno = errno;
	co_hook_init();
	/* Relative sleeps only; TIMER_ABSTIME and unusual clocks go to libc. */
	if (flags == 0 && (clock == CLOCK_REALTIME || clock == CLOCK_MONOTONIC)
			&& req && req->tv_sec >= 0 && req->tv_nsec >= 0 && req->tv_nsec < 1000000000L
			&& co_hooks_on() && php_coro_can_yield()) {
		int64_t ms;
		if (!co_h_timespec_to_ms(req, &ms)) {
			return real_clock_nanosleep(clock, flags, req, rem);
		}
		const int64_t start_ns = co_h_now_ns();
		int result = co_h_sleep_ms_interruptible(ms);

		if (result == PHP_CORO_READY) {
			if (rem) {
				rem->tv_sec = 0;
				rem->tv_nsec = 0;
			}
			errno = saved_errno;
			return 0;
		}
		if (result == PHP_CORO_SIGNAL) {
			if (rem) {
				co_h_timespec_remaining(req, start_ns, rem);
			}
			errno = saved_errno;
			return EINTR;
		}
		if (result == PHP_CORO_CANCEL) {
			if (rem) {
				co_h_timespec_remaining(req, start_ns, rem);
			}
			errno = saved_errno;
			return ECANCELED;
		}
		struct timespec fallback;
		const struct timespec *fallback_req = req;
		if (rem) {
			co_h_timespec_remaining(req, start_ns, rem);
			fallback_req = rem;
		} else {
			co_h_timespec_remaining(req, start_ns, &fallback);
			fallback_req = &fallback;
		}
		errno = saved_errno;
		return real_clock_nanosleep(clock, flags, fallback_req, NULL);
	}
	return real_clock_nanosleep(clock, flags, req, rem);
}

/* ================= poll / select ================= */

/* poll() for a coroutine that is allowed to yield and has a non-zero timeout. */
static int co_poll_wait(struct pollfd *fds, nfds_t n, int timeout)
{
	const int64_t deadline = co_h_deadline(timeout);
	php_coro_waitfd stackbuf[32];
	/* Keep the kernel authoritative on an absurd nfds instead of overflowing the allocation size
	 * and then writing up to n wait entries into the undersized buffer. */
	php_coro_waitfd *w = n > SIZE_MAX / sizeof(*w) ? NULL
		: n <= 32 ? stackbuf : malloc(n * sizeof(*w));
	int result;

	if (!w) {
		return real_poll(fds, n, timeout);
	}

	for (;;) {
		/* The kernel is the authority on what is ready: it also knows POLLNVAL, POLLHUP and regular files. */
		result = real_poll(fds, n, 0);
		if (result != 0) {
			break;
		}
		bool cancel_enabled = php_coro_io_cancel_callback_enabled();
		if (cancel_enabled && php_coro_io_cancel_pending()) {
			errno = ECANCELED;
			result = -1;
			break;
		}

		const int rem = co_h_remaining_ms(deadline);

		if (deadline >= 0 && rem == 0) {
			result = 0;
			break;
		}

		int k = 0;
		bool has_unmapped_interest = false;
		bool has_nonnegative_fd = false;

		for (nfds_t i = 0; i < n; i++) {
			uint32_t ev = 0;

			if (fds[i].fd < 0) {
				continue;
			}
			has_nonnegative_fd = true;
			if (fds[i].events & ~(POLLIN | POLLRDNORM | POLLOUT | POLLWRNORM
					| POLLERR | POLLHUP | POLLNVAL)) {
				has_unmapped_interest = true;
			}
			if (fds[i].events & (POLLIN | POLLRDNORM)) {
				ev |= PHP_POLL_READ;
			}
			if (fds[i].events & (POLLOUT | POLLWRNORM)) {
				ev |= PHP_POLL_WRITE;
			}
			if (ev) {
				w[k++] = (php_coro_waitfd) { fds[i].fd, ev, 0 };
			}
		}

		if (k == 0) {
			if (!has_nonnegative_fd) {
				/* Negative fds are ignored by poll: there is no readiness to recheck between timer slices. */
				int sleep_ms = rem < 0 ? INT_MAX : rem;
				if (cancel_enabled && sleep_ms > 20) {
					sleep_ms = 20;
				}
				int sleep_result = co_h_poll_sleep_ms_interruptible(sleep_ms);
				if (sleep_result == PHP_CORO_SIGNAL || sleep_result == PHP_CORO_CANCEL) {
					result = -1;
					break;
				}
				if (sleep_result == PHP_CORO_ERROR) {
					co_hstats.poll_fallbacks++;
					result = real_poll(fds, n, rem);
					break;
				}
				if (rem >= 0 && (!cancel_enabled || co_h_remaining_ms(deadline) == 0)) {
					result = 0;
					break;
				}
				continue;
			}
			if (n == 0 && rem >= 0) {
				/* poll(NULL, 0, ms) is a sleep with no fd state to recheck. */
				int sleep_ms = cancel_enabled && rem > 20 ? 20 : rem;
				int sleep_result = co_h_poll_sleep_ms_interruptible(sleep_ms);
				if (sleep_result == PHP_CORO_SIGNAL || sleep_result == PHP_CORO_CANCEL) {
					result = -1;
					break;
				}
				if (sleep_result == PHP_CORO_ERROR) {
					co_hstats.poll_fallbacks++;
					result = real_poll(fds, n, rem);
					break;
				}
				if (!cancel_enabled || co_h_remaining_ms(deadline) == 0) {
					result = 0;
					break;
				}
				continue;
			}
			/* Preserve readiness checks for unrepresentable events without blocking the scheduler. */
			int sleep_ms = rem < 0 || rem > 1 ? 1 : rem;
			int sleep_result = co_h_poll_sleep_ms_interruptible(sleep_ms);
			if (sleep_result == PHP_CORO_SIGNAL || sleep_result == PHP_CORO_CANCEL) {
				result = -1;
				break;
			}
			if (sleep_result == PHP_CORO_ERROR) {
				co_hstats.poll_fallbacks++;
				result = real_poll(fds, n, rem);
				break;
			}
			continue;
		}

		if (has_unmapped_interest) {
			int sleep_ms = rem < 0 || rem > 1 ? 1 : rem;
			int sleep_result = co_h_poll_sleep_ms_interruptible(sleep_ms);
			if (sleep_result == PHP_CORO_SIGNAL || sleep_result == PHP_CORO_CANCEL) {
				result = -1;
				break;
			}
			if (sleep_result == PHP_CORO_ERROR) {
				co_hstats.poll_fallbacks++;
				result = real_poll(fds, n, rem);
				break;
			}
			continue;
		}

		co_hstats.yields++;
		int wait_ms = rem;
		if (cancel_enabled && (wait_ms < 0 || wait_ms > 20)) {
			wait_ms = 20;
		}

		const int r = php_coro_wait_fds_interruptible(w, k, wait_ms);

		if (r == PHP_CORO_SIGNAL) {
			errno = EINTR;
			result = -1;
			break;
		}
		if (r == PHP_CORO_ERROR) {
			/* Some pollable fds (for example PTYs) cannot be registered with epoll.
			 * Recheck them in short cooperative slices instead of blocking the scheduler in libc poll(). */
			co_hstats.poll_fallbacks++;
			int sleep_ms = rem < 0 || rem > 1 ? 1 : rem;
			int sleep_result = co_h_poll_sleep_ms_interruptible(sleep_ms);
			if (sleep_result == PHP_CORO_SIGNAL || sleep_result == PHP_CORO_CANCEL) {
				result = -1;
				break;
			}
			if (sleep_result == PHP_CORO_ERROR) {
				result = real_poll(fds, n, rem);
				break;
			}
			continue;
		}
		if (r == PHP_CORO_TIMEOUT) {
			if (cancel_enabled && php_coro_io_cancel_pending()) {
				/* Libraries that wait with poll()/select() themselves (libcurl) have no stream layer to notice the
				 * cancellation; report it the way the other wait hooks do. */
				errno = ECANCELED;
				result = -1;
				break;
			}
			if (cancel_enabled && (deadline < 0 || co_h_remaining_ms(deadline) > 0)) {
				continue;
			}
			result = real_poll(fds, n, 0);
			break;
		}
		/* READY, or CANCEL (an fd was closed, so poll() reports POLLNVAL for it): look at the kernel again */
	}

	if (w != stackbuf) {
		free(w);
	}
	return result;
}

CO_HOOK int poll(struct pollfd *fds, nfds_t n, int timeout)
{
	co_hook_init();
	if (timeout == 0 || !co_hooks_on() || !php_coro_can_yield()) {
		return real_poll(fds, n, timeout);
	}
	return co_poll_wait(fds, n, timeout);
}

/* glibc's _FORTIFY_SOURCE variant of poll(); libraries compiled with it (the system libcurl, among others) call this
 * symbol directly and would otherwise bypass the hook. Same overflow check as glibc, then the hooked wait. */
CO_HOOK int __poll_chk(struct pollfd *fds, nfds_t n, int timeout, size_t fds_len)
{
	co_hook_init();
	if (fds_len / sizeof(struct pollfd) < n) {
		abort();
	}
	if (timeout == 0 || !co_hooks_on() || !php_coro_can_yield()) {
		return real_poll(fds, n, timeout);
	}
	return co_poll_wait(fds, n, timeout);
}

CO_HOOK int select(int nfds, fd_set *rd, fd_set *wr, fd_set *ex, struct timeval *tv)
{
	co_hook_init();
	if (nfds < 0 || nfds > FD_SETSIZE || !co_hooks_on() || !php_coro_can_yield()
			|| (tv && (tv->tv_sec < 0 || tv->tv_usec < 0
				|| (tv->tv_sec == 0 && tv->tv_usec == 0)))) {
		return real_select(nfds, rd, wr, ex, tv);
	}

	int timeout;

	if (!tv) {
		timeout = -1;
	} else {
		timeout = co_h_timeval_to_ms(tv);
	}

	struct pollfd stackbuf[64];
	struct pollfd *p = nfds <= 64 ? stackbuf : malloc((size_t) nfds * sizeof(*p));
	nfds_t k = 0;
	int64_t deadline = tv ? co_h_deadline(timeout) : -1;

	if (!p) {
		return real_select(nfds, rd, wr, ex, tv);
	}
	for (int fd = 0; fd < nfds; fd++) {
		short ev = 0;

		if (rd && FD_ISSET(fd, rd)) ev |= POLLIN;
		if (wr && FD_ISSET(fd, wr)) ev |= POLLOUT;
		if (ex && FD_ISSET(fd, ex)) ev |= POLLPRI;
		if (ev) {
			p[k++] = (struct pollfd) { fd, ev, 0 };
		}
	}

	int rc = co_poll_wait(p, k, timeout);
	/* Decide POLLNVAL first: libc leaves both timeval and fd_sets untouched on EBADF. */
	bool bad_fd = false;
	for (nfds_t i = 0; rc >= 0 && i < k; i++) {
		if (p[i].revents & POLLNVAL) {
			errno = EBADF;
			bad_fd = true;
			break;
		}
	}

	if (tv && rc >= 0 && !bad_fd) {
		int64_t remaining_ms = rc == 0 ? 0 : co_h_remaining_ms(deadline);
		if (remaining_ms <= 0) {
			tv->tv_sec = 0;
			tv->tv_usec = 0;
		} else {
			tv->tv_sec = (time_t) (remaining_ms / 1000);
			tv->tv_usec = (suseconds_t) ((remaining_ms % 1000) * 1000);
		}
	}
	int ret = bad_fd ? -1 : rc;
	if (rc < 0 || bad_fd) {
		/* errno is already set */
	} else {
		if (rd) FD_ZERO(rd);
		if (wr) FD_ZERO(wr);
		if (ex) FD_ZERO(ex);
		ret = 0;
		for (nfds_t i = 0; i < k; i++) {
			const short re = p[i].revents;
			const short ev = p[i].events;

			if (rd && (ev & POLLIN) && (re & (POLLIN | POLLHUP | POLLERR))) {
				FD_SET(p[i].fd, rd);
				ret++;
			}
			if (wr && (ev & POLLOUT) && (re & (POLLOUT | POLLERR))) {
				FD_SET(p[i].fd, wr);
				ret++;
			}
			if (ex && (ev & POLLPRI) && (re & POLLPRI)) {
				FD_SET(p[i].fd, ex);
				ret++;
			}
		}
	}
	if (p != stackbuf) {
		free(p);
	}
	return ret;
}

/* ================= reading ================= */

CO_HOOK ssize_t read(int fd, void *buf, size_t n)
{
	co_hook_init();
	if (n == 0) {
		return real_read(fd, buf, n);
	}

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb) {
		return real_read(fd, buf, n);
	}
	return CO_RETRY(fd, POLLIN, h->rcv_ms, real_read(fd, buf, n));
}

static bool co_h_iovcnt_exceeds_limit(int cnt)
{
#ifdef IOV_MAX
	return cnt > IOV_MAX;
#elif defined(_SC_IOV_MAX)
	long max_iov = sysconf(_SC_IOV_MAX);
	return max_iov > 0 && (long) cnt > max_iov;
#else
	(void) cnt;
	return false;
#endif
}

CO_HOOK ssize_t readv(int fd, const struct iovec *iov, int cnt)
{
	co_hook_init();
	if (cnt <= 0 || co_h_iovcnt_exceeds_limit(cnt)) {
		return real_readv(fd, iov, cnt);
	}

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb) {
		return real_readv(fd, iov, cnt);
	}
	return CO_RETRY(fd, POLLIN, h->rcv_ms, real_readv(fd, iov, cnt));
}

static int co_wait_oob_priority(int fd, int64_t deadline)
{
	for (;;) {
		if (php_coro_io_cancel_pending()) {
			errno = ECANCELED;
			return -1;
		}

		struct pollfd urgent = { fd, POLLPRI, 0 };
		int ready = real_poll(&urgent, 1, 0);
		if (ready > 0 && (urgent.revents & (POLLPRI | POLLERR | POLLHUP | POLLNVAL))) {
			return 1;
		}
		if (ready < 0 && errno != EINTR) {
			return -1;
		}

		int remaining = co_h_remaining_ms(deadline);
		if (deadline >= 0 && remaining == 0) {
			errno = EAGAIN;
			return 0;
		}
		int sleep_result = co_h_poll_sleep_ms_interruptible(remaining < 0 || remaining > 1 ? 1 : remaining);
		if (sleep_result != PHP_CORO_READY) {
			if (sleep_result != PHP_CORO_SIGNAL) {
				errno = EIO;
			}
			return -1;
		}
	}
}

static bool co_hfd_is_stream_socket(int fd)
{
	int socket_type;
	socklen_t socket_type_len = sizeof(socket_type);
	return getsockopt(fd, SOL_SOCKET, SO_TYPE, &socket_type, &socket_type_len) == 0
		&& socket_type == SOCK_STREAM;
}

static bool co_hfd_supports_oob(int fd)
{
	struct sockaddr_storage address;
	socklen_t address_len = sizeof(address);
	if (getsockname(fd, (struct sockaddr *) &address, &address_len) != 0) {
		return false;
	}
	return address.ss_family == AF_INET || address.ss_family == AF_INET6;
}

static bool co_hfd_is_unix_stream_socket(int fd)
{
	struct sockaddr address;
	socklen_t address_len = sizeof(address);
	return getsockname(fd, &address, &address_len) == 0
		&& address_len >= sizeof(address.sa_family) && address.sa_family == AF_UNIX
		&& co_hfd_is_stream_socket(fd);
}

static bool co_would_block(int error)
{
	if (error == EAGAIN) {
		return true;
	}
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
	return error == EWOULDBLOCK;
#else
	return false;
#endif
}

CO_HOOK ssize_t recv(int fd, void *buf, size_t n, int flags)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	/* MSG_DONTWAIT: the caller asked not to wait. PHP's stream layer does this after polling itself. */
	if (!h || h->user_nb || (flags & MSG_DONTWAIT)) {
		return real_recv(fd, buf, n, flags);
	}
	if ((flags & MSG_OOB) && (!co_hfd_is_stream_socket(fd) || !co_hfd_supports_oob(fd))) {
		return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recv(fd, buf, n, flags));
	}
	if (flags & MSG_OOB) {
		const int64_t deadline = co_h_deadline(h->rcv_ms);
		for (;;) {
			if (co_wait_oob_priority(fd, deadline) <= 0) {
				return -1;
			}
			ssize_t received = real_recv(fd, buf, n, flags);
			if (received >= 0 || !co_would_block(errno)) {
				return received;
			}
		}
	}
	if ((flags & (MSG_WAITALL | MSG_PEEK)) == (MSG_WAITALL | MSG_PEEK)) {
		int socket_type;
		socklen_t socket_type_len = sizeof(socket_type);
		if (getsockopt(fd, SOL_SOCKET, SO_TYPE, &socket_type, &socket_type_len) != 0
			|| socket_type != SOCK_STREAM) {
			return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recv(fd, buf, n, flags));
		}
		const int tmo = h->rcv_ms;
		const int64_t deadline = co_h_deadline(tmo);
		ssize_t partial = 0;

		for (;;) {
			if (php_coro_io_cancel_pending()) {
				errno = ECANCELED;
				return -1;
			}
			ssize_t peeked = real_recv(fd, buf, n, flags & ~MSG_WAITALL);
			if (peeked >= 0) {
				if ((size_t) peeked >= n || peeked == 0) {
					return peeked;
				}
				partial = peeked;
				struct pollfd state = { fd, POLLIN | POLLHUP, 0 };
#ifdef POLLRDHUP
				state.events |= POLLRDHUP;
#endif
				if (real_poll(&state, 1, 0) > 0 && (state.revents & (POLLHUP
#ifdef POLLRDHUP
					| POLLRDHUP
#endif
					))) {
					return partial;
				}
			} else if (errno == EINTR) {
				return partial ? partial : -1;
			} else if (errno != EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
				&& errno != EWOULDBLOCK
#endif
				) {
				return partial ? partial : -1;
			}
			int remaining = co_h_remaining_ms(deadline);
			if (deadline >= 0 && remaining == 0) {
				if (!partial) errno = EAGAIN;
				return partial ? partial : -1;
			}
			int sleep_result = php_coro_sleep_ms_interruptible(remaining < 0 || remaining > 1 ? 1 : remaining);
			if (sleep_result == PHP_CORO_SIGNAL || sleep_result == PHP_CORO_CANCEL) {
				errno = sleep_result == PHP_CORO_CANCEL ? ECANCELED : EINTR;
				return partial ? partial : -1;
			}
			if (sleep_result == PHP_CORO_ERROR) {
				errno = EIO;
				return partial ? partial : -1;
			}
		}
	}
	if ((flags & MSG_WAITALL) && !co_hfd_is_stream_socket(fd)) {
		return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recv(fd, buf, n, flags));
	}
	if (flags & MSG_WAITALL) {
		/* the kernel would honour it only for blocking sockets */
		size_t got = 0;
		const int64_t deadline = co_h_deadline(h->rcv_ms);		/* Capture SO_RCVTIMEO once so partial bytes cannot restart the wait. */

		while (got < n) {
			ssize_t r = CO_RETRY_UNTIL(fd, POLLIN, deadline,
				real_recv(fd, (char *) buf + got, n - got, flags & ~MSG_WAITALL));

			if (r < 0) {
				return got ? (ssize_t) got : -1;
			}
			if (r == 0) {
				break;
			}
			got += (size_t) r;
		}
		return (ssize_t) got;
	}
	return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recv(fd, buf, n, flags));
}

static ssize_t co_recvfrom_peek_waitall_stream(int fd, void *buf, size_t n, int flags,
	__SOCKADDR_ARG addr, socklen_t *__restrict alen, int timeout_ms)
{
	if (n == 0) {
		return real_recvfrom(fd, buf, n, flags & ~MSG_WAITALL, addr, alen);
	}
	const int64_t deadline = co_h_deadline(timeout_ms);
	ssize_t partial = 0;
	for (;;) {
		if (php_coro_io_cancel_pending()) {
			errno = ECANCELED;
			return -1;
		}
		ssize_t peeked = real_recvfrom(fd, buf, n, flags & ~MSG_WAITALL, addr, alen);
		if (peeked >= 0) {
			if ((size_t) peeked >= n || peeked == 0) {
				return peeked;
			}
			partial = peeked;
			struct pollfd state = { fd, POLLIN | POLLHUP, 0 };
#ifdef POLLRDHUP
			state.events |= POLLRDHUP;
#endif
			if (real_poll(&state, 1, 0) > 0 && (state.revents & (POLLHUP
#ifdef POLLRDHUP
				| POLLRDHUP
#endif
				))) {
				return partial;
			}
		} else if (errno == EINTR) {
			return partial ? partial : -1;
		} else if (!co_would_block(errno)) {
			return partial ? partial : -1;
		}
		int remaining = co_h_remaining_ms(deadline);
		if (deadline >= 0 && remaining == 0) {
			if (!partial) errno = EAGAIN;
			return partial ? partial : -1;
		}
		int sleep_result = php_coro_sleep_ms_interruptible(remaining < 0 || remaining > 1 ? 1 : remaining);
		if (sleep_result == PHP_CORO_SIGNAL || sleep_result == PHP_CORO_CANCEL) {
			errno = sleep_result == PHP_CORO_CANCEL ? ECANCELED : EINTR;
			return partial ? partial : -1;
		}
		if (sleep_result == PHP_CORO_ERROR) {
			errno = EIO;
			return partial ? partial : -1;
		}
	}
}

CO_HOOK ssize_t recvfrom(int fd, void *__restrict buf, size_t n, int flags, __SOCKADDR_ARG addr, socklen_t *__restrict alen)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb || (flags & MSG_DONTWAIT)) {
		return real_recvfrom(fd, buf, n, flags, addr, alen);
	}
	if ((flags & MSG_OOB) && (!co_hfd_is_stream_socket(fd) || !co_hfd_supports_oob(fd))) {
		return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recvfrom(fd, buf, n, flags, addr, alen));
	}
	if (flags & MSG_OOB) {
		const int64_t deadline = co_h_deadline(h->rcv_ms);
		for (;;) {
			if (co_wait_oob_priority(fd, deadline) <= 0) {
				return -1;
			}
			ssize_t received = real_recvfrom(fd, buf, n, flags, addr, alen);
			if (received >= 0 || !co_would_block(errno)) {
				return received;
			}
		}
	}
	if ((flags & (MSG_WAITALL | MSG_PEEK)) == (MSG_WAITALL | MSG_PEEK)
			&& co_hfd_is_stream_socket(fd)) {
		return co_recvfrom_peek_waitall_stream(fd, buf, n, flags, addr, alen, h->rcv_ms);
	}
	if ((flags & MSG_WAITALL) && !(flags & MSG_PEEK) && co_hfd_is_stream_socket(fd)) {
		if (n == 0) {
			return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recvfrom(fd, buf, n, flags, addr, alen));
		}
		size_t received_total = 0;
		const int64_t deadline = co_h_deadline(h->rcv_ms);
		while (received_total < n) {
			ssize_t received;
			if (received_total == 0) {
				received = CO_RETRY_UNTIL(fd, POLLIN, deadline,
					real_recvfrom(fd, buf, n, flags & ~MSG_WAITALL, addr, alen));
			} else {
				received = CO_RETRY_UNTIL(fd, POLLIN, deadline,
					real_recv(fd, (char *) buf + received_total, n - received_total,
						flags & ~MSG_WAITALL));
			}
			if (received < 0) {
				return received_total ? (ssize_t) received_total : -1;
			}
			if (received == 0) {
				break;
			}
			received_total += (size_t) received;
		}
		return (ssize_t) received_total;
	}
	return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recvfrom(fd, buf, n, flags, addr, alen));
}

static ssize_t co_recvmsg_peek_waitall_stream(int fd, struct msghdr *msg, int flags, int timeout_ms)
{
	/* Same IOV_MAX guard as the sendmsg continuation path: the kernel rejects this before reading
	 * the user iovec array, so the helper must not walk or allocate it first. */
	if (msg->msg_control || msg->msg_controllen != 0 || !msg->msg_iov
		|| msg->msg_iovlen == 0 || msg->msg_iovlen > 1024) {
		return CO_RETRY(fd, POLLIN, timeout_ms, real_recvmsg(fd, msg, flags));
	}
	size_t total_length = 0;
	for (size_t i = 0; i < msg->msg_iovlen; i++) {
		if (msg->msg_iov[i].iov_len > SIZE_MAX - total_length) {
			return CO_RETRY(fd, POLLIN, timeout_ms, real_recvmsg(fd, msg, flags));
		}
		total_length += msg->msg_iov[i].iov_len;
	}
	if (total_length == 0) {
		return real_recvmsg(fd, msg, flags & ~MSG_WAITALL);
	}

	const int64_t deadline = co_h_deadline(timeout_ms);
	ssize_t partial = 0;
	for (;;) {
		if (php_coro_io_cancel_pending()) {
			errno = ECANCELED;
			return -1;
		}
		ssize_t peeked = real_recvmsg(fd, msg, flags & ~MSG_WAITALL);
		if (peeked >= 0) {
			if ((size_t) peeked >= total_length || peeked == 0
				|| (msg->msg_flags & (MSG_CTRUNC | MSG_TRUNC))) {
				return peeked;
			}
			partial = peeked;
			struct pollfd state = { fd, POLLIN | POLLHUP, 0 };
#ifdef POLLRDHUP
			state.events |= POLLRDHUP;
#endif
			if (real_poll(&state, 1, 0) > 0 && (state.revents & (POLLHUP
#ifdef POLLRDHUP
				| POLLRDHUP
#endif
				))) {
				return partial;
			}
		} else if (errno == EINTR) {
			return partial ? partial : -1;
		} else if (!co_would_block(errno)) {
			return partial ? partial : -1;
		}
		int remaining = co_h_remaining_ms(deadline);
		if (deadline >= 0 && remaining == 0) {
			if (!partial) errno = EAGAIN;
			return partial ? partial : -1;
		}
		int sleep_result = php_coro_sleep_ms_interruptible(remaining < 0 || remaining > 1 ? 1 : remaining);
		if (sleep_result == PHP_CORO_SIGNAL || sleep_result == PHP_CORO_CANCEL) {
			errno = sleep_result == PHP_CORO_CANCEL ? ECANCELED : EINTR;
			return partial ? partial : -1;
		}
		if (sleep_result == PHP_CORO_ERROR) {
			errno = EIO;
			return partial ? partial : -1;
		}
	}
}

static ssize_t co_recvmsg_waitall_stream(int fd, struct msghdr *msg, int flags, int timeout_ms)
{
	if ((flags & MSG_PEEK) || (!msg->msg_control && msg->msg_controllen != 0)
		|| !msg->msg_iov || msg->msg_iovlen == 0 || msg->msg_iovlen > 1024) {
		return CO_RETRY(fd, POLLIN, timeout_ms, real_recvmsg(fd, msg, flags));
	}

	size_t total_length = 0;
	for (size_t i = 0; i < msg->msg_iovlen; i++) {
		if (msg->msg_iov[i].iov_len > SIZE_MAX - total_length) {
			return CO_RETRY(fd, POLLIN, timeout_ms, real_recvmsg(fd, msg, flags));
		}
		total_length += msg->msg_iov[i].iov_len;
	}
	if (total_length == 0) {
		return real_recvmsg(fd, msg, flags);
	}

	struct iovec *iov = malloc(msg->msg_iovlen * sizeof(*iov));
	if (!iov) {
		return CO_RETRY(fd, POLLIN, timeout_ms, real_recvmsg(fd, msg, flags));
	}
	const size_t iov_count = msg->msg_iovlen;
	const struct sockaddr *name = msg->msg_name;
	const socklen_t name_length = msg->msg_namelen;
	const size_t control_length = msg->msg_controllen;
	const int64_t deadline = co_h_deadline(timeout_ms);
	size_t received_total = 0;
	bool first = true;
	int output_flags = 0;
	socklen_t output_name_length = name_length;
	size_t output_control_length = 0;

	while (received_total < total_length) {
		size_t skip = received_total;
		size_t remaining_count = 0;
		for (size_t i = 0; i < iov_count; i++) {
			if (skip >= msg->msg_iov[i].iov_len) {
				skip -= msg->msg_iov[i].iov_len;
				continue;
			}
			iov[remaining_count] = msg->msg_iov[i];
			iov[remaining_count].iov_base = (char *) iov[remaining_count].iov_base + skip;
			iov[remaining_count].iov_len -= skip;
			skip = 0;
			remaining_count++;
		}

		struct msghdr attempt = *msg;
		attempt.msg_name = first ? (void *) name : NULL;
		attempt.msg_namelen = first ? name_length : 0;
		attempt.msg_controllen = control_length;
		attempt.msg_flags = 0;
		attempt.msg_iov = iov;
		attempt.msg_iovlen = remaining_count;
		ssize_t received = CO_RETRY_UNTIL(fd, POLLIN, deadline,
			real_recvmsg(fd, &attempt, flags & ~MSG_WAITALL));
		if (received < 0) {
			free(iov);
			msg->msg_flags = output_flags;
			msg->msg_controllen = output_control_length;
			if (first && name) {
				msg->msg_namelen = output_name_length;
			}
			return received_total ? (ssize_t) received_total : -1;
		}
		if (first && name) {
			output_name_length = attempt.msg_namelen;
		}
		output_flags |= attempt.msg_flags;
		output_control_length = attempt.msg_controllen;
		first = false;
		if (received == 0) {
			break;
		}
		received_total += (size_t) received;
		if (attempt.msg_controllen > 0 || (attempt.msg_flags & MSG_CTRUNC)) {
			break;
		}
	}
	free(iov);
	msg->msg_flags = output_flags;
	msg->msg_controllen = output_control_length;
	if (name) {
		msg->msg_namelen = output_name_length;
	}
	return (ssize_t) received_total;
}

CO_HOOK ssize_t recvmsg(int fd, struct msghdr *msg, int flags)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb || (flags & MSG_DONTWAIT)) {
		return real_recvmsg(fd, msg, flags);
	}
	/* Let the kernel report EFAULT instead of dereferencing a NULL msghdr in the WAITALL/OOB helpers. */
	if (!msg) {
		return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recvmsg(fd, msg, flags));
	}
	if ((flags & MSG_OOB) && (!co_hfd_is_stream_socket(fd) || !co_hfd_supports_oob(fd))) {
		return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recvmsg(fd, msg, flags));
	}
	if (flags & MSG_OOB) {
		const int64_t deadline = co_h_deadline(h->rcv_ms);
		for (;;) {
			if (co_wait_oob_priority(fd, deadline) <= 0) {
				return -1;
			}
			ssize_t received = real_recvmsg(fd, msg, flags);
			if (received >= 0 || !co_would_block(errno)) {
				return received;
			}
		}
	}
	if ((flags & (MSG_WAITALL | MSG_PEEK)) == (MSG_WAITALL | MSG_PEEK)
			&& co_hfd_is_stream_socket(fd)) {
		return co_recvmsg_peek_waitall_stream(fd, msg, flags, h->rcv_ms);
	}
	if ((flags & MSG_WAITALL) && !(flags & MSG_PEEK) && co_hfd_is_stream_socket(fd)) {
		return co_recvmsg_waitall_stream(fd, msg, flags, h->rcv_ms);
	}
	return CO_RETRY(fd, POLLIN, h->rcv_ms, real_recvmsg(fd, msg, flags));
}

/* ================= writing ================= */

/* A blocking write() returns only when everything is written; a non-blocking one may stop halfway. */
CO_HOOK ssize_t write(int fd, const void *buf, size_t n)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb) {
		return real_write(fd, buf, n);
	}
	if (n == 0) {
		return CO_RETRY(fd, POLLOUT, h->snd_ms, real_write(fd, buf, n));
	}

	size_t done = 0;
	const int64_t deadline = co_h_deadline(h->snd_ms);
			/* capture the operation timeout before yielding; h may move if the fd table grows */

	while (done < n) {
		ssize_t r = CO_RETRY_UNTIL(fd, POLLOUT, deadline,
			real_write(fd, (const char *) buf + done, n - done));

		if (r < 0) {
			return done ? (ssize_t) done : -1;
		}
		if (r == 0) {
			break;
		}
		done += (size_t) r;
	}
	return (ssize_t) done;
}

/* Move the iovec cursor forward by n already-written bytes. Returns false once all vectors are consumed. */
static bool co_h_iov_consume(struct iovec **iov, size_t *cnt, size_t n)
{
	while (*cnt && n >= (*iov)->iov_len) {
		n -= (*iov)->iov_len;
		(*iov)++;
		(*cnt)--;
	}
	if (!*cnt) {
		return false;
	}
	(*iov)->iov_base = (char *) (*iov)->iov_base + n;
	(*iov)->iov_len -= n;
	return true;
}

CO_HOOK ssize_t writev(int fd, const struct iovec *iov, int cnt)
{
	co_hook_init();
	if (!iov || cnt <= 0 || co_h_iovcnt_exceeds_limit(cnt)) {
		return real_writev(fd, iov, cnt);
	}

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb) {
		return real_writev(fd, iov, cnt);
	}
	/* A blocking writev() writes everything; the kernel socket is O_NONBLOCK only because of the hook,
	 * so keep going with the remaining vectors instead of exposing a short count to the caller.
	 * Datagram records must not be split into several messages. */
	if (!co_hfd_is_stream_socket(fd)) {
		return CO_RETRY(fd, POLLOUT, h->snd_ms, real_writev(fd, iov, cnt));
	}
	{
		struct iovec cur[cnt];
		struct iovec *p = cur;
		size_t left = cnt, done = 0;
		const int64_t deadline = co_h_deadline(h->snd_ms);

		memcpy(cur, iov, cnt * sizeof(cur[0]));
		while (left) {
			ssize_t r = CO_RETRY_UNTIL(fd, POLLOUT, deadline, real_writev(fd, p, (int) left));
			if (r < 0) {
				return done ? (ssize_t) done : -1;
			}
			if (r == 0) {
				break;
			}
			done += (size_t) r;
			if (!co_h_iov_consume(&p, &left, (size_t) r)) {
				break;
			}
		}
		return (ssize_t) done;
	}
}

CO_HOOK ssize_t send(int fd, const void *buf, size_t n, int flags)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb || (flags & MSG_DONTWAIT)) {
		return real_send(fd, buf, n, flags);
	}
	if (n == 0) {
		return CO_RETRY(fd, POLLOUT, h->snd_ms, real_send(fd, buf, n, flags));
	}

	size_t done = 0;
	const int64_t deadline = co_h_deadline(h->snd_ms);
			/* capture the operation timeout before yielding; h may move if the fd table grows */

	while (done < n) {
		ssize_t r = CO_RETRY_UNTIL(fd, POLLOUT, deadline,
			real_send(fd, (const char *) buf + done, n - done, flags));

		if (r < 0) {
			return done ? (ssize_t) done : -1;
		}
		if (r == 0) {
			break;
		}
		done += (size_t) r;
	}
	return (ssize_t) done;
}

CO_HOOK ssize_t sendto(int fd, const void *buf, size_t n, int flags, __CONST_SOCKADDR_ARG addr, socklen_t alen)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb || (flags & MSG_DONTWAIT)) {
		return real_sendto(fd, buf, n, flags, addr, alen);
	}
	if (!co_hfd_is_stream_socket(fd)) {
		return CO_RETRY(fd, POLLOUT, h->snd_ms, real_sendto(fd, buf, n, flags, addr, alen));
	}
	{
		size_t done = 0;
		const int64_t deadline = co_h_deadline(h->snd_ms);

		while (done < n) {
			ssize_t r = CO_RETRY_UNTIL(fd, POLLOUT, deadline,
				real_sendto(fd, (const char *) buf + done, n - done, flags, addr, alen));
			if (r < 0) {
				return done ? (ssize_t) done : -1;
			}
			if (r == 0) {
				break;
			}
			done += (size_t) r;
		}
		return (ssize_t) done;
	}
}

CO_HOOK ssize_t sendmsg(int fd, const struct msghdr *msg, int flags)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb || (flags & MSG_DONTWAIT)) {
		return real_sendmsg(fd, msg, flags);
	}
	/* Stream sockets continue with the remaining iovecs; datagrams must remain one message. */
	if (!co_hfd_is_stream_socket(fd) || !msg || !msg->msg_iov
		|| !msg->msg_iovlen || msg->msg_iovlen > 1024) {
		return CO_RETRY(fd, POLLOUT, h->snd_ms, real_sendmsg(fd, msg, flags));
	}
	{
		struct iovec cur[msg->msg_iovlen];
		struct iovec *p = cur;
		struct msghdr cur_msg = *msg;
		size_t left = msg->msg_iovlen, done = 0;
		const int64_t deadline = co_h_deadline(h->snd_ms);

		memcpy(cur, msg->msg_iov, left * sizeof(cur[0]));
		cur_msg.msg_iov = p;
		cur_msg.msg_iovlen = left;
		while (left) {
			ssize_t r = CO_RETRY_UNTIL(fd, POLLOUT, deadline, real_sendmsg(fd, &cur_msg, flags));
			if (r < 0) {
				return done ? (ssize_t) done : -1;
			}
			if (r == 0) {
				break;
			}
			done += (size_t) r;
			if (!co_h_iov_consume(&p, &left, (size_t) r)) {
				break;
			}
			cur_msg.msg_iov = p;
			cur_msg.msg_iovlen = left;
			/* Control data (e.g. SCM_RIGHTS) belongs to the message, not to each continuation:
			 * the first successful sendmsg already delivered it. EAGAIN retries inside CO_RETRY_UNTIL
			 * sent no bytes, so they still carry it. */
			cur_msg.msg_control = NULL;
			cur_msg.msg_controllen = 0;
		}
		return (ssize_t) done;
	}
}

/* ================= connecting and accepting ================= */

CO_HOOK int connect(int fd, __CONST_SOCKADDR_ARG addr, socklen_t alen)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb) {
		return real_connect(fd, addr, alen);
	}

	const int64_t dl = co_h_deadline(h->snd_ms);
	const bool unix_stream = co_hfd_is_unix_stream_socket(fd);
	int r = real_connect(fd, addr, alen);

	while (r < 0 && errno == EAGAIN && unix_stream && php_coro_can_yield()) {
		if (php_coro_io_cancel_pending()) {
			errno = ECANCELED;
			return -1;
		}
		int remaining = co_h_remaining_ms(dl);
		if (dl >= 0 && remaining == 0) {
			errno = EAGAIN;
			return -1;
		}
		int sleep_result = co_h_poll_sleep_ms_interruptible(remaining < 0 || remaining > 1 ? 1 : remaining);
		if (sleep_result != PHP_CORO_READY) {
			if (sleep_result != PHP_CORO_SIGNAL) {
				errno = EIO;
			}
			return -1;
		}
		r = real_connect(fd, addr, alen);
	}

	if (r == 0 || (errno != EINPROGRESS && errno != EALREADY)) {
		return r;
	}

	const bool cancel_enabled = php_coro_io_cancel_callback_enabled();
	int w;
	for (;;) {
		if (cancel_enabled && php_coro_io_cancel_pending()) {
			errno = ECANCELED;
			return -1;
		}
		int remaining = co_h_remaining_ms(dl);
		int64_t wait_deadline = dl;
		if (cancel_enabled && (remaining < 0 || remaining > 20)) {
			wait_deadline = co_h_deadline(20);
		}
		w = co_io_wait(fd, POLLOUT, wait_deadline);
		if (w == 0 && cancel_enabled) {
			if (php_coro_io_cancel_pending()) {
				errno = ECANCELED;
				return -1;
			}
			if (dl < 0 || co_h_remaining_ms(dl) > 0) {
				continue;
			}
		}
		if (w != 0) {
			break;
		}
		errno = EINPROGRESS;			/* what the kernel reports when SO_SNDTIMEO expires */
		return -1;
	}
	if (w < 0) {
		return -1;
	}

	int err = 0;
	socklen_t elen = sizeof(err);

	if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &elen) != 0) {
		return -1;
	}
	if (err) {
		errno = err;
		return -1;
	}
	return 0;
}

CO_HOOK int accept(int fd, __SOCKADDR_ARG addr, socklen_t *__restrict alen)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb) {
		return real_accept(fd, addr, alen);
	}
	return (int) CO_RETRY(fd, POLLIN, h->rcv_ms, real_accept(fd, addr, alen));
}

CO_HOOK int accept4(int fd, __SOCKADDR_ARG addr, socklen_t *__restrict alen, int flags)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;

	if (!h || h->user_nb) {
		return real_accept4(fd, addr, alen, flags);
	}
	return (int) CO_RETRY(fd, POLLIN, h->rcv_ms, real_accept4(fd, addr, alen, flags));
}

/* ================= descriptors ================= */

CO_HOOK int close(int fd)
{
	co_hook_init();
	/* The table entry is retired in every state, as hfd_copy() records it in every state: pending metadata is keyed
	 * by fd number only, so an entry outliving its fd would be inherited by the next socket that gets this number. */
	if (co_hooks_on() || hfd_find(fd) || hfd_find_pending(fd)) {
		/* An invalid fd makes real_close() fail with EBADF; waking waiters and clearing the registration
		 * for it would mutate state for a close that never happened. Keep the original order (cleanup
		 * before real_close) so fd-number reuse cannot race with the poller cleanup. */
		int saved_errno = errno;
		int valid = fd >= 0 && real_fcntl(fd, F_GETFL) >= 0;
		errno = saved_errno;
		if (valid) {
			/* Not only registered fds: any fd may sit in the poller because a poll() waited on it,
			 * and a stale entry would swallow the events of the next fd that gets this number. */
			if (co_hooks_on() || php_coro_on_sched_thread()) {
				php_coro_fd_closed(fd);
			}
			hfd_forget(fd);
		}
	}
	return real_close(fd);
}

CO_HOOK int dup(int fd)
{
	co_hook_init();

	int r = real_dup(fd);

	if (r >= 0) {
		hfd_copy(fd, r);
	}
	return r;
}

static bool co_dup_target_arguments_valid(int oldfd, int newfd)
{
	if (oldfd < 0 || newfd < 0 || real_fcntl(oldfd, F_GETFD) < 0) {
		return false;
	}
	struct rlimit limit;
	if (getrlimit(RLIMIT_NOFILE, &limit) != 0) {
		return false;
	}
	return limit.rlim_cur == RLIM_INFINITY || (rlim_t) newfd < limit.rlim_cur;
}

/* dup2/dup3 silently close newfd. While hooks are off, only retire an existing table entry (same
 * rule as close()); invalid arguments must never trigger cleanup. */
static bool co_dup_retire_target(int oldfd, int newfd)
{
	if (!co_dup_target_arguments_valid(oldfd, newfd)) {
		return false;
	}
	return co_hooks_on() || (php_coro_on_sched_thread()
		&& (hfd_find(newfd) || hfd_find_pending(newfd)));
}

CO_HOOK int dup2(int oldfd, int newfd)
{
	co_hook_init();
	if (oldfd != newfd && co_hooks_on() && !co_dup_target_arguments_valid(oldfd, newfd)) {
		return real_dup2(oldfd, newfd);
	}
	if (oldfd != newfd && co_dup_retire_target(oldfd, newfd)) {
		php_coro_fd_closed(newfd);		/* dup2 silently closes newfd */
		hfd_forget(newfd);
	}

	int r = real_dup2(oldfd, newfd);

	if (r >= 0 && oldfd != newfd) {
		hfd_forget(r);
		hfd_copy(oldfd, r);
	}
	return r;
}

CO_HOOK int dup3(int oldfd, int newfd, int flags)
{
	co_hook_init();
	if (oldfd != newfd && co_hooks_on()
		&& ((flags & ~O_CLOEXEC) || !co_dup_target_arguments_valid(oldfd, newfd))) {
		return real_dup3(oldfd, newfd, flags);
	}
	/* With hooks off the early argument check above is skipped, so reject bad flags here too. */
	if (oldfd != newfd && !(flags & ~O_CLOEXEC) && co_dup_retire_target(oldfd, newfd)) {
		php_coro_fd_closed(newfd);
		hfd_forget(newfd);
	}

	int r = real_dup3(oldfd, newfd, flags);

	if (r >= 0 && oldfd != newfd) {
		hfd_forget(r);
		hfd_copy(oldfd, r);
	}
	return r;
}

/* ================= O_NONBLOCK and timeouts the program thinks it has ================= */

static bool co_fcntl_no_argument(int cmd)
{
	if (cmd == F_GETFD || cmd == F_GETFL) {
		return true;
	}
#ifdef F_GETOWN
	if (cmd == F_GETOWN) {
		return true;
	}
#endif
#ifdef F_GETSIG
	if (cmd == F_GETSIG) {
		return true;
	}
#endif
#ifdef F_GETLEASE
	if (cmd == F_GETLEASE) {
		return true;
	}
#endif
#ifdef F_GETPIPE_SZ
	if (cmd == F_GETPIPE_SZ) {
		return true;
	}
#endif
#ifdef F_GET_SEALS
	if (cmd == F_GET_SEALS) {
		return true;
	}
#endif
	return false;
}

CO_HOOK int fcntl(int fd, int cmd, ...)
{
	co_hook_init();

	co_hfd *h = co_hooks_on() ? hfd_find(fd) : NULL;
	co_hfd *pending = co_hooks_on() ? hfd_pending_of(fd) : NULL;
	if (!h && pending) {
		h = hfd_find_group(pending->alias_group);
	}
	if (cmd == F_GETFL) {
		int r = real_fcntl(fd, cmd);

		if (r >= 0 && ((h && !h->user_nb) || (!h && pending && !pending->user_nb))) {
			r &= ~O_NONBLOCK;		/* hide what we did */
		}
		return r;
	}
	if (co_fcntl_no_argument(cmd)) {
		return real_fcntl(fd, cmd);
	}

	va_list ap;
	va_start(ap, cmd);
	const uintptr_t arg = va_arg(ap, uintptr_t);
	va_end(ap);

	switch (cmd) {
		case F_SETFL:
			if (h) {
				int r = real_fcntl(fd, cmd, (int) (arg | O_NONBLOCK));	/* the kernel flag stays on */
				if (r == 0) {
					hfd_set_user_nb(h, (arg & O_NONBLOCK) != 0);
				}
				return r;
			}
			if (pending) {
				int r = real_fcntl(fd, cmd, (int) arg);
				if (r == 0) {
					hfd_set_user_nb(pending, (arg & O_NONBLOCK) != 0);
				}
				return r;
			}
			break;
		case F_DUPFD:
		case F_DUPFD_CLOEXEC: {
			int r = real_fcntl(fd, cmd, (int) arg);

			if (r >= 0) {
				hfd_copy(fd, r);
			}
			return r;
		}
		case F_SETLKW:
#if defined(F_OFD_SETLKW) && defined(F_OFD_SETLK)
		case F_OFD_SETLKW:
#endif
			/* Blocking record locks must not stop every other request of this worker. */
			if (co_hooks_on() && php_coro_can_yield()) {
				int delay = 1;
				int lock_cmd = F_SETLK;
#if defined(F_OFD_SETLKW) && defined(F_OFD_SETLK)
				if (cmd == F_OFD_SETLKW) {
					lock_cmd = F_OFD_SETLK;
				}
#endif
				for (;;) {
					if (php_coro_io_cancel_pending()) {
						errno = ECANCELED;
						return -1;
					}
					int r = real_fcntl(fd, lock_cmd, (void *) arg);

					if (r == 0 || (errno != EAGAIN && errno != EACCES)) {
						return r;
					}
					co_hstats.flock_polls++;
					int sleep_result = co_h_sleep_ms_interruptible(delay);
					if (sleep_result == PHP_CORO_CANCEL) {
						errno = ECANCELED;
						return -1;
					}
					if (sleep_result == PHP_CORO_SIGNAL) {
						errno = EINTR;
						return -1;
					}
					if (sleep_result != PHP_CORO_READY) {
						break;
					}
					if (delay < 20) {
						delay *= 2;
					}
				}
			}
			break;
		default:
			break;
	}
	return real_fcntl(fd, cmd, arg);
}

static bool co_ioctl_no_argument(unsigned long req)
{
#ifdef FIOCLEX
	if (req == FIOCLEX) {
		return true;
	}
#endif
#ifdef FIONCLEX
	if (req == FIONCLEX) {
		return true;
	}
#endif
	return false;
}

CO_HOOK int ioctl(int fd, unsigned long req, ...)
{
	co_hook_init();
	if (co_ioctl_no_argument(req)) {
		return real_ioctl(fd, req);
	}

	va_list ap;
	va_start(ap, req);
	void *arg = va_arg(ap, void *);
	va_end(ap);
	if (req == FIONBIO && arg && co_hooks_on()) {
		co_hfd *h = hfd_find(fd);
		co_hfd *pending = hfd_pending_of(fd);
		if (!h && pending) {
			h = hfd_find_group(pending->alias_group);
		}

		if (h || pending) {
			/* Let the kernel safely validate/copy the user pointer before changing virtual state. */
			int result = real_ioctl(fd, req, arg);
			if (result != 0) {
				return result;
			}
			int flags = real_fcntl(fd, F_GETFL);
			if (flags < 0) {
				return -1;
			}
			hfd_set_user_nb(h ? h : pending, (flags & O_NONBLOCK) != 0);
			if (h && !(flags & O_NONBLOCK)) {
				return real_fcntl(fd, F_SETFL, flags | O_NONBLOCK);
			}
			return 0;
		}
	}
	return real_ioctl(fd, req, arg);
}

CO_HOOK int setsockopt(int fd, int level, int opt, const void *val, socklen_t len)
{
	co_hook_init();

	int r = real_setsockopt(fd, level, opt, val, len);

	/* The kernel ignores SO_RCVTIMEO/SO_SNDTIMEO on a non-blocking fd, so the hooks have to honour them. */
	if (r == 0 && level == SOL_SOCKET && (opt == SO_RCVTIMEO || opt == SO_SNDTIMEO)
			&& val && len >= sizeof(struct timeval) && co_hooks_on()) {
		co_hfd *h = hfd_find(fd);
		if (!h) {
			h = hfd_pending_of(fd);
		}

		if (h) {
			const int ms = co_h_timeval_ms((const struct timeval *) val);

			hfd_set_timeout(h, opt, ms);
		}
	}
	return r;
}

PHPAPI bool php_coro_hook_fd_registered(int fd)
{
	return hfd_find(fd) != NULL;
}

/* A registered socket the program believes to be blocking is non-blocking in the kernel; a syscall that bypasses
 * the hook's write() (sendfile(), splice()) then sees EAGAIN where a stock socket would have waited. */
PHPAPI bool php_coro_hook_fd_blocking(int fd)
{
	co_hfd *h = hfd_find(fd);

	return h != NULL && !h->user_nb && co_hooks_on();
}

PHPAPI size_t php_coro_hook_fd_table_len(void)
{
	return co_hfds_len;
}

/* For tests: put the table back to its initial size, so a later registration really reallocs it. Entries at
 * or above the new length are dropped; the caller must not have registered anything there. */
PHPAPI size_t php_coro_hook_fd_table_shrink(void)
{
	if (co_hfds_len <= 64) {
		return co_hfds_len;
	}
	co_hfd *t = realloc(co_hfds, 64 * sizeof(*t));

	if (!t) {
		return co_hfds_len;
	}
	co_hfds = t;
	co_hfds_len = 64;
	return co_hfds_len;
}

/* ================= locks and children ================= */

/* Two coroutines of one worker that flock() the same file through different open() calls (the session handler
 * does exactly that) would block the whole thread, including the one that holds the lock. */
CO_HOOK int flock(int fd, int op)
{
	co_hook_init();
	if ((op & (LOCK_NB | LOCK_UN)) || !co_hooks_on() || !php_coro_can_yield()) {
		return real_flock(fd, op);
	}

	int delay = 1;

	for (;;) {
		int r = real_flock(fd, op | LOCK_NB);

		if (r == 0 || errno != EWOULDBLOCK) {
			return r;
		}
		co_hstats.flock_polls++;
		int sleep_result = co_h_sleep_ms_interruptible(delay);
		if (sleep_result == PHP_CORO_SIGNAL) {
			errno = EINTR;
			return -1;
		}
		if (sleep_result == PHP_CORO_CANCEL) {
			errno = ECANCELED;
			return -1;
		}
		if (sleep_result != PHP_CORO_READY) {
			return real_flock(fd, op);
		}
		if (delay < 20) {
			delay *= 2;
		}
	}
}

CO_HOOK pid_t waitpid(pid_t pid, int *status, int options)
{
	co_hook_init();
	if ((options & WNOHANG) || !co_hooks_on() || !php_coro_can_yield()) {
		return real_waitpid(pid, status, options);
	}

	int delay = 1;

	for (;;) {
		pid_t r = real_waitpid(pid, status, options | WNOHANG);

		if (r != 0) {
			return r;					/* a child, or an error such as ECHILD */
		}
		int sleep_result = co_h_sleep_ms_interruptible(delay);
		if (sleep_result == PHP_CORO_SIGNAL) {
			errno = EINTR;
			return -1;
		}
		if (sleep_result == PHP_CORO_CANCEL) {
			errno = ECANCELED;
			return -1;
		}
		if (sleep_result != PHP_CORO_READY) {
			return real_waitpid(pid, status, options);
		}
		if (delay < 20) {
			delay *= 2;
		}
	}
}

#endif /* PHP_COROUTINE */
