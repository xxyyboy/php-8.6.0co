/* 阶段 2：libc 劫持层（main/coro/coro_hook.c）的 C 级测试。
 *
 * 被测任务用的全是普通的同步 libc 调用：sleep/usleep/nanosleep/poll/select/read/write/recv/send/connect/accept/
 * flock/waitpid。任务里没有任何协程 API。如果这些调用在协程里能与别的协程重叠，说明钩子生效；
 * 在协程外它们必须保持原样（不变量 I1）。
 *
 * 另有一组用例直接跑 PHP 代码（curl_exec、file_get_contents、fsockopen、session_start、stream_select、
 * proc_open、sleep），PHP 代码里不含任何协程相关的写法，这才是"用户代码零改动"的端到端证据。
 *
 * 需要：ZTS + debug + --enable-coroutine + embed(shared)，并由 run_coro_hook.sh 负责启动和校验 phpcotest/upstream.py。
 */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <limits.h>
#include <netinet/in.h>
#include <netdb.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>

#include "sapi/embed/php_embed.h"
#include "main/coro/php_coro.h"
#include "main/php_network.h"
#include "main/php_streams.h"
#include "TSRM.h"
#include "zend_alloc.h"
#include "zend_exceptions.h"
#include "zend_globals_macros.h"
#include "zend_globals.h"
#include "main/SAPI.h"

static int fails = 0, checks = 0;

#define CHECK(cond, ...) do { \
	checks++; \
	if (cond) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } \
	printf(__VA_ARGS__); printf("\n"); fflush(stdout); \
} while (0)

static int (*g_real_getaddrinfo)(const char *, const char *, const struct addrinfo *, struct addrinfo **);
static pthread_once_t g_real_getaddrinfo_once = PTHREAD_ONCE_INIT;
static volatile int g_test_dns_started;
static volatile int g_test_dns_finished;

static void t_resolve_real_getaddrinfo(void)
{
	*(void **) &g_real_getaddrinfo = dlsym(RTLD_NEXT, "getaddrinfo");
}

int getaddrinfo(const char *node, const char *service, const struct addrinfo *hints, struct addrinfo **res)
{
	pthread_once(&g_real_getaddrinfo_once, t_resolve_real_getaddrinfo);
	if (!g_real_getaddrinfo) {
		errno = ENOSYS;
		return EAI_SYSTEM;
	}
	if (node && !strcmp(node, "coro-delay.test")) {
		struct timespec delay = { .tv_sec = 0, .tv_nsec = 200000000L }, remaining;
		__atomic_store_n(&g_test_dns_started, 1, __ATOMIC_RELEASE);
		while (syscall(SYS_nanosleep, &delay, &remaining) < 0 && errno == EINTR) {
			delay = remaining;
		}
		int result = g_real_getaddrinfo("127.0.0.1", service, hints, res);
		__atomic_store_n(&g_test_dns_finished, 1, __ATOMIC_RELEASE);
		return result;
	}
	return g_real_getaddrinfo(node, service, hints, res);
}

static double now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

/* ---------- 在一个协程里跑一个函数，记录耗时与结果 ---------- */

typedef struct {
	int id;
	long result;
	int err;
	double t0, t1;
	char note[160];
	void *p;
	int n;
} task_t;

typedef void (*task_fn)(task_t *);

typedef struct { task_fn fn; task_t *t; } job_t;

static task_t g_poll_unmapped_peer_task;
static job_t g_poll_unmapped_peer_job;
static double g_poll_unmapped_peer_time;

static void job_main(void *a)
{
	job_t *j = a;
	j->t->t0 = now_ms();
	j->fn(j->t);
	j->t->t1 = now_ms();
}

static double run_tasks(task_fn fn, task_t *tasks, int n)
{
	static job_t jobs[512];
	for (int i = 0; i < n; i++) {
		jobs[i] = (job_t) { fn, &tasks[i] };
		php_coro_spawn(job_main, &jobs[i]);
	}
	double t = now_ms();
	php_coro_run();
	return now_ms() - t;
}

static void t_cooperative_dns_lookup(task_t *t)
{
	struct sockaddr **addresses = NULL;
	int count = php_network_getaddresses("coro-delay.test", SOCK_STREAM, &addresses, NULL);
	t->result = count > 0 && addresses && addresses[0]->sa_family == AF_INET ? 1 : -1;
	if (addresses) {
		php_network_freeaddresses(addresses);
	}
}

static void t_cooperative_dns_marker(task_t *t)
{
	double deadline = now_ms() + 1000;
	while (!__atomic_load_n(&g_test_dns_started, __ATOMIC_ACQUIRE) && now_ms() < deadline) {
		php_coro_sleep_ms(1);
	}
	t->result = __atomic_load_n(&g_test_dns_started, __ATOMIC_ACQUIRE)
		&& !__atomic_load_n(&g_test_dns_finished, __ATOMIC_ACQUIRE) ? 1 : -1;
}

/* ---------- 一个本进程内的 TCP 服务器线程：收到连接后延迟 ms 再回复 ---------- */

static int srv_port;
static pthread_t srv_th;
static volatile int srv_stop;

static void *srv_conn(void *arg)
{
	int c = (int) (long) arg;
	char buf[256];
	int ms = 0;
	int send_urgent = 0;
	ssize_t n = recv(c, buf, sizeof(buf) - 1, 0);
	int drain_total = 0;
	int drain_delay = 0;

	if (n > 0) {
		buf[n] = 0;
		send_urgent = sscanf(buf, "OOB %d", &ms) == 1;
		if (!send_urgent && sscanf(buf, "WAIT %d", &ms) != 1) ms = 0;
		if (!send_urgent && sscanf(buf, "DRAIN %d %d", &drain_total, &drain_delay) != 2) drain_total = 0;
	}
	if (drain_total > 0) {
		/* read drain_total bytes slowly (drain_delay ms per 64 KiB): the peer's socket send buffer fills up */
		const char *nl = memchr(buf, '\n', (size_t) n);
		long got = nl ? n - (nl - buf) - 1 : 0;
		long next_pause = 65536;

		while (got < drain_total) {
			if (got >= next_pause) {
				usleep((useconds_t) drain_delay * 1000);
				next_pause += 65536;
			}
			ssize_t r = recv(c, buf, sizeof(buf), 0);
			if (r <= 0) break;
			got += r;
		}
		(void) write(c, "done", 4);
		shutdown(c, SHUT_WR);
		for (int i = 0; i < 20 && recv(c, buf, sizeof(buf), 0) > 0; i++) {}
		close(c);
		return NULL;
	}
	if (ms > 0) usleep((useconds_t) ms * 1000);
	if (send_urgent) {
		(void) send(c, "!", 1, MSG_OOB);
		usleep(500000);
	} else if (write(c, "pong", 4) != 4) { /* ignore */ }
	shutdown(c, SHUT_WR);
	/* 等对端先关，避免 RST 吞掉还没读走的数据 */
	for (int i = 0; i < 20 && recv(c, buf, sizeof(buf), 0) > 0; i++) {}
	close(c);
	return NULL;
}

/* 这些线程不是调度线程，所以钩子对它们是纯透传 */
static void *srv_main(void *arg)
{
	int ls = (int) (long) arg;
	struct pollfd p = { ls, POLLIN, 0 };

	while (!srv_stop) {
		if (poll(&p, 1, 50) <= 0) continue;
		int c = accept(ls, NULL, NULL);
		if (c < 0) continue;

		pthread_t th;
		pthread_attr_t at;
		pthread_attr_init(&at);
		pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
		if (pthread_create(&th, &at, srv_conn, (void *) (long) c) != 0) close(c);
		pthread_attr_destroy(&at);
	}
	return NULL;
}

static int start_server(void)
{
	int ls = socket(AF_INET, SOCK_STREAM, 0);
	int one = 1;
	setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
	struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = 0, .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
	if (bind(ls, (struct sockaddr *) &a, sizeof(a)) != 0 || listen(ls, 512) != 0) return -1;
	socklen_t l = sizeof(a);
	getsockname(ls, (struct sockaddr *) &a, &l);
	srv_port = ntohs(a.sin_port);
	pthread_create(&srv_th, NULL, srv_main, (void *) (long) ls);
	return ls;
}

static int connect_srv(void)
{
	int s = socket(AF_INET, SOCK_STREAM, 0);
	struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(srv_port), .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
	if (connect(s, (struct sockaddr *) &a, sizeof(a)) != 0) { close(s); return -1; }
	return s;
}

/* ---------- 同步任务（任何协程 API 都没有） ---------- */

static void t_sleep(task_t *t) { sleep(1); t->result = 1; }
static void t_usleep(task_t *t) { usleep(t->n * 1000); t->result = 1; }
static void t_nanosleep(task_t *t) { struct timespec ts = { 0, (long) t->n * 1000000L }; t->result = nanosleep(&ts, NULL); }
static void t_clock_nanosleep(task_t *t) { struct timespec ts = { 0, (long) t->n * 1000000L }; t->result = clock_nanosleep(CLOCK_MONOTONIC, 0, &ts, NULL); }

static bool t_cancel_at_deadline(void *arg)
{
	return now_ms() >= *(double *) arg;
}

static void t_timer_wait_cooperative_cancel(task_t *t)
{
	double cancel_at = now_ms() + 30;
	struct timespec req = { .tv_sec = 0, .tv_nsec = 500000000L }, rem = {0};
	bool installed = php_coro_set_io_cancel_callback(t_cancel_at_deadline, &cancel_at);
	double start = now_ms();
	errno = 0;
	int usleep_result = usleep(500000);
	int usleep_error = errno;
	int usleep_elapsed = (int) (now_ms() - start);
	int nanosleep_result = nanosleep(&req, &rem);
	int nanosleep_error = errno;
	unsigned int sleep_remaining = sleep(5);
	int sleep_error = errno;
	errno = EDOM;
	int clock_result = clock_nanosleep(CLOCK_MONOTONIC, 0, &req, NULL);
	int clock_errno = errno;
	(void) php_coro_set_io_cancel_callback(NULL, NULL);
	t->n = usleep_elapsed;
	t->result = installed && usleep_result == -1 && usleep_error == ECANCELED
		&& usleep_elapsed >= 20 && usleep_elapsed < 180
		&& nanosleep_result == -1 && nanosleep_error == ECANCELED
		&& rem.tv_sec == 0 && rem.tv_nsec > 400000000L
		&& sleep_remaining == 5 && sleep_error == ECANCELED
		&& clock_result == ECANCELED && clock_errno == EDOM ? 1 : -1;
	snprintf(t->note, sizeof(t->note), "usleep=%d/%d/%dms nanosleep=%d/%d rem=%ldns sleep=%u/%d clock=%d errno=%d",
		usleep_result, usleep_error, usleep_elapsed, nanosleep_result, nanosleep_error,
		(long) rem.tv_nsec, sleep_remaining, sleep_error, clock_result, clock_errno);
}

static pthread_t g_sleep_signal_target;
static volatile sig_atomic_t g_sleep_signal_seen;
static int g_sleep_signal_send_error;

static void t_sleep_signal_handler(int signo)
{
	(void) signo;
	g_sleep_signal_seen++;
}

static void *t_sleep_signal_sender(void *arg)
{
	(void) arg;
	usleep(30000);
	g_sleep_signal_send_error = pthread_kill(g_sleep_signal_target, SIGUSR1);
	return NULL;
}

static bool t_interrupted_sleep_once(bool clock_api, double *elapsed, int *remaining_ns)
{
	pthread_t sender;
	struct timespec request = { 0, 300000000L }, remaining = {0};
	g_sleep_signal_target = pthread_self();
	g_sleep_signal_send_error = 0;
	if (pthread_create(&sender, NULL, t_sleep_signal_sender, NULL) != 0) {
		return false;
	}
	double start = now_ms();
	int result;
	int error = 0;
	if (clock_api) {
		result = clock_nanosleep(CLOCK_MONOTONIC, 0, &request, &remaining);
	} else {
		result = nanosleep(&request, &remaining);
		error = errno;
	}
	*elapsed = now_ms() - start;
	pthread_join(sender, NULL);
	*remaining_ns = (int) (remaining.tv_sec * 1000000000LL + remaining.tv_nsec);
	const int64_t expected_remaining_ns = 300000000LL - (int64_t) (*elapsed * 1000000.0);
	const int64_t remaining_error_ns = *remaining_ns - expected_remaining_ns;
	return g_sleep_signal_send_error == 0
		&& (clock_api ? result == EINTR : result == -1 && error == EINTR)
		&& *remaining_ns > 100000000 && *remaining_ns < 300000000
		&& remaining_error_ns > -500000 && remaining_error_ns < 500000
		&& *elapsed < 180;
}

static bool t_interrupted_sleep_seconds(double *elapsed, unsigned int *remaining_seconds)
{
	pthread_t sender;
	g_sleep_signal_target = pthread_self();
	g_sleep_signal_send_error = 0;
	if (pthread_create(&sender, NULL, t_sleep_signal_sender, NULL) != 0) {
		return false;
	}
	double start = now_ms();
	*remaining_seconds = sleep(2);
	*elapsed = now_ms() - start;
	pthread_join(sender, NULL);
	return g_sleep_signal_send_error == 0 && *remaining_seconds > 0
		&& *remaining_seconds <= 2 && *elapsed < 180;
}

static bool t_overflow_sleep_once(bool clock_api, double *elapsed)
{
	pthread_t sender;
	struct timespec request = { .tv_sec = (time_t) (INT64_MAX / 1000 + 1), .tv_nsec = 0 };
	g_sleep_signal_target = pthread_self();
	g_sleep_signal_send_error = 0;
	if (pthread_create(&sender, NULL, t_sleep_signal_sender, NULL) != 0) {
		return false;
	}
	double start = now_ms();
	int result;
	int error = 0;
	if (clock_api) {
		result = clock_nanosleep(CLOCK_MONOTONIC, 0, &request, NULL);
	} else {
		result = nanosleep(&request, NULL);
		error = errno;
	}
	*elapsed = now_ms() - start;
	pthread_join(sender, NULL);
	return g_sleep_signal_send_error == 0
		&& (clock_api ? result == EINTR : result == -1 && error == EINTR)
		&& *elapsed < 180;
}

static void t_sleep_timespec_overflow(task_t *t)
{
	if (sizeof(time_t) < sizeof(int64_t)) {
		t->result = 1;
		snprintf(t->note, sizeof(t->note), "time_t is narrower than int64_t");
		return;
	}
	const bool clock_api = t->n != 0;
	struct sigaction action = {0}, previous;
	action.sa_handler = t_sleep_signal_handler;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGUSR1, &action, &previous) != 0) {
		t->result = -1;
		return;
	}
	g_sleep_signal_seen = 0;
	double elapsed = 0;
	bool interrupted = t_overflow_sleep_once(clock_api, &elapsed);
	sigaction(SIGUSR1, &previous, NULL);
	t->n = (int) elapsed;
	t->result = interrupted && g_sleep_signal_seen == 1 ? 1 : -1;
	snprintf(t->note, sizeof(t->note), "%s interrupted at %.0fms signals=%d",
		clock_api ? "clock_nanosleep" : "nanosleep", elapsed, (int) g_sleep_signal_seen);
}

static void t_sleep_interrupted(task_t *t)
{
	struct sigaction action = {0}, previous;
	action.sa_handler = t_sleep_signal_handler;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGUSR1, &action, &previous) != 0) {
		t->result = -1;
		return;
	}
	g_sleep_signal_seen = 0;
	double nanosleep_elapsed = 0, clock_elapsed = 0, sleep_elapsed = 0;
	int nanosleep_remaining = 0, clock_remaining = 0;
	unsigned int sleep_remaining = 0;
	bool nanosleep_ok = t_interrupted_sleep_once(false, &nanosleep_elapsed, &nanosleep_remaining);
	bool clock_ok = t_interrupted_sleep_once(true, &clock_elapsed, &clock_remaining);
	bool sleep_ok = t_interrupted_sleep_seconds(&sleep_elapsed, &sleep_remaining);
	sigaction(SIGUSR1, &previous, NULL);
	t->n = (int) nanosleep_elapsed;
	t->result = nanosleep_ok && clock_ok && sleep_ok && g_sleep_signal_seen == 3 ? 1 : -2;
	snprintf(t->note, sizeof(t->note), "nanosleep=%.0fms rem=%dms clock=%.0fms rem=%dms sleep=%.0fms rem=%us signals=%d",
		nanosleep_elapsed, nanosleep_remaining / 1000000, clock_elapsed, clock_remaining / 1000000,
		sleep_elapsed, sleep_remaining, (int) g_sleep_signal_seen);
}

static void t_tcp_recv(task_t *t)
{
	int s = connect_srv();
	char buf[16] = {0};
	if (s < 0) { t->result = -1; return; }
	char req[32];
	snprintf(req, sizeof(req), "WAIT %d", t->n);
	if (send(s, req, strlen(req), 0) < 0) { t->result = -2; close(s); return; }
	ssize_t n = recv(s, buf, sizeof(buf), 0);
	t->result = (n == 4 && !memcmp(buf, "pong", 4)) ? 1 : -3;
	t->err = errno;
	close(s);
}

static void t_tcp_recv_oob(task_t *t)
{
	int api = t->n;
	int s = connect_srv();
	if (s < 0) { t->result = -1; return; }
	struct timeval timeout = { 0, 200000 };
	if (setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0
		|| send(s, "OOB 20", 6, 0) != 6) {
		close(s);
		t->result = -2;
		return;
	}
	char urgent = 0;
	double start = now_ms();
	ssize_t received;
	if (api == 1) {
		received = recvfrom(s, &urgent, 1, MSG_OOB, NULL, NULL);
	} else if (api == 2) {
		struct iovec iov = { .iov_base = &urgent, .iov_len = 1 };
		struct msghdr msg = {0};
		msg.msg_iov = &iov;
		msg.msg_iovlen = 1;
		received = recvmsg(s, &msg, MSG_OOB);
	} else {
		received = recv(s, &urgent, 1, MSG_OOB);
	}
	t->n = (int) (now_ms() - start);
	t->result = received == 1 && urgent == '!' && t->n < 180 ? 1 : -3;
	t->err = errno;
	close(s);
}

static void t_tcp_recv_oob_interrupted(task_t *t)
{
	int api = t->n;
	int s = connect_srv();
	if (s < 0) { t->result = -1; return; }
	struct timeval timeout = { 0, 600000 };
	if (setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0
		|| send(s, "OOB 400", 7, 0) != 7) {
		close(s);
		t->result = -2;
		return;
	}
	struct sigaction action = {0}, previous;
	action.sa_handler = t_sleep_signal_handler;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGUSR1, &action, &previous) != 0) {
		close(s);
		t->result = -3;
		return;
	}
	g_sleep_signal_seen = 0;
	g_sleep_signal_target = pthread_self();
	g_sleep_signal_send_error = 0;
	pthread_t sender;
	if (pthread_create(&sender, NULL, t_sleep_signal_sender, NULL) != 0) {
		sigaction(SIGUSR1, &previous, NULL);
		close(s);
		t->result = -4;
		return;
	}
	char urgent = 0;
	double start = now_ms();
	ssize_t received;
	if (api == 1) {
		received = recvfrom(s, &urgent, 1, MSG_OOB, NULL, NULL);
	} else if (api == 2) {
		struct iovec iov = { .iov_base = &urgent, .iov_len = 1 };
		struct msghdr msg = {0};
		msg.msg_iov = &iov;
		msg.msg_iovlen = 1;
		received = recvmsg(s, &msg, MSG_OOB);
	} else {
		received = recv(s, &urgent, 1, MSG_OOB);
	}
	t->n = (int) (now_ms() - start);
	t->err = errno;
	pthread_join(sender, NULL);
	sigaction(SIGUSR1, &previous, NULL);
	t->result = received == -1 && t->err == EINTR && g_sleep_signal_seen == 1
		&& g_sleep_signal_send_error == 0 && t->n < 180 ? 1 : -5;
	snprintf(t->note, sizeof(t->note), "result=%zd errno=%d elapsed=%dms signals=%d",
		received, t->err, t->n, (int) g_sleep_signal_seen);
	close(s);
}

static void t_unix_recv_oob(task_t *t)
{
	const int api = t->n;
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	struct timeval timeout = { 0, 200000 };
	if (setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	char byte;
	struct iovec iov = { .iov_base = &byte, .iov_len = 1 };
	struct msghdr msg = {0};
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	errno = 0;
	double start = now_ms();
	ssize_t result = api == 0 ? recv(sv[0], &byte, 1, MSG_OOB)
		: api == 1 ? recvfrom(sv[0], &byte, 1, MSG_OOB, NULL, NULL)
		: recvmsg(sv[0], &msg, MSG_OOB);
	t->n = (int) (now_ms() - start);
	t->err = errno;
	t->result = result == -1 && t->err == EOPNOTSUPP && t->n < 100 ? 1 : -3;
	close(sv[0]);
	close(sv[1]);
}

static void t_priority_mixed_wait(task_t *t)
{
	const bool use_select = t->n != 0;
	int s = connect_srv();
	int pipefd[2];
	if (s < 0 || pipe(pipefd) != 0) {
		if (s >= 0) close(s);
		t->result = -1;
		return;
	}
	if (send(s, "OOB 20", 6, 0) != 6) {
		close(pipefd[0]);
		close(pipefd[1]);
		close(s);
		t->result = -2;
		return;
	}
	double start = now_ms();
	int result;
	int ready_priority;
	int ready_pipe;
	if (use_select) {
		fd_set read_set, except_set;
		FD_ZERO(&read_set);
		FD_ZERO(&except_set);
		FD_SET(pipefd[0], &read_set);
		FD_SET(s, &except_set);
		struct timeval timeout = { 0, 200000 };
		result = select((s > pipefd[0] ? s : pipefd[0]) + 1,
			&read_set, NULL, &except_set, &timeout);
		ready_priority = FD_ISSET(s, &except_set);
		ready_pipe = FD_ISSET(pipefd[0], &read_set);
	} else {
		struct pollfd fds[2] = { {s, POLLPRI, 0}, {pipefd[0], POLLIN, 0} };
		result = poll(fds, 2, 200);
		ready_priority = (fds[0].revents & POLLPRI) != 0;
		ready_pipe = (fds[1].revents & POLLIN) != 0;
	}
	t->n = (int) (now_ms() - start);
	t->result = result == 1 && ready_priority && !ready_pipe && t->n < 180 ? 1 : -3;
	snprintf(t->note, sizeof(t->note), "api=%s result=%d pri=%d pipe=%d elapsed=%dms",
		use_select ? "select" : "poll", result, ready_priority, ready_pipe, t->n);
	close(pipefd[0]);
	close(pipefd[1]);
	close(s);
}

static void t_poll_select_interrupted(task_t *t)
{
	const bool use_select = t->n != 0;
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	struct sigaction action = {0}, previous;
	action.sa_handler = t_sleep_signal_handler;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGUSR1, &action, &previous) != 0) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	g_sleep_signal_seen = 0;
	g_sleep_signal_target = pthread_self();
	g_sleep_signal_send_error = 0;
	pthread_t sender;
	if (pthread_create(&sender, NULL, t_sleep_signal_sender, NULL) != 0) {
		sigaction(SIGUSR1, &previous, NULL);
		close(sv[0]);
		close(sv[1]);
		t->result = -3;
		return;
	}
	double start = now_ms();
	int result;
	if (use_select) {
		fd_set read_set;
		FD_ZERO(&read_set);
		FD_SET(sv[0], &read_set);
		struct timeval timeout = { 0, 500000 };
		result = select(sv[0] + 1, &read_set, NULL, NULL, &timeout);
	} else {
		struct pollfd fd = { sv[0], POLLIN, 0 };
		result = poll(&fd, 1, 500);
	}
	t->n = (int) (now_ms() - start);
	t->err = errno;
	pthread_join(sender, NULL);
	sigaction(SIGUSR1, &previous, NULL);
	t->result = result == -1 && t->err == EINTR && g_sleep_signal_seen == 1
		&& g_sleep_signal_send_error == 0 && t->n < 180 ? 1 : -4;
	snprintf(t->note, sizeof(t->note), "api=%s result=%d errno=%d elapsed=%dms signals=%d",
		use_select ? "select" : "poll", result, t->err, t->n, (int) g_sleep_signal_seen);
	close(sv[0]);
	close(sv[1]);
}

static void t_read_interrupted(task_t *t)
{
	const bool use_recvfrom = t->n == 4;
	const bool use_recvmsg = t->n == 5;
	const bool use_peek_waitall = t->n == 1 || t->n == 2 || use_recvfrom || use_recvmsg;
	const bool partial_peek = t->n == 2;
	const bool use_usleep = t->n == 3;
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	if (partial_peek && write(sv[1], "a", 1) != 1) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	struct timeval timeout = { 0, 500000 };
	if (setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	struct sigaction action = {0}, previous;
	action.sa_handler = t_sleep_signal_handler;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGUSR1, &action, &previous) != 0) {
		close(sv[0]);
		close(sv[1]);
		t->result = -3;
		return;
	}
	g_sleep_signal_seen = 0;
	g_sleep_signal_target = pthread_self();
	g_sleep_signal_send_error = 0;
	pthread_t sender;
	if (pthread_create(&sender, NULL, t_sleep_signal_sender, NULL) != 0) {
		sigaction(SIGUSR1, &previous, NULL);
		close(sv[0]);
		close(sv[1]);
		t->result = -4;
		return;
	}
	char bytes[2] = {0};
	struct iovec iov = { .iov_base = bytes, .iov_len = 1 };
	struct msghdr msg = {0};
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	double start = now_ms();
	size_t request_size = partial_peek ? sizeof(bytes) : 1;
	ssize_t result = use_usleep ? usleep(500000) : use_recvfrom
		? recvfrom(sv[0], bytes, request_size, MSG_PEEK | MSG_WAITALL, NULL, NULL)
		: use_recvmsg ? recvmsg(sv[0], &msg, MSG_PEEK | MSG_WAITALL)
		: use_peek_waitall ? recv(sv[0], bytes, request_size, MSG_PEEK | MSG_WAITALL)
		: read(sv[0], bytes, request_size);
	t->n = (int) (now_ms() - start);
	t->err = errno;
	pthread_join(sender, NULL);
	sigaction(SIGUSR1, &previous, NULL);
	bool result_ok = partial_peek ? result == 1 && bytes[0] == 'a'
		: result == -1 && t->err == EINTR;
	t->result = result_ok && g_sleep_signal_seen == 1 && g_sleep_signal_send_error == 0
		&& t->n < 180 ? 1 : -5;
	snprintf(t->note, sizeof(t->note), "api=%s result=%zd errno=%d data=%c elapsed=%dms signals=%d",
		use_usleep ? "usleep" : use_recvfrom ? "recvfrom(MSG_PEEK|MSG_WAITALL)"
			: use_recvmsg ? "recvmsg(MSG_PEEK|MSG_WAITALL)"
			: use_peek_waitall ? "recv(MSG_PEEK|MSG_WAITALL)" : "read",
		result, t->err, bytes[0] ? bytes[0] : '-', t->n, (int) g_sleep_signal_seen);
	close(sv[0]);
	close(sv[1]);
}

static void t_tcp_read(task_t *t)
{
	int s = connect_srv();
	char buf[16] = {0};
	if (s < 0) { t->result = -1; return; }
	char req[32];
	snprintf(req, sizeof(req), "WAIT %d", t->n);
	if (write(s, req, strlen(req)) < 0) { t->result = -2; close(s); return; }
	ssize_t n = read(s, buf, sizeof(buf));
	t->result = (n == 4 && !memcmp(buf, "pong", 4)) ? 1 : -3;
	close(s);
}

static void t_tcp_poll(task_t *t)
{
	int s = connect_srv();
	if (s < 0) { t->result = -1; return; }
	char req[32];
	snprintf(req, sizeof(req), "WAIT %d", t->n);
	if (send(s, req, strlen(req), 0) < 0) { t->result = -2; close(s); return; }
	struct pollfd p = { s, POLLIN, 0 };
	int r = poll(&p, 1, 5000);
	char buf[16] = {0};
	ssize_t n = r == 1 ? recv(s, buf, sizeof(buf), 0) : -1;
	t->result = (r == 1 && n == 4) ? 1 : -3;
	close(s);
}

static void t_tcp_select(task_t *t)
{
	int s = connect_srv();
	if (s < 0) { t->result = -1; return; }
	char req[32];
	snprintf(req, sizeof(req), "WAIT %d", t->n);
	if (send(s, req, strlen(req), 0) < 0) { t->result = -2; close(s); return; }
	fd_set r; FD_ZERO(&r); FD_SET(s, &r);
	struct timeval tv = { 5, 0 };
	int k = select(s + 1, &r, NULL, NULL, &tv);
	char buf[16] = {0};
	ssize_t n = (k == 1 && FD_ISSET(s, &r)) ? recv(s, buf, sizeof(buf), 0) : -1;
	t->result = (k == 1 && n == 4) ? 1 : -3;
	close(s);
}

static void t_select_counts_ready_sets(task_t *t)
{
	const bool read_only = t->n != 0;
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	if (write(sv[1], "x", 1) != 1) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	fd_set rd, wr;
	FD_ZERO(&rd);
	FD_ZERO(&wr);
	FD_SET(sv[0], &rd);
	if (!read_only) {
		FD_SET(sv[0], &wr);
	}
	struct timeval tv = { 1, 0 };
	int result = select(sv[0] + 1, &rd, read_only ? NULL : &wr, NULL, &tv);
	t->result = result;
	t->n = (FD_ISSET(sv[0], &rd) ? 1 : 0) | (FD_ISSET(sv[0], &wr) ? 2 : 0);
	close(sv[0]);
	close(sv[1]);
}

static int g_dup_alias_write_fd = -1;
static int g_predup_original_fd = -1;
static int g_predup_alias_fd = -1;
static int g_predup_write_fd = -1;
static task_t g_dup_alias_writer_task;
static job_t g_dup_alias_writer_job;

static void t_dup_alias_delayed_writer(task_t *t)
{
	usleep(50000);
	t->result = write(g_dup_alias_write_fd, "b", 1) == 1 ? 1 : -1;
}

static int g_waitall_timeout_read_fd = -1;
static int g_waitall_timeout_write_fd = -1;
static task_t g_waitall_timeout_writer_task;
static job_t g_waitall_timeout_writer_job;

static void t_waitall_timeout_writer(task_t *t)
{
	for (int i = 0; i < 4; i++) {
		usleep(70000);
		char byte = (char) ('a' + i);
		if (write(g_waitall_timeout_write_fd, &byte, 1) != 1) {
			t->result = -1;
			return;
		}
	}
	t->result = 1;
}

static void t_recv_dgram_waitall_preserves_record(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_DGRAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	if (send(sv[1], "ab", 2, 0) != 2 || send(sv[1], "CD", 2, 0) != 2) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	char first[4] = {0}, second[4] = {0};
	ssize_t first_size = recv(sv[0], first, sizeof(first), MSG_WAITALL);
	ssize_t second_size = recv(sv[0], second, sizeof(second), 0);
	t->result = first_size == 2 && memcmp(first, "ab", 2) == 0
		&& second_size == 2 && memcmp(second, "CD", 2) == 0 ? 1 : -3;
	snprintf(t->note, sizeof(t->note), "first=%zd %.2s second=%zd %.2s",
		first_size, first, second_size, second);
	close(sv[0]);
	close(sv[1]);
}

static int g_recv_waitall_write_fd = -1;
static task_t g_recv_waitall_writer_task;
static job_t g_recv_waitall_writer_job;

static void t_recv_waitall_writer(task_t *t)
{
	usleep(50000);
	t->result = write(g_recv_waitall_write_fd, "CD", 2) == 2 ? 1 : -1;
}

static void t_recv_api_waitall(task_t *t)
{
	const int api = t->n;
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	struct timeval timeout = { 0, 500000 };
	if (setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0
		|| write(sv[1], "ab", 2) != 2) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	g_recv_waitall_write_fd = sv[1];
	memset(&g_recv_waitall_writer_task, 0, sizeof(g_recv_waitall_writer_task));
	g_recv_waitall_writer_job = (job_t) { t_recv_waitall_writer, &g_recv_waitall_writer_task };
	php_coro_spawn(job_main, &g_recv_waitall_writer_job);
	char bytes[5] = {0};	/* room for the terminator that "%.4s" makes strlen() look for */
	double start = now_ms();
	ssize_t received;
	if (api == 0) {
		received = recvfrom(sv[0], bytes, sizeof(bytes) - 1, MSG_WAITALL, NULL, NULL);
	} else {
		struct iovec iov = { .iov_base = bytes, .iov_len = sizeof(bytes) - 1 };
		struct msghdr msg = {0};
		msg.msg_iov = &iov;
		msg.msg_iovlen = 1;
		received = recvmsg(sv[0], &msg, MSG_WAITALL);
	}
	t->n = (int) (now_ms() - start);
	t->result = received == 4 && memcmp(bytes, "abCD", 4) == 0
		&& t->n >= 35 && g_recv_waitall_writer_task.result == 1 ? 1 : -3;
	snprintf(t->note, sizeof(t->note), "api=%s received=%zd data=%.4s elapsed=%dms",
		api == 0 ? "recvfrom" : "recvmsg", received, bytes, t->n);
	close(sv[0]);
	close(sv[1]);
	g_recv_waitall_write_fd = -1;
}

static void t_recv_api_peek_waitall(task_t *t)
{
	const int api = t->n;
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	struct timeval timeout = { 0, 500000 };
	if (setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0
		|| write(sv[1], "ab", 2) != 2) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	g_recv_waitall_write_fd = sv[1];
	memset(&g_recv_waitall_writer_task, 0, sizeof(g_recv_waitall_writer_task));
	g_recv_waitall_writer_job = (job_t) { t_recv_waitall_writer, &g_recv_waitall_writer_task };
	php_coro_spawn(job_main, &g_recv_waitall_writer_job);
	char peeked[5] = {0}, consumed[5] = {0};	/* one spare byte for the terminators "%.4s" looks for */
	double start = now_ms();
	ssize_t peek_count, consumed_count;
	if (api == 0) {
		peek_count = recvfrom(sv[0], peeked, sizeof(peeked) - 1, MSG_PEEK | MSG_WAITALL, NULL, NULL);
		consumed_count = recv(sv[0], consumed, sizeof(consumed) - 1, 0);
	} else {
		struct iovec peek_iov = { .iov_base = peeked, .iov_len = sizeof(peeked) - 1 };
		struct msghdr peek_msg = {0};
		peek_msg.msg_iov = &peek_iov;
		peek_msg.msg_iovlen = 1;
		peek_count = recvmsg(sv[0], &peek_msg, MSG_PEEK | MSG_WAITALL);
		struct iovec consume_iov = { .iov_base = consumed, .iov_len = sizeof(consumed) - 1 };
		struct msghdr consume_msg = {0};
		consume_msg.msg_iov = &consume_iov;
		consume_msg.msg_iovlen = 1;
		consumed_count = recvmsg(sv[0], &consume_msg, 0);
	}
	t->n = (int) (now_ms() - start);
	t->result = peek_count == 4 && memcmp(peeked, "abCD", 4) == 0
		&& consumed_count == 4 && memcmp(consumed, "abCD", 4) == 0
		&& t->n >= 35 && g_recv_waitall_writer_task.result == 1 ? 1 : -3;
	snprintf(t->note, sizeof(t->note), "api=%s peek=%zd %.4s consume=%zd %.4s elapsed=%dms",
		api == 0 ? "recvfrom" : "recvmsg", peek_count, peeked, consumed_count, consumed, t->n);
	close(sv[0]);
	close(sv[1]);
	g_recv_waitall_write_fd = -1;
}

static void t_recv_waitall_timeout(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	struct timeval timeout = { 0, 120000 };
	if (setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	g_waitall_timeout_read_fd = sv[0];
	g_waitall_timeout_write_fd = sv[1];
	memset(&g_waitall_timeout_writer_task, 0, sizeof(g_waitall_timeout_writer_task));
	g_waitall_timeout_writer_job = (job_t) { t_waitall_timeout_writer, &g_waitall_timeout_writer_task };
	php_coro_spawn(job_main, &g_waitall_timeout_writer_job);
	char bytes[4] = {0};
	ssize_t received = recv(sv[0], bytes, sizeof(bytes), MSG_WAITALL);
	t->n = (int) (now_ms() - t->t0);
	t->result = received > 0 && received < (ssize_t) sizeof(bytes)
		&& bytes[0] == 'a' && t->n >= 100 && t->n < 180 ? 1 : -3;
}

enum { STREAM_TIMEOUT_PAYLOAD_SIZE = 512 * 1024 };
static int g_stream_timeout_read_fd = -1;
static int g_stream_timeout_write_fd = -1;
static task_t g_stream_timeout_reader_task;
static job_t g_stream_timeout_reader_job;

static void t_stream_timeout_reader(task_t *t)
{
	char buffer[8192];
	ssize_t total = 0;
	for (int i = 0; i < 6; i++) {
		usleep(50000);
		ssize_t n;
		while ((n = recv(g_stream_timeout_read_fd, buffer, sizeof(buffer), MSG_DONTWAIT)) > 0) {
			total += n;
		}
	}
	t->result = total;
}

static void t_stream_timeout_write(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	int send_buffer = 4096;
	char preamble, *payload = malloc(STREAM_TIMEOUT_PAYLOAD_SIZE);
	if (!payload || setsockopt(sv[0], SOL_SOCKET, SO_SNDBUF, &send_buffer, sizeof(send_buffer)) != 0
		|| write(sv[0], "x", 1) != 1 || read(sv[1], &preamble, 1) != 1) {
		free(payload);
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	memset(payload, 'w', STREAM_TIMEOUT_PAYLOAD_SIZE);
	struct timeval timeout = { 0, 120000 };
	if (setsockopt(sv[0], SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) != 0) {
		free(payload);
		close(sv[0]);
		close(sv[1]);
		t->result = -3;
		return;
	}
	g_stream_timeout_read_fd = sv[1];
	g_stream_timeout_write_fd = sv[0];
	memset(&g_stream_timeout_reader_task, 0, sizeof(g_stream_timeout_reader_task));
	g_stream_timeout_reader_job = (job_t) { t_stream_timeout_reader, &g_stream_timeout_reader_task };
	php_coro_spawn(job_main, &g_stream_timeout_reader_job);
	bool use_send = t->n != 0;
	double start = now_ms();
	ssize_t written = use_send
		? send(sv[0], payload, STREAM_TIMEOUT_PAYLOAD_SIZE, 0)
		: write(sv[0], payload, STREAM_TIMEOUT_PAYLOAD_SIZE);
	t->n = (int) (now_ms() - start);
	t->result = written;
	free(payload);
}

enum { FULL_WRITE_PAYLOAD_SIZE = 32768, FULL_WRITE_API_COUNT = 4 };
static int g_full_write_read_fd[FULL_WRITE_API_COUNT];
static int g_full_write_write_fd[FULL_WRITE_API_COUNT];
static int g_full_write_done[FULL_WRITE_API_COUNT];
static int g_full_write_cmsg_count[FULL_WRITE_API_COUNT];
static task_t g_full_write_reader_task[FULL_WRITE_API_COUNT];
static job_t g_full_write_reader_job[FULL_WRITE_API_COUNT];

static void t_full_write_reader(task_t *t)
{
	const int fd = g_full_write_read_fd[t->n];
	const int api = t->n;
	char buffer[8192];
	ssize_t total = 0;
	for (int i = 0; i < 60 && !g_full_write_done[api]; i++) {
		usleep(20000);
		ssize_t n;
		if (api == 3) {
			union { char buf[CMSG_SPACE(sizeof(int))]; struct cmsghdr align; } control = {0};
			struct iovec riov = { buffer, sizeof(buffer) };
			struct msghdr incoming = {0};

			incoming.msg_iov = &riov;
			incoming.msg_iovlen = 1;
			incoming.msg_control = control.buf;
			incoming.msg_controllen = sizeof(control.buf);
			while ((n = recvmsg(fd, &incoming, MSG_DONTWAIT)) > 0) {
				struct cmsghdr *cmsg;

				total += n;
				for (cmsg = CMSG_FIRSTHDR(&incoming); cmsg; cmsg = CMSG_NXTHDR(&incoming, cmsg)) {
					int *passed;
					size_t count;

					if (cmsg->cmsg_level != SOL_SOCKET || cmsg->cmsg_type != SCM_RIGHTS) {
						continue;
					}
					g_full_write_cmsg_count[api]++;
					passed = (int *) CMSG_DATA(cmsg);
					count = (cmsg->cmsg_len - CMSG_LEN(0)) / sizeof(int);
					for (size_t j = 0; j < count; j++) {
						close(passed[j]);
					}
				}
				incoming.msg_controllen = sizeof(control.buf);
			}
		} else {
			while ((n = recv(fd, buffer, sizeof(buffer), MSG_DONTWAIT)) > 0) {
				total += n;
			}
		}
	}
	t->result = total;
}

static void t_full_write(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	int send_buffer = 4096;
	char preamble, *payload = malloc(FULL_WRITE_PAYLOAD_SIZE);
	if (!payload || setsockopt(sv[0], SOL_SOCKET, SO_SNDBUF, &send_buffer, sizeof(send_buffer)) != 0
		|| write(sv[0], "x", 1) != 1 || read(sv[1], &preamble, 1) != 1) {
		free(payload);
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	memset(payload, 'v', FULL_WRITE_PAYLOAD_SIZE);
	struct iovec iov[2] = {
		{ payload, FULL_WRITE_PAYLOAD_SIZE / 2 },
		{ payload + FULL_WRITE_PAYLOAD_SIZE / 2, FULL_WRITE_PAYLOAD_SIZE / 2 },
	};
	const int api = t->n;

	g_full_write_read_fd[api] = sv[1];
	g_full_write_write_fd[api] = sv[0];
	g_full_write_done[api] = 0;
	g_full_write_cmsg_count[api] = 0;
	memset(&g_full_write_reader_task[api], 0, sizeof(g_full_write_reader_task[api]));
	g_full_write_reader_task[api].n = api;
	g_full_write_reader_job[api] = (job_t) { t_full_write_reader, &g_full_write_reader_task[api] };
	php_coro_spawn(job_main, &g_full_write_reader_job[api]);
	if (api == 0) {
		t->result = writev(sv[0], iov, 2);
	} else if (api == 1) {
		t->result = sendto(sv[0], payload, FULL_WRITE_PAYLOAD_SIZE, 0, NULL, 0);
	} else {
		union { char buf[CMSG_SPACE(sizeof(int))]; struct cmsghdr align; } control = {0};
		struct msghdr msg = {0};
		int passed_fd = open("/dev/null", O_RDONLY);

		msg.msg_iov = iov;
		msg.msg_iovlen = 2;
		if (api == 3) {
			struct cmsghdr *cmsg;

			msg.msg_control = control.buf;
			msg.msg_controllen = sizeof(control.buf);
			cmsg = CMSG_FIRSTHDR(&msg);
			cmsg->cmsg_level = SOL_SOCKET;
			cmsg->cmsg_type = SCM_RIGHTS;
			cmsg->cmsg_len = CMSG_LEN(sizeof(int));
			memcpy(CMSG_DATA(cmsg), &passed_fd, sizeof(int));
		}
		t->result = sendmsg(sv[0], &msg, 0);
		if (passed_fd >= 0) {
			close(passed_fd);
		}
	}
	g_full_write_done[api] = 1;
	free(payload);
}

static void t_recv_peek_waitall(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	if (write(sv[1], "a", 1) != 1) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	g_dup_alias_write_fd = sv[1];
	memset(&g_dup_alias_writer_task, 0, sizeof(g_dup_alias_writer_task));
	g_dup_alias_writer_job = (job_t) { t_dup_alias_delayed_writer, &g_dup_alias_writer_task };
	php_coro_spawn(job_main, &g_dup_alias_writer_job);
	char peeked[2] = {0};
	ssize_t peek_count = recv(sv[0], peeked, sizeof(peeked), MSG_PEEK | MSG_WAITALL);
	t->n = (int) (now_ms() - t->t0);
	char consumed[2] = {0};
	ssize_t consumed_count = recv(sv[0], consumed, sizeof(consumed), MSG_WAITALL);
	t->result = peek_count == 2 && memcmp(peeked, "ab", 2) == 0 && t->n >= 40
		&& consumed_count == 2 && memcmp(consumed, "ab", 2) == 0
		&& g_dup_alias_writer_task.result == 1 ? 1 : -3;
	close(sv[0]);
	close(sv[1]);
	g_dup_alias_write_fd = -1;
}

static void t_dup_alias_blocking_read(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	int alias = dup(sv[0]);
	if (alias < 0 || write(sv[1], "a", 1) != 1) {
		if (alias >= 0) close(alias);
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	char byte = 0;
	ssize_t first = read(sv[0], &byte, 1);
	int first_ok = first == 1 && byte == 'a';
	g_dup_alias_write_fd = sv[1];
	memset(&g_dup_alias_writer_task, 0, sizeof(g_dup_alias_writer_task));
	g_dup_alias_writer_job = (job_t) { t_dup_alias_delayed_writer, &g_dup_alias_writer_task };
	php_coro_spawn(job_main, &g_dup_alias_writer_job);
	byte = 0;
	ssize_t second = read(alias, &byte, 1);
	int flags = fcntl(alias, F_GETFL);
	int set_nonblocking = flags >= 0 ? fcntl(alias, F_SETFL, flags | O_NONBLOCK) : -1;
	ssize_t empty_read = read(sv[0], &byte, 1);
	int read_errno = errno;
	int source_flags = fcntl(sv[0], F_GETFL);
	int reset_blocking = source_flags >= 0 ? fcntl(sv[0], F_SETFL, source_flags & ~O_NONBLOCK) : -1;
	int alias_flags = fcntl(alias, F_GETFL);
	t->result = first_ok && second == 1 && byte == 'b'
		&& g_dup_alias_writer_task.result == 1 && set_nonblocking == 0
		&& empty_read == -1 && read_errno == EAGAIN && (source_flags & O_NONBLOCK)
		&& reset_blocking == 0 && alias_flags >= 0 && !(alias_flags & O_NONBLOCK) ? 1 : -3;
	close(alias);
	close(sv[0]);
	close(sv[1]);
	g_dup_alias_write_fd = -1;
}

static void t_dup_alias_before_first_coroutine(task_t *t)
{
	char byte = 0;
	ssize_t first = read(g_predup_original_fd, &byte, 1);
	int first_ok = first == 1 && byte == 'a';
	int alias_flags = fcntl(g_predup_alias_fd, F_GETFL);
	g_dup_alias_write_fd = g_predup_write_fd;
	memset(&g_dup_alias_writer_task, 0, sizeof(g_dup_alias_writer_task));
	g_dup_alias_writer_job = (job_t) { t_dup_alias_delayed_writer, &g_dup_alias_writer_task };
	php_coro_spawn(job_main, &g_dup_alias_writer_job);
	byte = 0;
	double start = now_ms();
	ssize_t second = read(g_predup_alias_fd, &byte, 1);
	t->n = (int) (now_ms() - start);
	t->result = first_ok && alias_flags >= 0 && !(alias_flags & O_NONBLOCK)
		&& second == 1 && byte == 'b' && t->n >= 35
		&& g_dup_alias_writer_task.result == 1 ? 1 : -1;
}

static int g_stale_alias_fd = -1;
static int g_stale_reused_expect = -1;

/* FPM's listener is a dup() made before the scheduler starts, and the original fd is then closed without the
 * hook seeing it. A socket that later reuses that number must not inherit the alias: it used to share the
 * listener's "user non-blocking" state, F_GETFL hid the listener's O_NONBLOCK and FPM recycled the worker. */
static void t_stale_pending_alias_reused_number(task_t *t)
{
	int fd = socket(AF_UNIX, SOCK_STREAM, 0);
	int toggled = fd >= 0 && fcntl(fd, F_SETFL, O_NONBLOCK) == 0 && fcntl(fd, F_SETFL, 0) == 0;
	int alias_hooked = fcntl(g_stale_alias_fd, F_GETFL);
	int alias_raw = (int) syscall(SYS_fcntl, g_stale_alias_fd, F_GETFL);
	int fd_hooked = fd >= 0 ? fcntl(fd, F_GETFL) : -1;
	int fd_raw = fd >= 0 ? (int) syscall(SYS_fcntl, fd, F_GETFL) : -1;

	t->n = fd;
	snprintf(t->note, sizeof(t->note), "expect=%d toggled=%d alias=0x%x/0x%x new=0x%x/0x%x",
		g_stale_reused_expect, toggled, alias_hooked, alias_raw, fd_hooked, fd_raw);
	t->result = fd == g_stale_reused_expect && toggled && alias_hooked == alias_raw
		&& (alias_hooked & O_NONBLOCK) && fd_hooked == fd_raw && !(fd_hooked & O_NONBLOCK) ? 1 : -1;
	if (fd >= 0) {
		close(fd);
	}
}

static void t_dup2_invalid_source_preserves_target(task_t *t)
{
	const bool use_dup3 = t->n != 0;
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	char byte = 0;
	if (write(sv[1], "a", 1) != 1 || read(sv[0], &byte, 1) != 1
		|| !php_coro_hook_fd_registered(sv[0])) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	errno = 0;
	int duplicate = use_dup3 ? dup3(-1, sv[0], O_CLOEXEC) : dup2(-1, sv[0]);
	int duplicate_errno = errno;
	bool registered = php_coro_hook_fd_registered(sv[0]);
	int flags = fcntl(sv[0], F_GETFL);
	g_dup_alias_write_fd = sv[1];
	memset(&g_dup_alias_writer_task, 0, sizeof(g_dup_alias_writer_task));
	g_dup_alias_writer_job = (job_t) { t_dup_alias_delayed_writer, &g_dup_alias_writer_task };
	php_coro_spawn(job_main, &g_dup_alias_writer_job);
	byte = 0;
	ssize_t received = read(sv[0], &byte, 1);
	t->n = (int) (now_ms() - t->t0);
	t->result = duplicate == -1 && duplicate_errno == EBADF && registered
		&& flags >= 0 && !(flags & O_NONBLOCK) && received == 1 && byte == 'b'
		&& g_dup_alias_writer_task.result == 1 && t->n >= 35 ? 1 : -3;
	snprintf(t->note, sizeof(t->note), "api=%s dup=%d errno=%d registered=%d flags=%d read=%zd byte=%c elapsed=%dms",
		use_dup3 ? "dup3" : "dup2", duplicate, duplicate_errno, registered, flags, received, byte, t->n);
	close(sv[0]);
	close(sv[1]);
	g_dup_alias_write_fd = -1;
}

static void t_select_timeout_updates_timeval(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	fd_set rd;
	FD_ZERO(&rd);
	FD_SET(sv[0], &rd);
	struct timeval tv = { 0, 80000 };
	t->result = select(sv[0] + 1, &rd, NULL, NULL, &tv);
	t->n = (int) (tv.tv_sec * 1000000 + tv.tv_usec);
	close(sv[0]);
	close(sv[1]);
}

static void t_poll_huge_nfds(task_t *t)
{
	errno = 0;
	double start = now_ms();
	int result = poll(NULL, (nfds_t) 1 << 60, 10);
	t->result = result;
	t->err = errno;
	t->n = (int) (now_ms() - start);
	snprintf(t->note, sizeof(t->note), "result=%d errno=%d elapsed=%dms", result, t->err, t->n);
}

static void t_select_bad_fd_preserves_args(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	int bad = sv[0];
	close(bad);
	fd_set rd;
	FD_ZERO(&rd);
	FD_SET(bad, &rd);
	struct timeval tv = { 0, 80000 };
	errno = 0;
	int result = select(bad + 1, &rd, NULL, NULL, &tv);
	int call_errno = errno;
	bool still_set = FD_ISSET(bad, &rd);
	snprintf(t->note, sizeof(t->note), "result=%d errno=%d tv=%ld.%06ld isset=%d",
		result, call_errno, (long) tv.tv_sec, (long) tv.tv_usec, still_set);
	close(sv[1]);
	t->result = result == -1 && call_errno == EBADF && tv.tv_sec == 0
		&& tv.tv_usec >= 79000 && tv.tv_usec <= 80000 && still_set ? 1 : -2;
}

static void t_select_invalid_timeval(task_t *t)
{
	struct timeval tv = { 0, 1000000 };
	double start = now_ms();

	errno = 0;
	t->result = select(0, NULL, NULL, NULL, &tv);
	t->err = errno;
	t->n = (int) (now_ms() - start);
	snprintf(t->note, sizeof(t->note), "result=%ld errno=%d elapsed=%dms tv=%ld.%06ld",
		t->result, t->err, t->n, (long) tv.tv_sec, (long) tv.tv_usec);
}

static bool t_select_cancel_after_deadline(void *arg)
{
	return now_ms() >= *(double *) arg;
}

static void t_select_cooperative_cancel(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	fd_set rd;
	FD_ZERO(&rd);
	FD_SET(sv[0], &rd);
	double cancel_at = now_ms() + 30;
	struct timeval tv = { 0, 500000 };
	bool callback_set = php_coro_set_io_cancel_callback(t_select_cancel_after_deadline, &cancel_at);
	double start = now_ms();
	errno = 0;
	int result = select(sv[0] + 1, &rd, NULL, NULL, &tv);
	t->err = errno;
	t->n = (int) (now_ms() - start);
	(void) php_coro_set_io_cancel_callback(NULL, NULL);
	close(sv[0]);
	close(sv[1]);
	t->result = callback_set && result == -1 && t->err == ECANCELED && t->n < 180 ? 1 : -2;
	snprintf(t->note, sizeof(t->note), "result=%d errno=%d elapsed=%dms", result, t->err, t->n);
}

static void t_poll_timeout(task_t *t)
{
	int sv[2];
	socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
	struct pollfd p = { sv[0], POLLIN, 0 };
	t->result = poll(&p, 1, t->n);			/* 对端永不写：应在 n 毫秒后返回 0 */
	close(sv[0]); close(sv[1]);
}

static void t_poll_nothing(task_t *t)
{
	t->result = poll(NULL, 0, t->n);		/* poll 当 sleep 用 */
}

static void t_poll_negative_fds(task_t *t)
{
	struct pollfd fds[3] = {
		{ .fd = -1, .events = POLLIN, .revents = 0 },
		{ .fd = -2, .events = POLLOUT, .revents = 0 },
		{ .fd = -1, .events = POLLPRI, .revents = 0 },
	};
	php_coro_stats before, after;
	php_coro_get_stats(&before);
	t->result = poll(fds, 3, t->n);
	t->err = (int) (fds[0].revents | fds[1].revents | fds[2].revents);
	php_coro_get_stats(&after);
	t->id = (int) (after.timers_fired - before.timers_fired);
}

static void t_poll_output_only_events(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	struct pollfd p = {
		.fd = sv[0],
		.events = POLLIN | POLLERR | POLLHUP | POLLNVAL,
		.revents = 0,
	};
	php_coro_stats before, after;
	php_coro_get_stats(&before);
	double start = now_ms();
	t->result = poll(&p, 1, t->n);
	t->n = (int) (now_ms() - start);
	t->err = p.revents;
	php_coro_get_stats(&after);
	t->id = (int) (after.timers_fired - before.timers_fired);
	close(sv[0]);
	close(sv[1]);
}

static void t_poll_peer_marker(task_t *t)
{
	g_poll_unmapped_peer_time = now_ms();
	t->result = 1;
}

static void t_poll_unmapped_event_yields(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	memset(&g_poll_unmapped_peer_task, 0, sizeof(g_poll_unmapped_peer_task));
	g_poll_unmapped_peer_time = 0;
	g_poll_unmapped_peer_job = (job_t) { t_poll_peer_marker, &g_poll_unmapped_peer_task };
	struct pollfd priority = { sv[0], POLLPRI, 0 };
	php_coro_spawn(job_main, &g_poll_unmapped_peer_job);
	int poll_result = poll(&priority, 1, 200);
	t->n = (int) (now_ms() - t->t0);
	t->result = poll_result == 0 && t->n >= 170 ? 1 : -2;
	close(sv[0]);
	close(sv[1]);
}

static void t_connect_refused(task_t *t)
{
	int s = socket(AF_INET, SOCK_STREAM, 0);
	struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(1), .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
	int r = connect(s, (struct sockaddr *) &a, sizeof(a));
	t->result = (r == -1 && errno == ECONNREFUSED) ? 1 : -1;
	t->err = errno;
	close(s);
}

enum { UNIX_CONNECT_FILL_MAX = 16 };
static int g_unix_connect_listener = -1;
static int g_unix_connect_fillers[UNIX_CONNECT_FILL_MAX];
static int g_unix_connect_filler_count;
static char g_unix_connect_path[sizeof(((struct sockaddr_un *) 0)->sun_path)];
static task_t g_unix_connect_accept_task;
static job_t g_unix_connect_accept_job;

static void t_unix_connect_drain(task_t *t)
{
	usleep(40000);
	int accepted = 0;
	for (int i = 0; i < UNIX_CONNECT_FILL_MAX + 1; i++) {
		int fd = accept(g_unix_connect_listener, NULL, NULL);
		if (fd >= 0) {
			accepted++;
			close(fd);
			continue;
		}
		if (errno == EAGAIN || errno == EWOULDBLOCK) {
			break;
		}
		t->result = -1;
		return;
	}
	t->n = accepted;
	t->result = 1;
}

static void t_connect_unix_backlog_full(task_t *t)
{
	struct sockaddr_un address = { .sun_family = AF_UNIX };
	int listener = socket(AF_UNIX, SOCK_STREAM, 0);
	if (listener < 0) { t->result = -1; return; }
	snprintf(g_unix_connect_path, sizeof(g_unix_connect_path), "/tmp/phpco_connect_%ld.sock", (long) getpid());
	unlink(g_unix_connect_path);
	strncpy(address.sun_path, g_unix_connect_path, sizeof(address.sun_path) - 1);
	if (bind(listener, (struct sockaddr *) &address, sizeof(address)) != 0 || listen(listener, 1) != 0) {
		close(listener);
		unlink(g_unix_connect_path);
		t->result = -2;
		return;
	}
	int listener_flags = fcntl(listener, F_GETFL);
	if (listener_flags < 0 || fcntl(listener, F_SETFL, listener_flags | O_NONBLOCK) != 0) {
		close(listener);
		unlink(g_unix_connect_path);
		t->result = -3;
		return;
	}
	g_unix_connect_listener = listener;
	g_unix_connect_filler_count = 0;
	int saw_full = 0;
	for (int i = 0; i < UNIX_CONNECT_FILL_MAX; i++) {
		int client = socket(AF_UNIX, SOCK_STREAM, 0);
		if (client < 0) { t->result = -4; goto cleanup; }
		int flags = fcntl(client, F_GETFL);
		if (flags < 0 || fcntl(client, F_SETFL, flags | O_NONBLOCK) != 0) {
			close(client);
			t->result = -5;
			goto cleanup;
		}
		if (connect(client, (struct sockaddr *) &address, sizeof(address)) == 0) {
			g_unix_connect_fillers[g_unix_connect_filler_count++] = client;
			continue;
		}
		int err = errno;
		close(client);
		if (err == EAGAIN || err == EWOULDBLOCK) {
			saw_full = 1;
			break;
		}
		t->result = -6;
		t->err = err;
		goto cleanup;
	}
	if (!saw_full || g_unix_connect_filler_count == 0) {
		t->result = -7;
		goto cleanup;
	}

	int client = socket(AF_UNIX, SOCK_STREAM, 0);
	if (client < 0) { t->result = -8; goto cleanup; }
	struct timeval timeout = { 0, 500000 };
	if (setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) != 0) {
		close(client);
		t->result = -9;
		goto cleanup;
	}
	memset(&g_unix_connect_accept_task, 0, sizeof(g_unix_connect_accept_task));
	g_unix_connect_accept_job = (job_t) { t_unix_connect_drain, &g_unix_connect_accept_task };
	php_coro_spawn(job_main, &g_unix_connect_accept_job);
	double start = now_ms();
	int connected = connect(client, (struct sockaddr *) &address, sizeof(address));
	t->n = (int) (now_ms() - start);
	t->err = errno;
	t->result = connected == 0 && t->n >= 25 && t->n < 350
		&& g_unix_connect_accept_task.result == 1
		&& php_coro_hook_fd_registered(client) ? 1 : -10;
	close(client);

cleanup:
	for (int i = 0; i < g_unix_connect_filler_count; i++) {
		close(g_unix_connect_fillers[i]);
	}
	g_unix_connect_filler_count = 0;
	g_unix_connect_listener = -1;
	close(listener);
	unlink(g_unix_connect_path);
}

static void *t_tcp_connect_accept_after_delay(void *arg)
{
	int listener = *(int *) arg;
	struct timespec delay = { .tv_sec = 0, .tv_nsec = 300000000L };
	nanosleep(&delay, NULL);
	int accepted = accept(listener, NULL, NULL);
	if (accepted >= 0) {
		close(accepted);
	}
	return (void *) (intptr_t) accepted;
}

static void t_tcp_connect_cooperative_cancel(task_t *t)
{
	int listener = socket(AF_INET, SOCK_STREAM, 0);
	int filler = -1, client = -1;
	pthread_t acceptor;
	bool acceptor_started = false;
	if (listener < 0) { t->result = -1; return; }
	struct sockaddr_in address = {
		.sin_family = AF_INET,
		.sin_addr.s_addr = htonl(INADDR_LOOPBACK),
	};
	if (bind(listener, (struct sockaddr *) &address, sizeof(address)) != 0
		|| listen(listener, 0) != 0) {
		t->result = -2;
		goto cleanup;
	}
	socklen_t address_length = sizeof(address);
	if (getsockname(listener, (struct sockaddr *) &address, &address_length) != 0) {
		t->result = -3;
		goto cleanup;
	}
	filler = socket(AF_INET, SOCK_STREAM, 0);
	if (filler < 0 || connect(filler, (struct sockaddr *) &address, sizeof(address)) != 0) {
		t->result = -4;
		goto cleanup;
	}
	client = socket(AF_INET, SOCK_STREAM, 0);
	if (client < 0) { t->result = -5; goto cleanup; }
	struct timeval timeout = { .tv_sec = 0, .tv_usec = 600000 };
	if (setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) != 0) {
		t->result = -6;
		goto cleanup;
	}
	if (pthread_create(&acceptor, NULL, t_tcp_connect_accept_after_delay, &listener) != 0) {
		t->result = -7;
		goto cleanup;
	}
	acceptor_started = true;
	double cancel_at = now_ms() + 30;
	bool callback_set = php_coro_set_io_cancel_callback(t_cancel_at_deadline, &cancel_at);
	errno = 0;
	double start = now_ms();
	int result = connect(client, (struct sockaddr *) &address, sizeof(address));
	t->n = (int) (now_ms() - start);
	t->err = errno;
	(void) php_coro_set_io_cancel_callback(NULL, NULL);
	void *accept_result = NULL;
	pthread_join(acceptor, &accept_result);
	acceptor_started = false;
	t->result = callback_set && result == -1 && t->err == ECANCELED
		&& t->n >= 20 && t->n < 180 && (intptr_t) accept_result >= 0 ? 1 : -8;
	snprintf(t->note, sizeof(t->note), "result=%d errno=%d elapsed=%dms accepted=%ld",
		result, t->err, t->n, (long) (intptr_t) accept_result);

cleanup:
	if (acceptor_started) {
		void *accept_result = NULL;
		pthread_join(acceptor, &accept_result);
	}
	if (client >= 0) close(client);
	if (filler >= 0) close(filler);
	close(listener);
}

static void t_rcvtimeo(task_t *t)
{
	int sv[2];
	socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
	struct timeval tv = { 0, t->n * 1000 };
	setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	char b[4];
	ssize_t n = recv(sv[0], b, sizeof(b), 0);	/* 对端不写：应在 SO_RCVTIMEO 后返回 EAGAIN */
	t->result = (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) ? 1 : -1;
	close(sv[0]); close(sv[1]);
}

/* fd 已被钩子登记之后再改 SO_RCVTIMEO：钩子只能靠 setsockopt 钩子得知新值，登记时读到的内核值已经过期 */
static int g_pending_timeout_orig_fd = -1;
static int g_pending_timeout_alias_fd = -1;
static int g_pending_timeout_peer_fd = -1;

static void t_pending_timeout_writer(task_t *t)
{
	usleep(150000);
	t->result = write(g_pending_timeout_peer_fd, "y", 1) == 1 ? 1 : -1;
}

static void t_pending_alias_timeout_update(task_t *t)
{
	char byte;
	if (read(g_pending_timeout_orig_fd, &byte, 1) != 1 || byte != 'w') {
		t->result = -1;
		return;
	}
	struct timeval timeout = { .tv_sec = 0, .tv_usec = 300000 };
	if (setsockopt(g_pending_timeout_alias_fd, SOL_SOCKET, SO_RCVTIMEO,
		&timeout, sizeof(timeout)) != 0) {
		t->result = -2;
		return;
	}
	static task_t writer_task;
	static job_t writer_job;
	memset(&writer_task, 0, sizeof(writer_task));
	writer_job = (job_t) { t_pending_timeout_writer, &writer_task };
	if (!php_coro_spawn(job_main, &writer_job)) {
		t->result = -3;
		return;
	}
	double start = now_ms();
	ssize_t received = recv(g_pending_timeout_orig_fd, &byte, 1, 0);
	t->n = (int) (now_ms() - start);
	t->result = received == 1 && byte == 'y' && t->n >= 120 && t->n < 450
		&& writer_task.result == 1 ? 1 : -4;
	snprintf(t->note, sizeof(t->note), "recv=%zd byte=%c elapsed=%dms writer=%ld",
		received, byte, t->n, writer_task.result);
}

static void t_rcvtimeo_after(task_t *t)
{
	int sv[2];
	socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
	char b[4];
	if (write(sv[1], "x", 1) != 1 || read(sv[0], b, 1) != 1) { t->result = -9; return; }	/* 触发登记（此时无超时） */
	struct timeval tv = { 0, t->n * 1000 };
	setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	double t0 = now_ms();
	ssize_t n = recv(sv[0], b, sizeof(b), 0);			/* 对端不写：应在设置的超时后 EAGAIN */
	double dt = now_ms() - t0;
	t->result = (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK) && dt >= t->n - 3 && dt < t->n + 300) ? 1 : -1;
	snprintf(t->note, sizeof(t->note), "n=%zd errno=%d dt=%.0fms", n, errno, dt);
	close(sv[0]); close(sv[1]);
}

/* 超时之后再清掉（tv=0 表示无超时）：另一个协程 120ms 后才写，读者必须等到数据，而不是 30ms 就 EAGAIN */
static int g_clr_fd;

static void t_rcvtimeo_clear(task_t *t)
{
	int sv[2];
	struct timeval tv = { 0, 30000 };
	char b[4];
	socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
	if (write(sv[1], "x", 1) != 1 || read(sv[0], b, 1) != 1) { t->result = -9; return; }	/* 登记（此时无超时） */
	setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	tv.tv_usec = 0;
	setsockopt(sv[0], SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));	/* 清除 */
	g_clr_fd = sv[1];
	errno = 0;
	double t0 = now_ms();
	ssize_t n = recv(sv[0], b, 1, 0);
	double dt = now_ms() - t0;
	g_clr_fd = -1;
	t->result = (n == 1 && dt >= 110) ? 1 : -1;
	snprintf(t->note, sizeof(t->note), "n=%zd errno=%d dt=%.0fms", n, errno, dt);
	close(sv[0]); close(sv[1]);
}

static void t_rcvtimeo_clear_writer(task_t *t)
{
	usleep(120000);
	if (g_clr_fd < 0 || write(g_clr_fd, "y", 1) != 1) { t->result = -1; return; }
	t->result = 1;
}

/* 写侧超时：SO_SNDTIMEO 记录在 fd 上，write 写不完时应在截止时间后 EAGAIN，而不是永远等下去。
 * 必须让 write 真的写不完：用 AF_UNIX 数据报套接字（SOCK_DGRAM），对端不读时队列很快满且之后每次都 EAGAIN。
 * （流套接字不行：SO_SNDBUF 会被内核抬到 208KB，而且单次写超过缓冲返回的是 EMSGSIZE 而不是 EAGAIN。） */
enum { SND_CHUNK = 1024, SND_TOTAL = 1024 * 1024 };
static volatile int g_fill_fd = -1;			/* 读者把对端 fd 放在这里，让别的协程知道去读哪一端 */
static volatile int g_fill_go;				/* 写者进入 write 循环前才置位，读者据此错开 */
static void t_sndtimeo_reader(task_t *t)
{
	char b[2];

	while (g_fill_fd < 0) usleep(1000);		/* 等写者公布对端 fd（协程里 usleep 只是让出） */
	usleep(50000);					/* 等写者走到 write 循环：之后才读，数据报才会真的堵在队列里 */
	if (read(g_fill_fd, b, 1) != 1) { t->result = -1; return; }	/* 只读这一个字节，之后不再读 */
	t->result = 1;
}

static void t_sndtimeo(task_t *t)
{
	int sv[2];
	char *buf = malloc(SND_CHUNK);
	if (!buf) { t->result = -9; return; }
	memset(buf, 's', SND_CHUNK);
	socketpair(AF_UNIX, SOCK_DGRAM, 0, sv);
	t->err = 0;
	g_fill_fd = sv[1];
	struct timeval tv = { 0, 200000 };
	setsockopt(sv[0], SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));	/* 200ms 写不完 */
	double t0 = now_ms();
	g_fill_go = 1;
	ssize_t n = -1;
	for (long sent = 0; sent < SND_TOTAL; sent += SND_CHUNK) {
		n = write(sv[0], buf, SND_CHUNK);
		if (n != SND_CHUNK) break;
	}
	double dt = now_ms() - t0;
	t->err = errno;
	t->result = (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK) && dt >= 190 && dt < 1100) ? 1 : -1;
	snprintf(t->note, sizeof(t->note), "n=%zd errno=%d dt=%.0fms table=%zu", n, errno, dt, php_coro_hook_fd_table_len());
	free(buf);
	close(sv[0]); close(sv[1]);
	g_fill_fd = -1;
}

/* 悬空 h 的稳定触发（三步）：
 *   1. 先把 fd 表涨到 4096 格（此时写者协程还没启动）；
 *   2. 主线程随后启动写者/读者，写者登记自己的 fd 时拿到指向"4096 格的表"的 h；
 *   3. 再登记一批 fd，把表推到 8192 格：128KB 的旧表必然走 mmap，glibc 的 realloc 会把它 munmap，
 *      于是"每轮重新解引用 h"的写者在下一次重试时读的就是已释放的内存，而不是靠运气读到脏数据。 */
enum { GROW_PREFIX = 2048 };
static int g_grow_sv[GROW_PREFIX][2];
static int g_grow_made;

/* 悬空 h 的稳定触发：
 *   1. 表先被缩回初始的 64 格（php_coro_hook_fd_table_shrink），并由写者自己登记 fd —— 它拿到的 h 指向这张 64 格的小表；
 *   2. 读者先读掉一个报文，写者在 write 循环里真正堵住、进入 CO_RETRY 的重试；
 *   3. 另一个协程这时连着登记几千个 fd，表一路 128→256→…→8192，每一次 realloc 都会把旧表搬走（大块直接 munmap）。
 * 一个"每轮重新解引用 h"的写者必然在某个重试里读到已释放的内存；65 项检查里写者只看得见一次 200ms 的 EAGAIN，
 * 这比"碰巧"可靠得多。 */
static void t_grow_prefix(task_t *t)
{
	int made = 0;

	for (int i = 0; i < GROW_PREFIX; i++) {
		if (socketpair(AF_UNIX, SOCK_STREAM, 0, g_grow_sv[i]) != 0) break;
		made++;
		if (i % 8 == 7) {
			usleep(1);		/* 偶尔让出，免得一口气占住调度器 */
		}
	}
	g_grow_made = made;
	t->result = (made == GROW_PREFIX) ? 1 : -1;
	t->n = (int) php_coro_hook_fd_table_shrink();
}

/* 写者已经握住"64 格的表"：这里登记 fd 让表反复 realloc。
 * 表按"最大 fd"翻倍，所以一批一批往外推：每批把块大小翻倍（4、8、16……），直到表涨过 4096 格。 */
static void t_grow_table(task_t *t)
{
	int batch = 4, reg = 0, from = 0;
	size_t cap = 0;

	(void) t;
	t->result = -1;
	while (!g_fill_go) usleep(100);			/* 等写者进入 write 循环（此时它已经握住 h） */
	while (from < g_grow_made) {
		int to = from + batch;
		char b[2];

		if (to > g_grow_made) {
			to = g_grow_made;
		}
		for (int i = from; i < to; i++) {
			if (write(g_grow_sv[i][1], "x", 1) == 1 && read(g_grow_sv[i][0], b, 1) == 1
					&& php_coro_hook_fd_registered(g_grow_sv[i][0])) {
				reg++;
			}
		}
		usleep(1);				/* 让写者在每次扩容之后重试一次 */
		cap = php_coro_hook_fd_table_len();
		if (cap > 4096) {
			break;
		}
		from = to;
		batch *= 2;
	}
	usleep(300000);					/* 保持扩后的表，等写者用完它的超时 */
	t->result = (cap > 4096 && reg > 0) ? 1 : -1;
	t->n = (int) cap;
	for (int i = 0; i < g_grow_made; i++) { close(g_grow_sv[i][0]); close(g_grow_sv[i][1]); }
}

static void t_fcntl_virtual(task_t *t)
{
	int sv[2];
	socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
	char b[2];
	/* 先触发一次登记：对端马上写入，read 立刻返回 */
	if (write(sv[1], "x", 1) != 1) { t->result = -9; return; }
	ssize_t n = read(sv[0], b, 1);
	int fl = fcntl(sv[0], F_GETFL);
	int fd_flags = fcntl(sv[0], F_GETFD);
	int hidden = !(fl & O_NONBLOCK);		/* 程序视角：仍是阻塞 */
	/* 程序自己改成非阻塞，应当真的生效（EAGAIN 而不是等待） */
	fcntl(sv[0], F_SETFL, fl | O_NONBLOCK);
	int fl2 = fcntl(sv[0], F_GETFL);
	ssize_t m = read(sv[0], b, 1);
	int again = (m == -1 && errno == EAGAIN);
	/* 还原后又是阻塞语义：这里不再读，只检查标志 */
	fcntl(sv[0], F_SETFL, fl2 & ~O_NONBLOCK);
	int fl3 = fcntl(sv[0], F_GETFL);
	t->result = (n == 1 && fd_flags >= 0 && !(fd_flags & FD_CLOEXEC) && hidden
		&& (fl2 & O_NONBLOCK) && again && !(fl3 & O_NONBLOCK)) ? 1 : -1;
	snprintf(t->note, sizeof(t->note), "n=%zd fd_flags=%d hidden=%d fl2nb=%d again=%d fl3nb=%d",
		n, fd_flags, hidden, !!(fl2 & O_NONBLOCK), again, !!(fl3 & O_NONBLOCK));
	close(sv[0]); close(sv[1]);
}

static void t_ioctl_fionbio(task_t *t)
{
	int sv[2];
	socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
	char b[2];
	if (write(sv[1], "x", 1) != 1) { t->result = -9; return; }
	read(sv[0], b, 1);
	int on = 1;
	ioctl(sv[0], FIONBIO, &on);
	ssize_t m = read(sv[0], b, 1);
	int again = (m == -1 && errno == EAGAIN);
	on = 0;
	ioctl(sv[0], FIONBIO, &on);
	int fl = fcntl(sv[0], F_GETFL);
	t->result = (again && !(fl & O_NONBLOCK)) ? 1 : -1;
	close(sv[0]); close(sv[1]);
}

static void t_ioctl_fionbio_bad_pointer(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	char byte;
	if (write(sv[1], "x", 1) != 1 || read(sv[0], &byte, 1) != 1) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	long page_size = sysconf(_SC_PAGESIZE);
	void *bad = page_size > 0
		? mmap(NULL, (size_t) page_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0)
		: MAP_FAILED;
	if (bad == MAP_FAILED) {
		close(sv[0]);
		close(sv[1]);
		t->result = -3;
		return;
	}
	pid_t child = fork();
	if (child == 0) {
		errno = 0;
		int result = ioctl(sv[0], FIONBIO, bad);
		_exit(result == -1 && errno == EFAULT ? 0 : 10);
	}
	int status = 0;
	pid_t waited = child > 0 ? waitpid(child, &status, 0) : -1;
	t->result = waited == child && WIFEXITED(status) && WEXITSTATUS(status) == 0 ? 1 : -4;
	snprintf(t->note, sizeof(t->note), "child=%d wait=%d status=%d", (int) child, (int) waited, status);
	munmap(bad, (size_t) page_size);
	close(sv[0]);
	close(sv[1]);
}

static int g_zero_read_query_fd = -1;
static int g_zero_read_query_flags = -1;

static void *t_zero_read_query_flags(void *arg)
{
	(void) arg;
	g_zero_read_query_flags = fcntl(g_zero_read_query_fd, F_GETFL);
	return NULL;
}

static void t_zero_dgram_marker(task_t *t)
{
	t->result = 1;
}

static void *t_zero_dgram_drain(void *arg)
{
	int fd = *(int *) arg;
	struct timespec delay = { .tv_sec = 0, .tv_nsec = 200000000L };
	nanosleep(&delay, NULL);
	char byte;
	while (recv(fd, &byte, sizeof(byte), MSG_DONTWAIT) >= 0) {
	}
	return NULL;
}

static void t_zero_dgram_blocking_write(task_t *t)
{
	const int api = t->n;
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_DGRAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	int sndbuf = 4096;
	if (setsockopt(sv[0], SOL_SOCKET, SO_SNDBUF, &sndbuf, sizeof(sndbuf)) != 0) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	int queued = 0;
	for (; queued < 100000; queued++) {
		if (send(sv[0], "", 0, MSG_DONTWAIT) < 0) {
			break;
		}
	}
	if (queued == 0 || queued == 100000 || (errno != EAGAIN && errno != EWOULDBLOCK)) {
		close(sv[0]);
		close(sv[1]);
		t->result = -3;
		return;
	}

	task_t marker = {0};
	job_t marker_job = { t_zero_dgram_marker, &marker };
	if (!php_coro_spawn(job_main, &marker_job)) {
		close(sv[0]);
		close(sv[1]);
		t->result = -4;
		return;
	}
	pthread_t drainer;
	if (pthread_create(&drainer, NULL, t_zero_dgram_drain, &sv[1]) != 0) {
		close(sv[0]);
		close(sv[1]);
		t->result = -5;
		return;
	}
	double start = now_ms();
	ssize_t written = api == 0 ? send(sv[0], "", 0, 0) : write(sv[0], "", 0);
	t->n = (int) (now_ms() - start);
	pthread_join(drainer, NULL);
	t->result = written == 0 && marker.result == 1 && marker.t0 - t->t0 < 120
		&& t->n >= 150 && t->n < 1000 ? 1 : -6;
	snprintf(t->note, sizeof(t->note), "api=%s queued=%d written=%zd marker=%.0fms elapsed=%dms",
		api == 0 ? "send" : "write", queued, written, marker.t0 - t->t0, t->n);
	close(sv[0]);
	close(sv[1]);
}

static void t_zero_read_no_register(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	char byte;
	ssize_t result;
	const char *api;
	const bool zero_count = t->n < 3;
	errno = 0;
	if (t->n == 0) {
		api = "read";
		result = read(sv[0], &byte, 0);
	} else if (t->n == 1) {
		api = "readv";
		result = readv(sv[0], NULL, 0);
	} else if (t->n == 2) {
		api = "writev";
		result = writev(sv[0], NULL, 0);
	} else if (t->n == 3) {
		api = "readv(-1)";
		result = readv(sv[0], NULL, -1);
	} else if (t->n == 4) {
		api = "writev(-1)";
		result = writev(sv[0], NULL, -1);
	} else {
		api = "writev(NULL,1)";
		result = writev(sv[0], NULL, 1);
	}
	int call_errno = errno;
	bool result_ok = zero_count ? result == 0
		: result == -1 && call_errno == (t->n == 5 ? EFAULT : EINVAL);
	bool registered = php_coro_hook_fd_registered(sv[0]);
	g_zero_read_query_fd = sv[0];
	g_zero_read_query_flags = -1;
	pthread_t thread;
	int thread_result = pthread_create(&thread, NULL, t_zero_read_query_flags, NULL);
	if (thread_result == 0) {
		pthread_join(thread, NULL);
	}
	t->result = result_ok && !registered && thread_result == 0
		&& g_zero_read_query_flags >= 0 && !(g_zero_read_query_flags & O_NONBLOCK) ? 1 : -2;
	snprintf(t->note, sizeof(t->note), "api=%s return=%zd errno=%d registered=%d kernel_flags=%d thread=%d",
		api, result, call_errno, registered, g_zero_read_query_flags, thread_result);
	close(sv[0]);
	close(sv[1]);
	g_zero_read_query_fd = -1;
}

static void t_dup_hooks_off(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	php_coro_hook_set_enabled(false);
	int alias = dup(sv[0]);
	bool registered = alias >= 0 && php_coro_hook_fd_registered(alias);

	g_zero_read_query_fd = sv[0];
	g_zero_read_query_flags = -1;
	pthread_t thread;
	int thread_result = pthread_create(&thread, NULL, t_zero_read_query_flags, NULL);
	if (thread_result == 0) {
		pthread_join(thread, NULL);
	}
	write(sv[1], "x", 1);
	char byte = 0;
	ssize_t received = read(sv[0], &byte, 1);
	php_coro_hook_set_enabled(true);
	snprintf(t->note, sizeof(t->note), "alias=%d registered=%d flags=%d read=%zd byte=%c thread=%d",
		alias, registered, g_zero_read_query_flags, received, byte, thread_result);
	if (alias >= 0) {
		close(alias);
	}
	close(sv[0]);
	close(sv[1]);
	g_zero_read_query_fd = -1;
	t->result = alias >= 0 && !registered && thread_result == 0
		&& g_zero_read_query_flags >= 0 && !(g_zero_read_query_flags & O_NONBLOCK)
		&& received == 1 && byte == 'x' ? 1 : -2;
}

static void t_dup_hooks_off_registered(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	char byte;
	write(sv[0], "x", 1);
	read(sv[1], &byte, 1);
	bool source_registered = php_coro_hook_fd_registered(sv[0]);
	php_coro_hook_set_enabled(false);
	int alias = dup(sv[0]);
	bool alias_registered = alias >= 0 && php_coro_hook_fd_registered(alias);
	if (alias >= 0) {
		close(alias);
	}
	php_coro_hook_set_enabled(true);
	snprintf(t->note, sizeof(t->note), "source=%d alias=%d alias_registered=%d",
		source_registered, alias, alias_registered);
	close(sv[0]);
	close(sv[1]);
	t->result = source_registered && alias >= 0 && !alias_registered ? 1 : -2;
}

static void t_close_hooks_off_registered(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	char byte;
	write(sv[0], "x", 1);
	read(sv[1], &byte, 1);
	int registered_fd = sv[0];
	bool source_registered = php_coro_hook_fd_registered(registered_fd);
	php_coro_hook_set_enabled(false);
	int closed = close(registered_fd);
	bool stale = php_coro_hook_fd_registered(registered_fd);
	php_coro_hook_set_enabled(true);
	int fresh[2];
	int fresh_error = socketpair(AF_UNIX, SOCK_STREAM, 0, fresh);
	bool reused = fresh_error == 0 && fresh[0] == registered_fd;
	if (fresh_error == 0) {
		write(fresh[1], "y", 1);
		read(fresh[0], &byte, 1);
	}
	bool fresh_registered = fresh_error == 0 && php_coro_hook_fd_registered(fresh[0]);
	snprintf(t->note, sizeof(t->note), "source=%d closed=%d stale=%d reused=%d fresh_registered=%d byte=%c",
		source_registered, closed, stale, reused, fresh_registered, byte);
	if (fresh_error == 0) {
		close(fresh[0]);
		close(fresh[1]);
	}
	close(sv[1]);
	t->result = source_registered && closed == 0 && !stale && fresh_registered && byte == 'y' ? 1 : -2;
}

static void t_dup2_hooks_off_registered(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	char byte;
	write(sv[0], "x", 1);
	read(sv[1], &byte, 1);
	bool registered = php_coro_hook_fd_registered(sv[0]);
	int peer[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, peer) != 0) {
		close(sv[0]);
		close(sv[1]);
		t->result = -1;
		return;
	}
	php_coro_hook_set_enabled(false);
	int result = t->n == 0 ? dup2(peer[0], sv[0]) : dup3(peer[0], sv[0], 0);
	bool stale = php_coro_hook_fd_registered(sv[0]);
	php_coro_hook_set_enabled(true);
	write(peer[1], "y", 1);
	read(sv[0], &byte, 1);
	bool fresh_registered = php_coro_hook_fd_registered(sv[0]);
	snprintf(t->note, sizeof(t->note), "api=%d registered=%d result=%d stale=%d fresh=%d byte=%c",
		t->n, registered, result, stale, fresh_registered, byte);
	close(sv[0]);
	close(sv[1]);
	close(peer[0]);
	close(peer[1]);
	t->result = registered && result == sv[0] && !stale && fresh_registered && byte == 'y' ? 1 : -2;
}

static void t_dup3_hooks_off_invalid_flags(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	char byte;
	write(sv[0], "x", 1);
	read(sv[1], &byte, 1);
	bool registered = php_coro_hook_fd_registered(sv[0]);
	php_coro_hook_set_enabled(false);
	errno = 0;
	int result = dup3(sv[1], sv[0], 1);
	int call_errno = errno;
	bool still_registered = php_coro_hook_fd_registered(sv[0]);
	php_coro_hook_set_enabled(true);
	snprintf(t->note, sizeof(t->note), "registered=%d result=%d errno=%d still=%d",
		registered, result, call_errno, still_registered);
	close(sv[0]);
	close(sv[1]);
	t->result = registered && result == -1 && call_errno == EINVAL && still_registered ? 1 : -2;
}

static void t_sendmsg_null_iov(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	struct msghdr msg = {0};
	msg.msg_iovlen = 1;
	errno = 0;
	const ssize_t result = sendmsg(sv[0], &msg, 0);
	t->err = errno;
	snprintf(t->note, sizeof(t->note), "result=%zd errno=%d", result, t->err);
	close(sv[0]);
	close(sv[1]);
	t->result = result == -1 && t->err == EFAULT ? 1 : -2;
}

static void t_recvmsg_null_msg(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	const int flags[] = { MSG_WAITALL, MSG_WAITALL | MSG_PEEK, MSG_OOB };
	int ok = 1;

	for (int i = 0; i < 3; i++) {
		errno = 0;
		if (recvmsg(sv[0], NULL, flags[i]) != -1 || errno != EFAULT) {
			ok = 0;
			snprintf(t->note, sizeof(t->note), "flags=%d errno=%d", flags[i], errno);
		}
	}
	close(sv[0]);
	close(sv[1]);
	t->result = ok ? 1 : -2;
}

static void t_recvmsg_iov_over_limit(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	long max_iov = sysconf(_SC_IOV_MAX);
	char byte;
	struct iovec iov = { &byte, 1 };
	struct msghdr msg = {0};
	int ok = max_iov > 0 && max_iov < INT_MAX;

	msg.msg_iov = &iov;
	msg.msg_iovlen = ok ? (size_t) max_iov + 1 : 0;
	for (int i = 0; ok && i < 2; i++) {
		int flags = i == 0 ? MSG_WAITALL : MSG_WAITALL | MSG_PEEK;
		errno = 0;
		if (recvmsg(sv[0], &msg, flags) != -1 || (errno != EMSGSIZE && errno != EINVAL)) {
			ok = 0;
			snprintf(t->note, sizeof(t->note), "flags=%d errno=%d max_iov=%ld", flags, errno, max_iov);
		}
	}
	close(sv[0]);
	close(sv[1]);
	t->result = ok ? 1 : -2;
}

static void t_close_invalid_fd(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	char byte;
	write(sv[0], "x", 1);
	read(sv[1], &byte, 1);
	errno = 0;
	int negative = close(-1);
	int negative_errno = errno;
	int first = close(sv[0]);
	errno = 0;
	int duplicate = close(sv[0]);
	int duplicate_errno = errno;
	close(sv[1]);
	t->result = negative == -1 && negative_errno == EBADF && first == 0
		&& duplicate == -1 && duplicate_errno == EBADF ? 1 : -2;
	snprintf(t->note, sizeof(t->note), "negative=%d/%d first=%d duplicate=%d/%d",
		negative, negative_errno, first, duplicate, duplicate_errno);
}

static void t_iovcnt_over_limit_no_register(task_t *t)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		t->result = -1;
		return;
	}
	long max_iov = sysconf(_SC_IOV_MAX);
	if (max_iov <= 0 || max_iov >= INT_MAX) {
		close(sv[0]);
		close(sv[1]);
		t->result = 1;
		snprintf(t->note, sizeof(t->note), "system iovec limit unavailable; skipped");
		return;
	}
	int cnt = (int) max_iov + 1;
	struct iovec *iov = calloc((size_t) cnt, sizeof(*iov));
	char byte = 'v';
	if (!iov) {
		close(sv[0]);
		close(sv[1]);
		t->result = -2;
		return;
	}
	for (int i = 0; i < cnt; i++) {
		iov[i].iov_base = &byte;
		iov[i].iov_len = 1;
	}
	errno = 0;
	ssize_t result = t->n == 0 ? readv(sv[0], iov, cnt) : writev(sv[0], iov, cnt);
	int call_errno = errno;
	bool registered = php_coro_hook_fd_registered(sv[0]);
	g_zero_read_query_fd = sv[0];
	g_zero_read_query_flags = -1;
	pthread_t thread;
	int thread_result = pthread_create(&thread, NULL, t_zero_read_query_flags, NULL);
	if (thread_result == 0) {
		pthread_join(thread, NULL);
	}
	t->result = result == -1 && call_errno == EINVAL && !registered && thread_result == 0
		&& g_zero_read_query_flags >= 0 && !(g_zero_read_query_flags & O_NONBLOCK) ? 1 : -3;
	snprintf(t->note, sizeof(t->note), "api=%s iovcnt=%d result=%zd errno=%d registered=%d flags=%d",
		t->n == 0 ? "readv" : "writev", cnt, result, call_errno, registered,
		g_zero_read_query_flags);
	free(iov);
	close(sv[0]);
	close(sv[1]);
	g_zero_read_query_fd = -1;
}

static void t_ioctl_cloexec_noarg(task_t *t)
{
#if defined(FIOCLEX) && defined(FIONCLEX)
	int fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (fd < 0) { t->result = -1; return; }
	int initial_flags = fcntl(fd, F_GETFD);
	int set_result = ioctl(fd, FIOCLEX);
	int set_flags = fcntl(fd, F_GETFD);
	int clear_result = ioctl(fd, FIONCLEX);
	int clear_flags = fcntl(fd, F_GETFD);
	t->result = initial_flags >= 0 && set_result == 0 && (set_flags & FD_CLOEXEC)
		&& clear_result == 0 && clear_flags >= 0 && !(clear_flags & FD_CLOEXEC) ? 1 : -1;
	close(fd);
#else
	t->result = 1;
	snprintf(t->note, sizeof(t->note), "FIOCLEX/FIONCLEX unavailable");
#endif
}

/* 一个协程在 pipe 上等读，另一个协程 close 写端：读端得到 EOF（0） */
static int g_cw[2];
static void t_cw_reader(task_t *t)
{
	char b[2];
	ssize_t n = read(g_cw[0], b, 1);
	t->result = (n == 0) ? 1 : -1;
}
static void t_cw_closer(task_t *t)
{
	usleep(40000);
	close(g_cw[1]);
	t->result = 1;
}

/* 一个协程在 socket 上等读，另一个协程把这个 fd 自己 close 掉：等待者被唤醒并得到 EBADF */
static int g_cs[2];
static void t_cs_reader(task_t *t)
{
	char b[2];
	ssize_t n = read(g_cs[0], b, 1);
	t->result = (n == -1 && errno == EBADF) ? 1 : -1;
	t->err = errno;
}
static void t_cs_closer(task_t *t)
{
	usleep(40000);
	close(g_cs[0]);
	t->result = 1;
}

static int g_lowfd_peer = -1;
static double g_lowfd_start;

static void t_lowfd_stdin_reader(task_t *t)
{
	char byte = 0;
	ssize_t n = read(STDIN_FILENO, &byte, 1);
	t->result = n == 1 && byte == 'x' ? 1 : -1;
	t->err = errno;
}

static void t_lowfd_scheduler_marker(task_t *t)
{
	t->result = 1;
}

static void *t_lowfd_delayed_writer(void *arg)
{
	struct timespec delay = { .tv_sec = 0, .tv_nsec = 200000000L };
	(void) arg;
	nanosleep(&delay, NULL);
	return (void *) (intptr_t) (write(g_lowfd_peer, "x", 1) == 1);
}

/* 父协程写 pipe，子协程读：协程间经 pipe 通信 */
static int g_pp[2];
static void t_pipe_reader(task_t *t)
{
	char b[8] = {0};
	ssize_t n = read(g_pp[0], b, sizeof(b));
	t->result = (n == 3 && !memcmp(b, "abc", 3)) ? 1 : -1;
}
static void t_pipe_writer(task_t *t)
{
	usleep(30000);
	t->result = write(g_pp[1], "abc", 3) == 3 ? 1 : -1;
}

/* 大写入：写满管道缓冲，另一个协程慢慢读（验证 write 的"写够为止"） */
/* 第三个协程在写协程让出期间登记很多新 fd，迫使钩子的 fd 表 realloc */
static void t_many_fds(task_t *t)
{
	enum { N = 150 };
	int sv[N][2], made = 0, okc = 0;
	usleep(10000);
	for (int i = 0; i < N; i++) {
		if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv[i]) != 0) break;
		made++;
		char b[2];
		if (write(sv[i][1], "x", 1) == 1 && read(sv[i][0], b, 1) == 1) okc++;
	}
	for (int i = 0; i < made; i++) { close(sv[i][0]); close(sv[i][1]); }
	t->result = (made == N && okc == N) ? 1 : -1;
	t->n = okc;
}
static size_t g_big = 512 * 1024;
static void t_big_writer(task_t *t)
{
	char *buf = malloc(g_big);
	memset(buf, 'z', g_big);
	ssize_t n = write(g_pp[1], buf, g_big);
	t->result = (n == (ssize_t) g_big) ? 1 : -1;
	t->n = (int) n;
	free(buf);
}
static void t_big_reader(task_t *t)
{
	char buf[16384];
	size_t total = 0;
	usleep(20000);
	while (total < g_big) {
		ssize_t n = read(g_pp[0], buf, sizeof(buf));
		if (n <= 0) break;
		total += (size_t) n;
		if ((total / sizeof(buf)) % 8 == 0) usleep(1000);
	}
	t->result = (total == g_big) ? 1 : -1;
	t->n = (int) total;
}

static int g_lockfd_path_ready;
static char g_lockpath[] = "/tmp/phpco_hook_lock.XXXXXX";
static void t_flock(task_t *t)
{
	int fd = open(g_lockpath, O_RDWR);			/* 每个任务各自 open：两个 open file description */
	flock(fd, LOCK_EX);							/* 同步写法：阻塞等锁 */
	usleep(t->n * 1000);						/* 持锁期间让出 */
	flock(fd, LOCK_UN);
	close(fd);
	t->result = 1;
}

static void *t_flock_interrupt_release(void *arg)
{
	int fd = *(int *) arg;
	struct timespec delay = { .tv_sec = 0, .tv_nsec = 250000000L };
	nanosleep(&delay, NULL);
	if (flock(fd, LOCK_UN) != 0) {
		g_sleep_signal_send_error = errno;
	}
	return NULL;
}

static void t_flock_interrupted(task_t *t)
{
	int holder = open(g_lockpath, O_RDWR);
	int waiter = open(g_lockpath, O_RDWR);
	if (holder < 0 || waiter < 0 || flock(holder, LOCK_EX) != 0) {
		if (holder >= 0) close(holder);
		if (waiter >= 0) close(waiter);
		t->result = -1;
		return;
	}
	struct sigaction action = {0}, previous;
	action.sa_handler = t_sleep_signal_handler;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGUSR1, &action, &previous) != 0) {
		flock(holder, LOCK_UN);
		close(holder);
		close(waiter);
		t->result = -2;
		return;
	}
	g_sleep_signal_seen = 0;
	g_sleep_signal_target = pthread_self();
	g_sleep_signal_send_error = 0;
	pthread_t sender, releaser;
	if (pthread_create(&sender, NULL, t_sleep_signal_sender, NULL) != 0) {
		sigaction(SIGUSR1, &previous, NULL);
		flock(holder, LOCK_UN);
		close(holder);
		close(waiter);
		t->result = -3;
		return;
	}
	if (pthread_create(&releaser, NULL, t_flock_interrupt_release, &holder) != 0) {
		pthread_join(sender, NULL);
		sigaction(SIGUSR1, &previous, NULL);
		flock(holder, LOCK_UN);
		close(holder);
		close(waiter);
		t->result = -4;
		return;
	}
	double start = now_ms();
	errno = 0;
	int result = flock(waiter, LOCK_EX);
	int wait_error = errno;
	t->n = (int) (now_ms() - start);
	pthread_join(sender, NULL);
	pthread_join(releaser, NULL);
	sigaction(SIGUSR1, &previous, NULL);
	if (result == 0) {
		flock(waiter, LOCK_UN);
	}
	close(waiter);
	close(holder);
	t->err = wait_error;
	t->result = result == -1 && wait_error == EINTR && t->n < 180
		&& g_sleep_signal_seen == 1 && g_sleep_signal_send_error == 0 ? 1 : -5;
	snprintf(t->note, sizeof(t->note), "result=%d errno=%d elapsed=%dms signals=%d",
		result, wait_error, t->n, (int) g_sleep_signal_seen);
}

#if defined(F_OFD_SETLK) && defined(F_OFD_SETLKW)
static volatile int g_ofd_lock_ready;
static volatile int g_ofd_lock_error;
static double g_ofd_marker_time;

static void *t_ofd_external_locker(void *arg)
{
	(void) arg;
	int fd = open(g_lockpath, O_RDWR);
	if (fd < 0) {
		g_ofd_lock_error = errno;
		__atomic_store_n(&g_ofd_lock_ready, 1, __ATOMIC_RELEASE);
		return NULL;
	}
	struct flock lock = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
	if (fcntl(fd, F_OFD_SETLK, &lock) != 0) {
		g_ofd_lock_error = errno;
		__atomic_store_n(&g_ofd_lock_ready, 1, __ATOMIC_RELEASE);
		close(fd);
		return NULL;
	}
	__atomic_store_n(&g_ofd_lock_ready, 1, __ATOMIC_RELEASE);
	usleep(120000);
	lock.l_type = F_UNLCK;
	if (fcntl(fd, F_OFD_SETLK, &lock) != 0) {
		g_ofd_lock_error = errno;
	}
	close(fd);
	return NULL;
}

static void t_ofd_marker(task_t *t)
{
	usleep(20000);
	g_ofd_marker_time = now_ms();
	t->result = 1;
}

static void t_ofd_blocking_wait(task_t *t)
{
	int fd = open(g_lockpath, O_RDWR);
	if (fd < 0) { t->result = -1; return; }
	struct flock lock = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
	static task_t marker_task;
	static job_t marker_job;
	memset(&marker_task, 0, sizeof(marker_task));
	marker_job = (job_t) { t_ofd_marker, &marker_task };
	php_coro_spawn(job_main, &marker_job);
	double start = now_ms();
	int result = fcntl(fd, F_OFD_SETLKW, &lock);
	t->n = (int) (now_ms() - start);
	t->result = result == 0 && marker_task.result == 1
		&& g_ofd_marker_time - start < 80 && t->n >= 80 ? 1 : -2;
	close(fd);
}

static void t_ofd_cancel_wait(task_t *t)
{
	int fd = open(g_lockpath, O_RDWR);
	if (fd < 0) { t->result = -1; return; }
	struct flock lock = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
	double cancel_at = now_ms() + 30;
	bool callback_set = php_coro_set_io_cancel_callback(t_cancel_at_deadline, &cancel_at);
	double start = now_ms();
	errno = 0;
	int result = fcntl(fd, F_OFD_SETLKW, &lock);
	int lock_error = errno;
	t->n = (int) (now_ms() - start);
	(void) php_coro_set_io_cancel_callback(NULL, NULL);
	t->err = lock_error;
	t->result = callback_set && result == -1 && lock_error == ECANCELED && t->n < 100 ? 1 : -2;
	snprintf(t->note, sizeof(t->note), "result=%d errno=%d elapsed=%dms", result, lock_error, t->n);
	close(fd);
}

static void t_ofd_signal_wait(task_t *t)
{
	int fd = open(g_lockpath, O_RDWR);
	if (fd < 0) { t->result = -1; return; }
	struct flock lock = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
	struct sigaction action = {0}, previous;
	action.sa_handler = t_sleep_signal_handler;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGUSR1, &action, &previous) != 0) {
		close(fd);
		t->result = -2;
		return;
	}
	g_sleep_signal_seen = 0;
	g_sleep_signal_target = pthread_self();
	g_sleep_signal_send_error = 0;
	pthread_t sender;
	if (pthread_create(&sender, NULL, t_sleep_signal_sender, NULL) != 0) {
		sigaction(SIGUSR1, &previous, NULL);
		close(fd);
		t->result = -3;
		return;
	}
	double start = now_ms();
	errno = 0;
	int result = fcntl(fd, F_OFD_SETLKW, &lock);
	int lock_error = errno;
	t->n = (int) (now_ms() - start);
	pthread_join(sender, NULL);
	sigaction(SIGUSR1, &previous, NULL);
	t->err = lock_error;
	t->result = result == -1 && lock_error == EINTR && t->n < 100
		&& g_sleep_signal_seen == 1 && g_sleep_signal_send_error == 0 ? 1 : -4;
	snprintf(t->note, sizeof(t->note), "result=%d errno=%d elapsed=%dms signals=%d",
		result, lock_error, t->n, (int) g_sleep_signal_seen);
	close(fd);
}
#endif

static void t_waitpid(task_t *t)
{
	pid_t p = fork();
	if (p == 0) { usleep(t->n * 1000); _exit(7); }
	int st = 0;
	pid_t r = waitpid(p, &st, 0);
	t->result = (r == p && WIFEXITED(st) && WEXITSTATUS(st) == 7) ? 1 : -1;
}

static void t_waitpid_interrupted(task_t *t)
{
	pid_t p = fork();
	if (p == 0) { usleep(500000); _exit(7); }
	if (p < 0) {
		t->result = -1;
		return;
	}
	struct sigaction action = {0}, previous;
	action.sa_handler = t_sleep_signal_handler;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGUSR1, &action, &previous) != 0) {
		kill(p, SIGKILL);
		waitpid(p, NULL, 0);
		t->result = -2;
		return;
	}
	g_sleep_signal_seen = 0;
	g_sleep_signal_target = pthread_self();
	g_sleep_signal_send_error = 0;
	pthread_t sender;
	if (pthread_create(&sender, NULL, t_sleep_signal_sender, NULL) != 0) {
		sigaction(SIGUSR1, &previous, NULL);
		kill(p, SIGKILL);
		waitpid(p, NULL, 0);
		t->result = -3;
		return;
	}
	int status = 0;
	double start = now_ms();
	errno = 0;
	pid_t result = waitpid(p, &status, 0);
	int wait_error = errno;
	t->n = (int) (now_ms() - start);
	pthread_join(sender, NULL);
	sigaction(SIGUSR1, &previous, NULL);
	t->err = wait_error;
	bool interrupted = result == -1 && wait_error == EINTR && t->n < 180
		&& g_sleep_signal_seen == 1 && g_sleep_signal_send_error == 0;
	if (result != p) {
		kill(p, SIGKILL);
		waitpid(p, NULL, 0);
	}
	t->result = interrupted ? 1 : -4;
	snprintf(t->note, sizeof(t->note), "result=%ld errno=%d elapsed=%dms signals=%d",
		(long) result, wait_error, t->n, (int) g_sleep_signal_seen);
}

static void t_regular_file(task_t *t)
{
	/* 普通文件：不登记，read/write 原样走 libc */
	int fd = open("/tmp/phpco_hook_regular", O_RDWR | O_CREAT | O_TRUNC, 0600);
	char b[8] = {0};
	ssize_t w = write(fd, "hello", 5);
	lseek(fd, 0, SEEK_SET);
	ssize_t r = read(fd, b, 5);
	int reg = php_coro_hook_fd_registered(fd);
	t->result = (w == 5 && r == 5 && !memcmp(b, "hello", 5) && !reg) ? 1 : -1;
	close(fd);
	unlink("/tmp/phpco_hook_regular");
}

/* ---------- PHP 请求（里面没有任何协程写法） ---------- */

typedef struct {
	char id[8];
	const char *code;
	char result[256];
	double t0, t1;
	int ok, started;
	int cancel_after_ms;
	double cancel_at;
} preq_t;

static void preq_main(void *a)
{
	preq_t *r = a;
	r->t0 = now_ms();
	if (php_request_startup() == FAILURE) { r->t1 = now_ms(); return; }
	r->started = 1;
	if (r->cancel_after_ms > 0) {
		r->cancel_at = now_ms() + r->cancel_after_ms;
		if (!php_coro_set_io_cancel_callback(t_cancel_at_deadline, &r->cancel_at)) {
			snprintf(r->result, sizeof(r->result), "<cancel callback install failed>");
			php_request_shutdown((void *) 0);
			r->t1 = now_ms();
			return;
		}
	}
	/* 不设 SG(headers_sent)：真实的 FPM 请求在输出之前 headers 并未发出，而 session_start() 在 headers 已发出时会直接失败 */
	SG(request_info).no_headers = 1;
	zend_try {
		zval rv;
		ZVAL_UNDEF(&rv);
		zend_eval_string("ini_set('display_errors','0'); set_time_limit(0); $__r = '';", NULL, "t");
		zend_eval_string(r->code, NULL, "t");
		if (EG(exception)) { zend_clear_exception(); snprintf(r->result, sizeof(r->result), "<exception>"); }
		else if (zend_eval_string("(string)($__r ?? '')", &rv, "t") == SUCCESS && Z_TYPE(rv) == IS_STRING) {
			snprintf(r->result, sizeof(r->result), "%s", Z_STRVAL(rv));
			r->ok = 1;
		} else {
			snprintf(r->result, sizeof(r->result), "<eval failed>");
		}
		zval_ptr_dtor(&rv);
	} zend_catch {
		snprintf(r->result, sizeof(r->result), "<bailout>");
	} zend_end_try();
	if (r->cancel_after_ms > 0) {
		(void) php_coro_set_io_cancel_callback(NULL, NULL);
	}
	php_request_shutdown((void *) 0);
	r->t1 = now_ms();
}

static double run_preqs(preq_t *r, int n)
{
	for (int i = 0; i < n; i++) php_coro_spawn(preq_main, &r[i]);
	double t = now_ms();
	php_coro_run();
	return now_ms() - t;
}

static void init_preq(preq_t *r, const char *id, const char *code)
{
	memset(r, 0, sizeof(*r));
	snprintf(r->id, sizeof(r->id), "%s", id);
	r->code = code;
}

static bool all_result(preq_t *r, int n, const char *want)
{
	for (int i = 0; i < n; i++) if (!r[i].ok || strcmp(r[i].result, want)) return false;
	return true;
}

static const char *PHP_SLEEP =
	"$t = microtime(true); sleep(1); usleep(100000); $d = microtime(true) - $t; $__r = (string)($d > 1.09 && $d < 1.6 ? 'ok' : 'bad:' . round($d, 3));";

static const char *PHP_CURL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $c = curl_init('http://127.0.0.1:' . $p . '/delay?ms=300'); curl_setopt($c, CURLOPT_RETURNTRANSFER, 1); curl_setopt($c, CURLOPT_TIMEOUT, 10);"
	"$r = curl_exec($c); $e = curl_errno($c); curl_close($c); $__r = (string)((strlen($r) === 2048 && $e === 0) ? 'ok' : 'bad:' . $e . ':' . strlen((string)$r));";

/* The upstream reads headers only: a 32 MiB CURLOPT_INFILE upload stalls once the socket buffer is full, which is
 * the deterministic cancellation point for an upload (run with cancel_after_ms). */
static const char *PHP_CURL_UPLOAD_CANCEL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $f = tempnam(sys_get_temp_dir(), 'coup'); file_put_contents($f, str_repeat('x', 33554432));"
	"$c = curl_init('http://127.0.0.1:' . $p . '/delay?ms=5000'); curl_setopt_array($c, [CURLOPT_PUT => true, CURLOPT_INFILE => fopen($f, 'r'),"
	"CURLOPT_INFILESIZE => 33554432, CURLOPT_RETURNTRANSFER => true, CURLOPT_TIMEOUT => 10, CURLOPT_NOSIGNAL => true]);"
	"$ok = curl_exec($c); $e = curl_errno($c); curl_close($c); unlink($f);"
	"$__r = (!$ok && $e !== 0) ? 'cancel-error:' . $e : 'bad:' . $e;";

static const char *PHP_CURL_GET_CANCEL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $c = curl_init('http://127.0.0.1:' . $p . '/delay?ms=5000');"
	"curl_setopt_array($c, [CURLOPT_RETURNTRANSFER => true, CURLOPT_TIMEOUT => 10, CURLOPT_NOSIGNAL => true]);"
	"$ok = curl_exec($c); $e = curl_errno($c); curl_close($c); $__r = (!$ok && $e !== 0) ? 'cancel-error:' . $e : 'bad:' . $e;";

static const char *PHP_FGC =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $r = file_get_contents('http://127.0.0.1:' . $p . '/delay?ms=300'); $__r = (string)(strlen((string)$r) === 2048 ? 'ok' : 'bad:' . strlen((string)$r));";

static const char *PHP_FSOCK =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $f = fsockopen('127.0.0.1', $p, $en, $es, 5); fwrite($f, \"GET /delay?ms=300 HTTP/1.0\\r\\n\\r\\n\"); $b = '';"
	"while (!feof($f)) { $b .= fread($f, 8192); } fclose($f); $__r = (string)(strlen($b) > 2048 ? 'ok' : 'bad:' . strlen($b));";

static const char *PHP_STREAM_SELECT =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $s = stream_socket_client('tcp://127.0.0.1:' . $p, $en, $es, 5); fwrite($s, \"GET /delay?ms=300 HTTP/1.0\\r\\n\\r\\n\");"
	"$r = [$s]; $w = null; $e = null; $n = stream_select($r, $w, $e, 5); $b = stream_get_contents($s); fclose($s);"
	"$__r = (string)($n === 1 && strlen($b) > 2048 ? 'ok' : \"bad:$n:\" . strlen($b));";

static const char *PHP_STREAM_CANCEL_READ =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $s = stream_socket_client('tcp://127.0.0.1:' . $p, $en, $es, 5);"
	"fwrite($s, \"WAIT 500\\n\"); $r = @fread($s, 1); $meta = stream_get_meta_data($s); fclose($s);"
	"$__r = (string)($r === false && !$meta['timed_out'] && !$meta['eof'] ? 'cancel-error' : 'bad:' . gettype($r) . ':' . (int)$meta['timed_out'] . ':' . (int)$meta['eof']);";

static const char *PHP_STREAM_GET_CONTENTS_CANCEL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $s = stream_socket_client('tcp://127.0.0.1:' . $p, $en, $es, 5);"
	"fwrite($s, \"WAIT 500\\n\"); $r = @stream_get_contents($s); $meta = stream_get_meta_data($s); fclose($s);"
	"$__r = (string)($r === false && !$meta['timed_out'] && !$meta['eof'] ? 'cancel-error' : 'bad:' . gettype($r) . ':' . (int)$meta['timed_out'] . ':' . (int)$meta['eof']);";

static const char *PHP_STREAM_WRITE_CANCEL =
	"[$a, $b] = stream_socket_pair(STREAM_PF_UNIX, STREAM_SOCK_STREAM, STREAM_IPPROTO_IP); stream_set_timeout($a, 10);"
	"$payload = str_repeat('x', 1048576); $before = error_get_last();"
	"$ok = fwrite($a, $payload); $last = error_get_last();"
	"$warn = is_array($last) && strpos((string)($last['message'] ?? ''), 'Send of') !== false && $last !== $before;"
	"fclose($a); fclose($b);"
	"$__r = (string)(($ok === false || (is_int($ok) && $ok < strlen($payload))) && !$warn"
	" ? 'cancel-error' : 'bad:' . var_export($ok, true) . ':' . var_export($last, true));";

static const char *PHP_OPENSSL_TLS_READ_CANCEL =
	"if (!extension_loaded('openssl')) { $__r = 'skip-no-openssl'; } else {"
	"$p = (int)getenv('PHP_CORO_TEST_TLS_PORT'); $ctx = stream_context_create(['ssl' => ['verify_peer' => false, 'verify_peer_name' => false]]);"
	"$s = @stream_socket_client('tls://127.0.0.1:' . $p, $en, $es, 3, STREAM_CLIENT_CONNECT, $ctx);"
	"if (!$s) { $__r = 'bad:connect:' . $es; } else { stream_set_timeout($s, 3); usleep(200000);"
	"$r = @fread($s, 1); $meta = stream_get_meta_data($s); fclose($s);"
	"$__r = (string)($r === false && !$meta['timed_out'] && !$meta['eof'] ? 'cancel-error' : 'bad:' . gettype($r) . ':' . (int)$meta['timed_out'] . ':' . (int)$meta['eof']); } }";

static const char *PHP_FILE_GET_CONTENTS_CANCEL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $r = @file_get_contents('http://127.0.0.1:' . $p . '/delay?ms=500');"
	"$__r = (string)($r === false ? 'cancel-error' : 'bad:' . gettype($r) . ':' . strlen((string)$r));";

static const char *PHP_DOM_HTML_DOCUMENT_CANCEL =
	"$c = 'Dom' . chr(92) . 'HTMLDocument'; if (!class_exists($c)) { $__r = 'skip-no-dom'; } else {"
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); try { $doc = call_user_func([$c, 'createFromFile'], 'http://127.0.0.1:' . $p . '/dom-partial?ms=500');"
	"$__r = $doc === false ? 'cancel-error' : 'bad:document'; } catch (Throwable $e) { $__r = 'cancel-error'; } }";

static const char *PHP_SOAP_HTTP_BODY_CANCEL =
	"if (!class_exists('SoapClient')) { $__r = 'skip-no-soap'; } else {"
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $url = 'http://127.0.0.1:' . $p . '/soap-partial?ms=500';"
	"$client = new SoapClient(null, ['location' => $url, 'uri' => 'urn:phpco', 'exceptions' => false]);"
	"try { $r = @$client->__doRequest('<request/>', $url, 'urn:phpco#test', SOAP_1_1);"
	"$__r = $r === null ? 'cancel-error' : 'bad:response:' . strlen((string)$r); } catch (Throwable $e) { $__r = 'cancel-error'; } }";

static const char *PHP_SOAP_CHUNKED_BODY_CANCEL =
	"if (!class_exists('SoapClient')) { $__r = 'skip-no-soap'; } else {"
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $url = 'http://127.0.0.1:' . $p . '/soap-chunked?ms=500';"
	"$client = new SoapClient(null, ['location' => $url, 'uri' => 'urn:phpco', 'exceptions' => false]);"
	"try { $r = @$client->__doRequest('<request/>', $url, 'urn:phpco#test', SOAP_1_1);"
	"$__r = $r === null ? 'cancel-error' : 'bad:response:' . strlen((string)$r); } catch (Throwable $e) { $__r = 'cancel-error'; } }";

static const char *PHP_HASH_UPDATE_STREAM_CANCEL =
	"[$r, $w] = stream_socket_pair(STREAM_PF_UNIX, STREAM_SOCK_STREAM, STREAM_IPPROTO_IP); fwrite($w, 'prefix');"
	"$ctx = hash_init('sha256'); $n = hash_update_stream($ctx, $r); fclose($r); fclose($w);"
	"$__r = (string)($n === -1 ? 'cancel-error' : 'bad:' . gettype($n) . ':' . (string)$n);";

static const char *PHP_PDO_SQLITE_LOB_CANCEL =
	"if (!in_array('sqlite', PDO::getAvailableDrivers(), true)) { $__r = 'skip-no-sqlite'; } else {"
	"$pdo = new PDO('sqlite::memory:', null, null, [PDO::ATTR_ERRMODE => PDO::ERRMODE_SILENT]); $pdo->exec('CREATE TABLE t (v BLOB)');"
	"[$r, $w] = stream_socket_pair(STREAM_PF_UNIX, STREAM_SOCK_STREAM, STREAM_IPPROTO_IP); fwrite($w, 'prefix');"
	"$stmt = $pdo->prepare('INSERT INTO t VALUES (?)'); $stmt->bindValue(1, $r, PDO::PARAM_LOB); $ok = $stmt->execute();"
	"$count = (int)$pdo->query('SELECT COUNT(*) FROM t')->fetchColumn(); fclose($r); fclose($w);"
	"$__r = (string)(!$ok && $count === 0 ? 'cancel-error' : 'bad:' . (int)$ok . ':' . $count); }";

static const char *PHP_SQLITE3_BLOB_STREAM_CANCEL =
	"if (!class_exists('SQLite3')) { $__r = 'skip-no-sqlite3'; } else {"
	"$db = new SQLite3(':memory:'); $db->exec('CREATE TABLE t (v BLOB)'); $stmt = $db->prepare('INSERT INTO t VALUES (?)');"
	"[$r, $w] = stream_socket_pair(STREAM_PF_UNIX, STREAM_SOCK_STREAM, STREAM_IPPROTO_IP); fwrite($w, 'prefix');"
	"$stmt->bindParam(1, $r, SQLITE3_BLOB); $result = @$stmt->execute(); $count = (int)$db->querySingle('SELECT COUNT(*) FROM t');"
	"fclose($r); fclose($w); $db->close(); $__r = (string)($result === false && $count === 0 ? 'cancel-error' : 'bad:' . (int)($result !== false) . ':' . $count); }";

static const char *PHP_PDO_MYSQL_LOB_CANCEL =
	"$dsn = getenv('PHP_CORO_TEST_MYSQL_DSN'); if (!$dsn || !in_array('mysql', PDO::getAvailableDrivers(), true)) { $__r = 'skip-no-mysql-dsn'; } else {"
	"try { $pdo = new PDO($dsn, getenv('PHP_CORO_TEST_MYSQL_USER') ?: null, getenv('PHP_CORO_TEST_MYSQL_PASSWORD') ?: null, [PDO::ATTR_ERRMODE => PDO::ERRMODE_SILENT, PDO::ATTR_EMULATE_PREPARES => false]);"
	"$pdo->exec('CREATE TEMPORARY TABLE IF NOT EXISTS phpco_cancel_lob (v LONGBLOB)'); $pdo->exec('DELETE FROM phpco_cancel_lob');"
	"[$r, $w] = stream_socket_pair(STREAM_PF_UNIX, STREAM_SOCK_STREAM, STREAM_IPPROTO_IP); fwrite($w, 'prefix');"
	"$stmt = $pdo->prepare('INSERT INTO phpco_cancel_lob(v) VALUES (?)'); $stmt->bindValue(1, $r, PDO::PARAM_LOB); usleep(700000);"
	"$ok = $stmt->execute(); $error = $stmt->errorCode(); fclose($r); fclose($w);"
	"$__r = (string)(!$ok && $error === 'HY000' ? 'cancel-error' : 'bad:' . (int)$ok . ':' . (string)$error);"
	"} catch (Throwable $e) { $__r = 'skip-mysql-unavailable'; } }";

static const char *PHP_PDO_MYSQL_EMULATED_LOB_CANCEL =
	"$dsn = getenv('PHP_CORO_TEST_MYSQL_DSN'); if (!$dsn || !in_array('mysql', PDO::getAvailableDrivers(), true)) { $__r = 'skip-no-mysql-dsn'; } else {"
	"try { $pdo = new PDO($dsn, getenv('PHP_CORO_TEST_MYSQL_USER') ?: null, getenv('PHP_CORO_TEST_MYSQL_PASSWORD') ?: null, [PDO::ATTR_ERRMODE => PDO::ERRMODE_SILENT, PDO::ATTR_EMULATE_PREPARES => true]);"
	"$pdo->exec('CREATE TEMPORARY TABLE IF NOT EXISTS phpco_emulated_lob (v LONGBLOB)'); $pdo->exec('DELETE FROM phpco_emulated_lob');"
	"[$r, $w] = stream_socket_pair(STREAM_PF_UNIX, STREAM_SOCK_STREAM, STREAM_IPPROTO_IP); fwrite($w, 'prefix');"
	"$stmt = $pdo->prepare('INSERT INTO phpco_emulated_lob(v) VALUES (?)'); $stmt->bindValue(1, $r, PDO::PARAM_LOB); $ok = $stmt->execute();"
	"$pos = ftell($r); fclose($r); fclose($w);"
	"$__r = (!$ok && $pos === 6) ? 'cancel-error' : 'bad:' . (int)$ok . ':' . $pos;"
	"} catch (Throwable $e) { $__r = 'bad:' . $e->getMessage(); } }";

static const char *PHP_HTTP_HEADERS_CANCEL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $s = @fopen('http://127.0.0.1:' . $p . '/headers-partial?ms=500', 'rb');"
	"$__r = (string)($s === false ? 'cancel-error' : 'bad:opened'); if (is_resource($s)) fclose($s);";

static const char *PHP_FILE_LINES_CANCEL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $r = @file('http://127.0.0.1:' . $p . '/partial?ms=500');"
	"$__r = (string)($r === false ? 'cancel-error' : 'bad:' . gettype($r) . ':' . count($r));";

static const char *PHP_SPL_READ_AHEAD_CANCEL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $f = new SplFileObject('http://127.0.0.1:' . $p . '/partial?ms=500');"
	"$f->setFlags(SplFileObject::READ_AHEAD); $first = $f->current();"
	"try { $f->next(); $__r = 'bad:eof:' . bin2hex((string)$first); }"
	"catch (RuntimeException $e) { $__r = $first === \"prefix\\n\" ? 'cancel-error' : 'bad:first:' . bin2hex((string)$first); }";

static const char *PHP_SPL_FGETCSV_MULTILINE_CANCEL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $f = new SplFileObject('http://127.0.0.1:' . $p . '/csv-partial?ms=500');"
	"$f->setFlags(SplFileObject::READ_CSV); try { $row = $f->current(); $__r = 'bad:' . json_encode($row); }"
	"catch (RuntimeException $e) { $__r = 'cancel-error'; }";

static const char *PHP_META_TAGS_CANCEL =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $r = @get_meta_tags('http://127.0.0.1:' . $p . '/meta-partial?ms=500');"
	"$__r = (string)($r === false ? 'cancel-error' : 'bad:' . bin2hex($r['x'] ?? 'missing'));";

static const char *PHP_TIDY_REPAIR_FILE_CANCEL =
	"if (!function_exists('tidy_repair_file')) { $__r = 'skip-no-tidy'; } else {"
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $r = @tidy_repair_file('http://127.0.0.1:' . $p . '/partial?ms=500');"
	"$__r = (string)($r === false ? 'cancel-error' : 'bad:' . gettype($r) . ':' . strlen((string)$r)); }";

static const char *PHP_FGETS_PARTIAL_CANCEL =
	"$p = stream_socket_pair(STREAM_PF_UNIX, STREAM_SOCK_STREAM, STREAM_IPPROTO_IP); [$r, $w] = $p; fwrite($w, 'prefix');"
	"$line = @fgets($r); fclose($r); fclose($w); $__r = (string)($line === false ? 'cancel-error' : 'bad:' . bin2hex($line));";

static const char *PHP_FGETCSV_MULTILINE_CANCEL =
	"$p = stream_socket_pair(STREAM_PF_UNIX, STREAM_SOCK_STREAM, STREAM_IPPROTO_IP); [$r, $w] = $p;"
	"fwrite($w, chr(34) . \"partial\\n\"); $row = @fgetcsv($r); fclose($r); fclose($w);"
	"$__r = (string)($row === false ? 'cancel-error' : 'bad:' . json_encode($row));";

static const char *PHP_FPASSTHRU_CANCEL =
	"[$r, $w] = stream_socket_pair(STREAM_PF_UNIX, STREAM_SOCK_STREAM, STREAM_IPPROTO_IP); fwrite($w, 'prefix');"
	"$n = fpassthru($r); $__r = (string)($n === -1 ? 'cancel-error' : 'bad:' . gettype($n) . ':' . (string)$n);";

static const char *PHP_MULTI =
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $out = []; for ($i = 0; $i < 3; $i++) { $r = file_get_contents('http://127.0.0.1:' . $p . '/delay?ms=100'); $out[] = strlen($r); }"
	"$__r = (string)($out === [2048, 2048, 2048] ? 'ok' : 'bad:' . implode(',', $out));";

static const char *PHP_GETHOSTBYNAME =
	"$a = gethostbyname('localhost'); $b = gethostbyname('localhost');"
	"$__r = (string)($a === '127.0.0.1' && $b === '127.0.0.1' ? 'ok' : 'bad:' . $a . ':' . $b);";

static const char *PHP_GETHOSTBYADDR =
	"$a = gethostbyaddr('127.0.0.1'); $b = gethostbyaddr('127.0.0.1');"
	"$__r = (string)(is_string($a) && $a !== '' && is_string($b) && $b === $a ? 'ok' : 'bad:' . var_export([$a, $b], true));";

static const char *PHP_DNS_GET_RECORD =
	"$a = @dns_get_record('localhost', DNS_A); $b = @dns_get_record('localhost', DNS_A);"
	"$__r = (string)(is_array($a) && is_array($b) ? 'ok' : 'bad:' . gettype($a) . ':' . gettype($b));";

static const char *PHP_SOCKETS_READ =
	"if (!extension_loaded('sockets')) { $__r = 'skip-no-sockets'; } else {"
	"$p = (int)getenv('PHP_CORO_TEST_PORT'); $s = socket_create(AF_INET, SOCK_STREAM, SOL_TCP);"
	"if (!socket_connect($s, '127.0.0.1', $p)) { $__r = 'bad:connect:' . socket_last_error(); } else {"
	"socket_write($s, \"GET /delay?ms=300 HTTP/1.0\\r\\n\\r\\n\"); $b = '';"
	"while (($c = @socket_read($s, 8192)) !== false && $c !== '') { $b .= $c; } socket_close($s);"
	"$__r = (string)(strlen($b) > 2048 ? 'ok' : 'bad:' . strlen($b)); } }";

static const char *PHP_SOCKETS_NORMAL_READ_NONBLOCK =
	"if (!extension_loaded('sockets')) { $__r = 'skip-no-sockets'; } else {"
	"socket_create_pair(AF_UNIX, SOCK_STREAM, 0, $pair); [$r, $w] = $pair; socket_set_nonblock($r);"
	"$empty = socket_read($r, 16, PHP_NORMAL_READ); socket_write($w, 'tail');"
	"$partial = socket_read($r, 16, PHP_NORMAL_READ); socket_close($r); socket_close($w);"
	"$__r = ($empty === '' && $partial === 'tail') ? 'ok' : 'bad:normal-read'; }";

/* stream_copy_to_stream() from a file uses sendfile(), which bypasses the hooked write(): a full peer buffer must
 * make it wait (and yield) rather than return a short count as if the socket were non-blocking. */
static const char *PHP_STREAM_COPY_BACKPRESSURE =
	"$p = (int)getenv('PHP_CORO_TEST_DRAIN_PORT'); $s = stream_socket_client('tcp://127.0.0.1:' . $p, $en, $es, 5);"
	"$f = tempnam(sys_get_temp_dir(), 'cocopy'); file_put_contents($f, str_repeat('x', 33554432));"
	"fwrite($s, \"DRAIN 33554432 5\\n\"); $n = stream_copy_to_stream(fopen($f, 'r'), $s); $r = trim((string) fread($s, 8));"
	"fclose($s); unlink($f); $__r = ($n === 33554432 && $r === 'done') ? 'ok' : 'bad:' . $n . ':' . $r;";

static const char *PHP_PDO_MYSQL_SLEEP =
	"$dsn = getenv('PHP_CORO_TEST_MYSQL_DSN'); if (!$dsn || !in_array('mysql', PDO::getAvailableDrivers(), true)) { $__r = 'skip-no-mysql-dsn'; } else {"
	"try { $pdo = new PDO($dsn, getenv('PHP_CORO_TEST_MYSQL_USER') ?: null, getenv('PHP_CORO_TEST_MYSQL_PASSWORD') ?: null, [PDO::ATTR_ERRMODE => PDO::ERRMODE_EXCEPTION]);"
	"$t = hrtime(true); $pdo->query('SELECT SLEEP(0.3)')->fetch();"
	"$__r = (string)(hrtime(true) - $t > 200000000 ? 'ok' : 'bad:fast');"
	"} catch (Throwable $e) { $__r = 'skip-mysql-unavailable'; } }";

static const char *PHP_SESSION =
	"session_save_path('/tmp/phpco_hook_sess'); session_id('hooksame'); session_start();"
	"$sid = session_id(); $_SESSION['n'] = ($_SESSION['n'] ?? 0) + 1; usleep(200000); session_write_close(); $__r = (string)($sid === 'hooksame' ? 'ok' : 'sid:' . $sid);";

static const char *PHP_PROC =
	"$p = proc_open('sleep 0.3; echo hi', [1 => ['pipe', 'w']], $pipes); $o = trim(stream_get_contents($pipes[1])); $rc = proc_close($p);"
	"$__r = (string)($o === 'hi' && $rc === 0 ? 'ok' : \"bad:$o:$rc\");";

static const char *PHP_FILE =
	"$f = '/tmp/phpco_hook_php_' . getmypid() . '_' . mt_rand(); file_put_contents($f, str_repeat('x', 100000)); $n = strlen(file_get_contents($f)); unlink($f);"
	"$__r = (string)($n === 100000 ? 'ok' : 'bad:' . $n);";

int main(int argc, char **argv)
{
	/* run_coro_hook.sh owns and validates the upstream server lifecycle. */
	php_embed_init(argc, argv);

	zend_first_try {
		php_coro_hook_stats hs0, hs1;

		printf("== 0. 协程之外：不变量 I1（钩子必须是纯透传）==\n");
		int preinit_sv[2] = {-1, -1};
		int preinit_alias = -1;
		bool preinit_dup_ready = socketpair(AF_UNIX, SOCK_STREAM, 0, preinit_sv) == 0;
		if (preinit_dup_ready) {
			preinit_alias = dup(preinit_sv[0]);
			preinit_dup_ready = preinit_alias >= 0 && write(preinit_sv[1], "a", 1) == 1;
		}
		if (preinit_dup_ready) {
			g_predup_original_fd = preinit_sv[0];
			g_predup_alias_fd = preinit_alias;
			g_predup_write_fd = preinit_sv[1];
		}
		CHECK(preinit_dup_ready, "create dup alias before coroutine scheduler initialization");
		CHECK(php_coro_init(0), "php_coro_init 成功");
		if (sizeof(time_t) >= sizeof(int64_t)) {
			struct timeval huge_timeout = { .tv_sec = (time_t) (INT64_MAX / 1000 + 1), .tv_usec = 0 };
			CHECK(php_coro_hook_timeval_ms_for_test(&huge_timeout) == INT_MAX,
				"large socket/select timeout seconds saturate without signed overflow");
			struct timeval huge_fraction = { .tv_sec = 0, .tv_usec = (suseconds_t) INT64_MAX };
			CHECK(php_coro_hook_timeval_ms_for_test(&huge_fraction) == INT_MAX,
				"large socket/select timeout microseconds saturate without signed overflow");
		}
		{
			double t = now_ms();
			usleep(80000);
			double dt = now_ms() - t;
			CHECK(dt >= 78 && dt < 300, "协程外 usleep(80ms) 照常阻塞：%.0fms", dt);
			int sv[2];
			socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
			CHECK(write(sv[1], "ab", 2) == 2 && ({ char b[4]; read(sv[0], b, 2) == 2; }), "协程外 socketpair 读写正常");
			CHECK(!php_coro_hook_fd_registered(sv[0]), "协程外读写不会登记 fd");
			CHECK(!(fcntl(sv[0], F_GETFL) & O_NONBLOCK), "协程外 fd 仍是阻塞的");
			struct pollfd p = { sv[0], POLLIN, 0 };
			CHECK(poll(&p, 1, 50) == 0, "协程外 poll 超时返回 0");
			close(sv[0]); close(sv[1]);
			php_coro_hook_get_stats(&hs0);
			CHECK(hs0.yields == 0 && hs0.fds_registered == 0, "协程外没有任何让出或登记 (yields=%llu registered=%llu)", (unsigned long long) hs0.yields, (unsigned long long) hs0.fds_registered);
		}
		if (preinit_dup_ready) {
			task_t preinit_dup_read = {0};
			run_tasks(t_dup_alias_before_first_coroutine, &preinit_dup_read, 1);
			CHECK(preinit_dup_read.result == 1,
				"pre-init dup alias preserves blocking semantics after scheduler start (elapsed=%dms)",
				preinit_dup_read.n);
			close(preinit_alias);
			close(preinit_sv[0]);
			close(preinit_sv[1]);
			g_predup_original_fd = g_predup_alias_fd = g_predup_write_fd = -1;
		} else {
			if (preinit_alias >= 0) close(preinit_alias);
			if (preinit_sv[0] >= 0) close(preinit_sv[0]);
			if (preinit_sv[1] >= 0) close(preinit_sv[1]);
		}

		int ls = start_server();
		CHECK(ls >= 0 && srv_port > 0, "本地测试服务器线程监听 127.0.0.1:%d", srv_port);
		{
			char port_text[16];
			snprintf(port_text, sizeof(port_text), "%d", srv_port);
			setenv("PHP_CORO_TEST_DRAIN_PORT", port_text, 1);
		}

		printf("== 1. 睡眠类：sleep/usleep/nanosleep/clock_nanosleep ==\n");
		{
			task_t t[8] = {0};
			for (int i = 0; i < 8; i++) t[i].n = 200;
			double w = run_tasks(t_usleep, t, 8);
			CHECK(w < 400, "8 个 usleep(200ms) 并发，总 %.0fms（串行 1600ms）", w);
			w = run_tasks(t_nanosleep, t, 8);
			CHECK(w < 400, "8 个 nanosleep(200ms) 并发，总 %.0fms", w);
			w = run_tasks(t_clock_nanosleep, t, 8);
			CHECK(w < 400, "8 个 clock_nanosleep(200ms) 并发，总 %.0fms", w);
			task_t interrupted_sleep = {0};
			run_tasks(t_sleep_interrupted, &interrupted_sleep, 1);
			CHECK(interrupted_sleep.result == 1,
				"signal interrupts nanosleep/clock_nanosleep and reports remaining times (elapsed=%dms %s)",
				interrupted_sleep.n, interrupted_sleep.note);
			task_t canceled_sleep = {0};
			run_tasks(t_timer_wait_cooperative_cancel, &canceled_sleep, 1);
			CHECK(canceled_sleep.result == 1,
				"cooperative cancellation interrupts timer hooks persistently (%s)", canceled_sleep.note);
			task_t sleep_overflow = {0};
			run_tasks(t_sleep_timespec_overflow, &sleep_overflow, 1);
			CHECK(sleep_overflow.result == 1,
				"nanosleep large timespec falls back with EINTR (elapsed=%dms %s)",
				sleep_overflow.n, sleep_overflow.note);
			task_t clock_sleep_overflow = {.n = 1};
			run_tasks(t_sleep_timespec_overflow, &clock_sleep_overflow, 1);
			CHECK(clock_sleep_overflow.result == 1,
				"relative clock_nanosleep large timespec falls back with EINTR (elapsed=%dms %s)",
				clock_sleep_overflow.n, clock_sleep_overflow.note);
			task_t s[4] = {0};
			w = run_tasks(t_sleep, s, 4);
			CHECK(w >= 990 && w < 1400, "4 个 sleep(1) 并发，总 %.0fms（串行 4000ms）", w);
			int okc = 0; for (int i = 0; i < 4; i++) okc += s[i].result == 1;
			CHECK(okc == 4, "4 个 sleep 都正常返回");
			double min_ok = 1e9; for (int i = 0; i < 8; i++) if (t[i].t1 - t[i].t0 < min_ok) min_ok = t[i].t1 - t[i].t0;
			CHECK(min_ok >= 195, "每个 sleep 至少睡够 200ms（最短 %.0fms，不提前醒）", min_ok);
			task_t zero[2] = {0};
			zero[0].n = 0; zero[1].n = 0;
			w = run_tasks(t_usleep, zero, 2);
			CHECK(w < 100, "usleep(0) 不会卡住 (%.0fms)", w);
		}

		printf("== 2. 套接字读写：同步 recv/read/send/write 在协程里重叠 ==\n");
		{
			static task_t dns_task, dns_marker;
			static job_t dns_job, dns_marker_job;
			memset(&dns_task, 0, sizeof(dns_task));
			memset(&dns_marker, 0, sizeof(dns_marker));
			__atomic_store_n(&g_test_dns_started, 0, __ATOMIC_RELEASE);
			__atomic_store_n(&g_test_dns_finished, 0, __ATOMIC_RELEASE);
			dns_job = (job_t) { t_cooperative_dns_lookup, &dns_task };
			dns_marker_job = (job_t) { t_cooperative_dns_marker, &dns_marker };
			bool dns_spawned = php_coro_spawn(job_main, &dns_job) != NULL
				&& php_coro_spawn(job_main, &dns_marker_job) != NULL;
			php_coro_run();
			CHECK(dns_spawned && dns_task.result == 1 && dns_marker.result == 1
				&& __atomic_load_n(&g_test_dns_finished, __ATOMIC_ACQUIRE)
				&& dns_task.t1 - dns_task.t0 >= 180,
				"slow getaddrinfo runs outside scheduler while sibling coroutine progresses (dns=%ld marker=%ld elapsed=%.0fms)",
				dns_task.result, dns_marker.result, dns_task.t1 - dns_task.t0);

			php_coro_hook_get_stats(&hs0);
			task_t t[16] = {0};
			for (int i = 0; i < 16; i++) t[i].n = 300;
			double w = run_tasks(t_tcp_recv, t, 16);
			int okc = 0; for (int i = 0; i < 16; i++) okc += t[i].result == 1;
			CHECK(okc == 16, "16 个 connect+send+recv 全部拿到 pong (%d/16)", okc);
			CHECK(w < 800, "服务端每个延迟 300ms，16 个并发总 %.0fms（串行约 4800ms）", w);

			const char *oob_api[] = { "recv", "recvfrom", "recvmsg" };
			for (int api = 0; api < 3; api++) {
				task_t oob = {.n = api};
				run_tasks(t_tcp_recv_oob, &oob, 1);
				CHECK(oob.result == 1,
					"%s(MSG_OOB) wakes for TCP urgent data via POLLPRI before SO_RCVTIMEO (result=%ld errno=%d elapsed=%dms)",
					oob_api[api], oob.result, oob.err, oob.n);

				task_t interrupted_oob = {.n = api};
				run_tasks(t_tcp_recv_oob_interrupted, &interrupted_oob, 1);
				CHECK(interrupted_oob.result == 1,
					"SIGUSR1 interrupts %s(MSG_OOB) wait and returns EINTR (%s)",
					oob_api[api], interrupted_oob.note);

				task_t unix_oob = {.n = api};
				run_tasks(t_unix_recv_oob, &unix_oob, 1);
				CHECK(unix_oob.result == 1,
					"%s(MSG_OOB) on AF_UNIX stream promptly preserves EOPNOTSUPP (errno=%d elapsed=%dms)",
					oob_api[api], unix_oob.err, unix_oob.n);
			}

			for (int api = 0; api < 6; api++) {
				task_t interrupted_read = {.n = api};
				run_tasks(t_read_interrupted, &interrupted_read, 1);
				CHECK(interrupted_read.result == 1,
					"signal interrupts blocking %s with expected EINTR/partial-result semantics (%s)",
					api == 0 ? "read" : api == 1 ? "recv(MSG_PEEK|MSG_WAITALL)"
						: api == 2 ? "partial recv(MSG_PEEK|MSG_WAITALL)" : api == 3 ? "usleep"
						: api == 4 ? "recvfrom(MSG_PEEK|MSG_WAITALL)" : "recvmsg(MSG_PEEK|MSG_WAITALL)",
					interrupted_read.note);
			}

			const char *mixed_wait_api[] = { "poll", "select" };
			for (int api = 0; api < 2; api++) {
				task_t mixed_wait = {.n = api};
				run_tasks(t_priority_mixed_wait, &mixed_wait, 1);
				CHECK(mixed_wait.result == 1,
					"%s wakes for POLLPRI while also waiting for an unmapped fd event (%s)",
					mixed_wait_api[api], mixed_wait.note);
				task_t interrupted_wait = {.n = api};
				run_tasks(t_poll_select_interrupted, &interrupted_wait, 1);
				CHECK(interrupted_wait.result == 1,
					"signal interrupts blocking %s and returns EINTR (result=%ld %s)",
					mixed_wait_api[api], interrupted_wait.result, interrupted_wait.note);
			}

			const char *waitall_api[] = { "recvfrom", "recvmsg" };
			for (int api = 0; api < 2; api++) {
				task_t waitall = {.n = api};
				run_tasks(t_recv_api_waitall, &waitall, 1);
				CHECK(waitall.result == 1,
					"%s(MSG_WAITALL) accumulates stream data across partial arrivals (result=%ld %s)",
					waitall_api[api], waitall.result, waitall.note);
				task_t peek_waitall_api = {.n = api};
				run_tasks(t_recv_api_peek_waitall, &peek_waitall_api, 1);
				CHECK(peek_waitall_api.result == 1,
					"%s(MSG_PEEK|MSG_WAITALL) waits for the full stream prefix without consuming it (result=%ld %s)",
					waitall_api[api], peek_waitall_api.result, peek_waitall_api.note);
			}

			php_coro_hook_get_stats(&hs1);
			CHECK(hs1.yields > hs0.yields, "钩子确实让出了 (yields +%llu)", (unsigned long long) (hs1.yields - hs0.yields));

			memset(t, 0, sizeof(t)); for (int i = 0; i < 16; i++) t[i].n = 300;
			w = run_tasks(t_tcp_read, t, 16);
			okc = 0; for (int i = 0; i < 16; i++) okc += t[i].result == 1;
			CHECK(okc == 16 && w < 800, "read/write 版本：%d/16 成功，总 %.0fms", okc, w);

			memset(t, 0, sizeof(t)); for (int i = 0; i < 16; i++) t[i].n = 300;
			w = run_tasks(t_tcp_poll, t, 16);
			okc = 0; for (int i = 0; i < 16; i++) okc += t[i].result == 1;
			CHECK(okc == 16 && w < 800, "poll 版本：%d/16 成功，总 %.0fms", okc, w);

			memset(t, 0, sizeof(t)); for (int i = 0; i < 16; i++) t[i].n = 300;
			w = run_tasks(t_tcp_select, t, 16);
			okc = 0; for (int i = 0; i < 16; i++) okc += t[i].result == 1;
			CHECK(okc == 16 && w < 800, "select 版本：%d/16 成功，总 %.0fms", okc, w);

			task_t ready_sets = {0};
			run_tasks(t_select_counts_ready_sets, &ready_sets, 1);
			CHECK(ready_sets.result == 2 && ready_sets.n == 3,
				"select counts read and write readiness separately for one fd (result=%ld sets=0x%x)",
				ready_sets.result, ready_sets.n);
			task_t read_only_ready = {.n = 1};
			run_tasks(t_select_counts_ready_sets, &read_only_ready, 1);
			CHECK(read_only_ready.result == 1 && read_only_ready.n == 1,
				"select returns one when one read set is ready (result=%ld sets=0x%x)",
				read_only_ready.result, read_only_ready.n);

			task_t select_timeout = {0};
			run_tasks(t_select_timeout_updates_timeval, &select_timeout, 1);
			CHECK(select_timeout.result == 0 && select_timeout.n == 0
				&& select_timeout.t1 - select_timeout.t0 >= 75,
				"select timeout returns zero and updates timeval to remaining time (result=%ld remaining=%dus elapsed=%.0fms)",
				select_timeout.result, select_timeout.n, select_timeout.t1 - select_timeout.t0);

			task_t huge_poll = {0};
			run_tasks(t_poll_huge_nfds, &huge_poll, 1);
			CHECK(huge_poll.result == 0 && huge_poll.n < 100,
				"poll with an absurd nfds defers to the kernel without overflowing wait storage (%s)", huge_poll.note);

			task_t bad_fd_select = {0};
			run_tasks(t_select_bad_fd_preserves_args, &bad_fd_select, 1);
			CHECK(bad_fd_select.result == 1,
				"select EBADF leaves timeval and fd_sets untouched like libc (%s)", bad_fd_select.note);

			task_t invalid_select = {0};
			run_tasks(t_select_invalid_timeval, &invalid_select, 1);
			CHECK(invalid_select.result == 0 && invalid_select.err == 0
				&& invalid_select.n >= 900 && invalid_select.n < 1600,
				"select normalizes tv_usec >= 1000000 into a 1s timeout like glibc (%s)", invalid_select.note);

			task_t canceled_select = {0};
			run_tasks(t_select_cooperative_cancel, &canceled_select, 1);
			CHECK(canceled_select.result == 1,
				"cooperative cancellation interrupts a blocking select wait (%s)", canceled_select.note);

			int predup_sv[2] = {-1, -1};
			int predup_alias = -1;
			bool predup_ready = socketpair(AF_UNIX, SOCK_STREAM, 0, predup_sv) == 0;
			if (predup_ready) {
				predup_alias = dup(predup_sv[0]);
				predup_ready = predup_alias >= 0 && write(predup_sv[1], "a", 1) == 1;
			}
			if (predup_ready) {
				g_predup_original_fd = predup_sv[0];
				g_predup_alias_fd = predup_alias;
				g_predup_write_fd = predup_sv[1];
				task_t predup_alias_read = {0};
				run_tasks(t_dup_alias_before_first_coroutine, &predup_alias_read, 1);
				CHECK(predup_alias_read.result == 1,
					"dup made before first coroutine read retains blocking semantics (%ld elapsed=%dms)",
					predup_alias_read.result, predup_alias_read.n);
				close(predup_alias);
				close(predup_sv[0]);
				close(predup_sv[1]);
				g_predup_original_fd = g_predup_alias_fd = g_predup_write_fd = -1;
			} else {
				CHECK(false, "prepare duplicate before first coroutine read");
				if (predup_alias >= 0) close(predup_alias);
				if (predup_sv[0] >= 0) close(predup_sv[0]);
				if (predup_sv[1] >= 0) close(predup_sv[1]);
			}

			int stale_original = socket(AF_UNIX, SOCK_STREAM, 0);
			int stale_alias = stale_original >= 0 ? dup(stale_original) : -1;
			bool stale_ready = stale_alias >= 0 && fcntl(stale_alias, F_SETFL, O_NONBLOCK) == 0;
			if (stale_ready) {
				g_stale_alias_fd = stale_alias;
				g_stale_reused_expect = stale_original;
				syscall(SYS_close, stale_original);
				stale_original = -1;
				task_t stale_alias_flags = {0};
				run_tasks(t_stale_pending_alias_reused_number, &stale_alias_flags, 1);
				CHECK(stale_alias_flags.result == 1,
					"socket reusing a closed dup source number does not inherit its alias (fd=%d result=%ld %s)",
					stale_alias_flags.n, stale_alias_flags.result, stale_alias_flags.note);
				g_stale_alias_fd = g_stale_reused_expect = -1;
			} else {
				CHECK(false, "prepare dup whose source is closed without the hook");
			}
			if (stale_alias >= 0) close(stale_alias);
			if (stale_original >= 0) close(stale_original);

			task_t dup_alias = {0};
			run_tasks(t_dup_alias_blocking_read, &dup_alias, 1);
			CHECK(dup_alias.result == 1,
				"dup alias retains blocking coroutine read semantics after original fd lazy registration (result=%ld)",
				dup_alias.result);
			for (int api = 0; api < 2; api++) {
				task_t dup_invalid = {.n = api};
				run_tasks(t_dup2_invalid_source_preserves_target, &dup_invalid, 1);
				CHECK(dup_invalid.result == 1,
					"failed %s with invalid source preserves registered target state and blocking semantics (%s)",
					api == 0 ? "dup2" : "dup3", dup_invalid.note);
			}

			task_t peek_waitall = {0};
			run_tasks(t_recv_peek_waitall, &peek_waitall, 1);
			CHECK(peek_waitall.result == 1,
				"MSG_PEEK|MSG_WAITALL waits for new bytes without duplicating the peeked prefix (result=%ld peek_elapsed=%dms)",
				peek_waitall.result, peek_waitall.n);

			task_t dgram_waitall = {0};
			run_tasks(t_recv_dgram_waitall_preserves_record, &dgram_waitall, 1);
			CHECK(dgram_waitall.result == 1,
				"MSG_WAITALL does not merge multiple datagram records (%s)", dgram_waitall.note);

			task_t waitall_timeout = {0};
			run_tasks(t_recv_waitall_timeout, &waitall_timeout, 1);
			CHECK(waitall_timeout.result == 1 && g_waitall_timeout_writer_task.result == 1,
				"MSG_WAITALL enforces one SO_RCVTIMEO deadline despite drip-fed bytes (recv=%ld elapsed=%dms)",
				waitall_timeout.result, waitall_timeout.n);
			close(g_waitall_timeout_read_fd);
			close(g_waitall_timeout_write_fd);
			g_waitall_timeout_read_fd = -1;
			g_waitall_timeout_write_fd = -1;

			for (int use_send = 0; use_send <= 1; use_send++) {
				task_t stream_timeout = {.n = use_send};
				run_tasks(t_stream_timeout_write, &stream_timeout, 1);
				CHECK(stream_timeout.result > 0 && stream_timeout.result < STREAM_TIMEOUT_PAYLOAD_SIZE
					&& stream_timeout.n >= 100 && stream_timeout.n < 200
					&& g_stream_timeout_reader_task.result > 0,
					"%s partial stream write shares one SO_SNDTIMEO deadline (written=%ld elapsed=%dms drained=%ld)",
					use_send ? "send" : "write", stream_timeout.result, stream_timeout.n,
					g_stream_timeout_reader_task.result);
				close(g_stream_timeout_read_fd);
				close(g_stream_timeout_write_fd);
				g_stream_timeout_read_fd = -1;
				g_stream_timeout_write_fd = -1;
			}

			const char *full_write_api[] = { "writev", "sendto", "sendmsg", "sendmsg+SCM_RIGHTS" };
			for (int api = 0; api < FULL_WRITE_API_COUNT; api++) {
				task_t full_write = {.n = api};
				run_tasks(t_full_write, &full_write, 1);
				for (int guard = 0; guard < 100 && g_full_write_reader_task[api].t1 == 0; guard++) {
					usleep(5000);
				}
				CHECK(full_write.result == FULL_WRITE_PAYLOAD_SIZE
					&& g_full_write_reader_task[api].result >= FULL_WRITE_PAYLOAD_SIZE
					&& (api != 3 || g_full_write_cmsg_count[api] == 1),
					"%s blocking stream write must write all bytes (written=%ld drained=%ld cmsg=%d)",
					full_write_api[api], full_write.result, g_full_write_reader_task[api].result,
					g_full_write_cmsg_count[api]);
				close(g_full_write_read_fd[api]);
				close(g_full_write_write_fd[api]);
				g_full_write_read_fd[api] = -1;
				g_full_write_write_fd[api] = -1;
			}
		}

		printf("== 3. 超时、错误与语义细节 ==\n");
		{
			task_t t[6] = {0};
			for (int i = 0; i < 6; i++) t[i].n = 100;
			double w = run_tasks(t_poll_timeout, t, 6);
			int okc = 0; for (int i = 0; i < 6; i++) okc += t[i].result == 0;
			CHECK(okc == 6 && w < 250 && t[0].t1 - t[0].t0 >= 98, "poll 超时返回 0，不提前不拖延：%d/6，总 %.0fms，单个 %.0fms", okc, w, t[0].t1 - t[0].t0);

			memset(t, 0, sizeof(t)); for (int i = 0; i < 6; i++) t[i].n = 100;
			w = run_tasks(t_poll_nothing, t, 6);
			CHECK(w < 250 && t[0].t1 - t[0].t0 >= 98, "poll(NULL,0,ms) 当 sleep：总 %.0fms", w);

			task_t negative_poll = {.n = 80};
			run_tasks(t_poll_negative_fds, &negative_poll, 1);
			CHECK(negative_poll.result == 0 && negative_poll.err == 0
				&& negative_poll.n >= 75 && negative_poll.id <= 2,
				"poll with only negative fds sleeps to timeout without timer churn (result=%ld revents=%d elapsed=%dms timers=%d)",
				negative_poll.result, negative_poll.err, negative_poll.n, negative_poll.id);

			task_t output_only_events = {.n = 80};
			run_tasks(t_poll_output_only_events, &output_only_events, 1);
			CHECK(output_only_events.result == 0 && output_only_events.err == 0
				&& output_only_events.n >= 75 && output_only_events.id <= 2,
				"poll ignores POLLERR/POLLHUP/POLLNVAL in input events without 1ms timer polling (result=%ld revents=%d elapsed=%dms timers=%d)",
				output_only_events.result, output_only_events.err, output_only_events.n, output_only_events.id);

			task_t unmapped_poll = {0};
			run_tasks(t_poll_unmapped_event_yields, &unmapped_poll, 1);
			CHECK(unmapped_poll.result == 1 && g_poll_unmapped_peer_task.result == 1
				&& g_poll_unmapped_peer_time > 0
				&& g_poll_unmapped_peer_time - unmapped_poll.t0 < 100,
				"poll with only POLLPRI times out while another coroutine runs promptly (result=%ld peer_result=%ld wait=%dms peer=%.0fms)",
				unmapped_poll.result, g_poll_unmapped_peer_task.result, unmapped_poll.n,
				g_poll_unmapped_peer_time - unmapped_poll.t0);

			memset(t, 0, sizeof(t));
			run_tasks(t_connect_refused, t, 3);
			CHECK(t[0].result == 1 && t[1].result == 1, "连接被拒绝返回 ECONNREFUSED（errno=%d）", t[0].err);

			task_t unix_connect = {0};
			run_tasks(t_connect_unix_backlog_full, &unix_connect, 1);
			CHECK(unix_connect.result == 1,
				"blocking AF_UNIX connect retries queue-full EAGAIN cooperatively (result=%ld errno=%d wait=%dms accepted=%d)",
				unix_connect.result, unix_connect.err, unix_connect.n, g_unix_connect_accept_task.n);

			task_t canceled_tcp_connect = {0};
			run_tasks(t_tcp_connect_cooperative_cancel, &canceled_tcp_connect, 1);
			CHECK(canceled_tcp_connect.result == 1,
				"cooperative cancellation interrupts pending TCP connect (%s)", canceled_tcp_connect.note);

			memset(t, 0, sizeof(t)); for (int i = 0; i < 4; i++) t[i].n = 120;
			w = run_tasks(t_rcvtimeo, t, 4);
			okc = 0; for (int i = 0; i < 4; i++) okc += t[i].result == 1;
			CHECK(okc == 4 && w < 300 && t[0].t1 - t[0].t0 >= 118, "SO_RCVTIMEO 被兑现：recv 在 120ms 后 EAGAIN（%d/4，单个 %.0fms，总 %.0fms）", okc, t[0].t1 - t[0].t0, w);

			memset(t, 0, sizeof(t)); for (int i = 0; i < 4; i++) t[i].n = 120;
			w = run_tasks(t_rcvtimeo_after, t, 4);
			okc = 0; for (int i = 0; i < 4; i++) okc += t[i].result == 1;
			CHECK(okc == 4 && w < 350, "fd 登记之后再设 SO_RCVTIMEO 也被兑现：%d/4，单个 %.0fms (%s)", okc, t[0].t1 - t[0].t0, t[0].note);

			int alias_timeout_sv[2] = {-1, -1};
			int alias_timeout_alias = -1;
			bool alias_timeout_ready = socketpair(AF_UNIX, SOCK_STREAM, 0, alias_timeout_sv) == 0;
			struct timeval old_alias_timeout = { .tv_sec = 0, .tv_usec = 60000 };
			if (alias_timeout_ready) {
				alias_timeout_ready = setsockopt(alias_timeout_sv[0], SOL_SOCKET, SO_RCVTIMEO,
					&old_alias_timeout, sizeof(old_alias_timeout)) == 0
					&& write(alias_timeout_sv[1], "w", 1) == 1;
			}
			if (alias_timeout_ready) {
				alias_timeout_alias = dup(alias_timeout_sv[0]);
				alias_timeout_ready = alias_timeout_alias >= 0;
			}
			CHECK(alias_timeout_ready, "prepare a pending dup alias with an existing receive timeout");
			if (alias_timeout_ready) {
				g_pending_timeout_orig_fd = alias_timeout_sv[0];
				g_pending_timeout_alias_fd = alias_timeout_alias;
				g_pending_timeout_peer_fd = alias_timeout_sv[1];
				task_t alias_timeout = {0};
				run_tasks(t_pending_alias_timeout_update, &alias_timeout, 1);
				CHECK(alias_timeout.result == 1,
					"setsockopt through pending dup alias updates registered socket timeout (%s)", alias_timeout.note);
				close(alias_timeout_alias);
			}
			if (alias_timeout_sv[0] >= 0) close(alias_timeout_sv[0]);
			if (alias_timeout_sv[1] >= 0) close(alias_timeout_sv[1]);
			g_pending_timeout_orig_fd = g_pending_timeout_alias_fd = g_pending_timeout_peer_fd = -1;

			/* 清除超时：另一个协程 120ms 后才写，读者不应在 30ms 时就 EAGAIN */
			{
				static task_t rd2, wr2;
				static job_t jr2, jw2;
				memset(&rd2, 0, sizeof(rd2)); memset(&wr2, 0, sizeof(wr2));
				g_clr_fd = -1;
				jr2 = (job_t) { t_rcvtimeo_clear, &rd2 }; jw2 = (job_t) { t_rcvtimeo_clear_writer, &wr2 };
				php_coro_spawn(job_main, &jr2); php_coro_spawn(job_main, &jw2);
				double w2 = now_ms(); php_coro_run(); w2 = now_ms() - w2;
				CHECK(rd2.result == 1 && wr2.result == 1, "清除 SO_RCVTIMEO 后 recv 一直等到数据：%s，总 %.0fms", rd2.note, w2);
			}

			/* 写侧超时 + 写循环中 fd 表扩容（h 可能悬空）：三个协程交替，验证写者不会读到已释放的表 */
			{
				static task_t pre3, wr3, gp3, rd3;
				static job_t jp3, jw3, jg3, jr3;
				memset(&pre3, 0, sizeof(pre3)); memset(&wr3, 0, sizeof(wr3));
				memset(&gp3, 0, sizeof(gp3)); memset(&rd3, 0, sizeof(rd3));
				g_fill_go = 0;
				g_fill_fd = -1;
				/* 第一步：先备好 fd 并把表缩回 64 格（此时写者还没登记，谁也握不住旧表） */
				jp3 = (job_t) { t_grow_prefix, &pre3 };
				php_coro_spawn(job_main, &jp3);
				php_coro_run();
				CHECK(pre3.result == 1 && pre3.n == 64, "fd 表先缩回 %d 格，准备好 %d 个 fd 备用", pre3.n, g_grow_made);
				/* 第二、三步：写者登记自己的 fd（握住 64 格的表）；另一个协程把表推到 4096 格以上 */
				jw3 = (job_t) { t_sndtimeo, &wr3 }; jg3 = (job_t) { t_grow_table, &gp3 };
				jr3 = (job_t) { t_sndtimeo_reader, &rd3 };
				php_coro_spawn(job_main, &jw3); php_coro_spawn(job_main, &jg3); php_coro_spawn(job_main, &jr3);
				double w3 = now_ms(); php_coro_run(); w3 = now_ms() - w3;
				CHECK(wr3.result == 1, "SO_SNDTIMEO 被兑现：写不完时在 200ms 后 EAGAIN（%s）", wr3.note);
				CHECK(rd3.result == 1, "读者协程经钩子读到数据报（说明写者是真的写不进去，而不是没走钩子）");
				CHECK(gp3.result == 1, "写者握住 h 之后，另一个协程把 fd 表从 64 格扩到 %d 格，写者仍拿到正确的超时值", gp3.n);
			}

			memset(t, 0, sizeof(t));
			run_tasks(t_fcntl_virtual, t, 1);
			CHECK(t[0].result == 1, "fcntl 虚拟化：F_GETFL 隐藏 O_NONBLOCK，程序自己设置后生效 (%s)", t[0].note);

			memset(t, 0, sizeof(t));
			run_tasks(t_ioctl_fionbio, t, 1);
			CHECK(t[0].result == 1, "ioctl(FIONBIO) 虚拟化");

			memset(t, 0, sizeof(t));
			run_tasks(t_ioctl_fionbio_bad_pointer, t, 1);
			CHECK(t[0].result == 1,
				"ioctl(FIONBIO) lets the kernel return EFAULT for an invalid user pointer (%s)", t[0].note);

			const char *no_register_api[] = { "read", "readv", "writev", "readv(-1)", "writev(-1)", "writev(NULL,1)" };
			for (int api = 0; api < 6; api++) {
				task_t no_register = {.n = api};
				run_tasks(t_zero_read_no_register, &no_register, 1);
				CHECK(no_register.result == 1,
					"%s preserves libc result without registering fd or changing socket flags (%s)",
					no_register_api[api], no_register.note);
			}

			task_t null_iov_sendmsg = {0};
			run_tasks(t_sendmsg_null_iov, &null_iov_sendmsg, 1);
			CHECK(null_iov_sendmsg.result == 1,
				"sendmsg with a NULL iovec returns EFAULT instead of crashing (%s)", null_iov_sendmsg.note);

			task_t null_msg_recvmsg = {0};
			run_tasks(t_recvmsg_null_msg, &null_msg_recvmsg, 1);
			CHECK(null_msg_recvmsg.result == 1,
				"recvmsg with a NULL msghdr returns EFAULT in WAITALL/PEEK/OOB paths (%s)", null_msg_recvmsg.note);

			task_t over_limit_recvmsg = {0};
			run_tasks(t_recvmsg_iov_over_limit, &over_limit_recvmsg, 1);
			CHECK(over_limit_recvmsg.result == 1,
				"recvmsg WAITALL rejects msg_iovlen above IOV_MAX with the kernel error (%s)", over_limit_recvmsg.note);

			task_t invalid_close = {0};
			run_tasks(t_close_invalid_fd, &invalid_close, 1);
			CHECK(invalid_close.result == 1,
				"close of an invalid fd keeps EBADF without coroutine state cleanup (%s)", invalid_close.note);

			task_t hooks_off_dup = {0};
			run_tasks(t_dup_hooks_off, &hooks_off_dup, 1);
			CHECK(hooks_off_dup.result == 1,
				"dup with hooks disabled stays a plain pass-through without O_NONBLOCK (%s)", hooks_off_dup.note);

			task_t hooks_off_registered_dup = {0};
			run_tasks(t_dup_hooks_off_registered, &hooks_off_registered_dup, 1);
			CHECK(hooks_off_registered_dup.result == 1,
				"dup of an already registered fd stays unregistered while hooks are off (%s)", hooks_off_registered_dup.note);

			task_t hooks_off_registered_close = {0};
			run_tasks(t_close_hooks_off_registered, &hooks_off_registered_close, 1);
			CHECK(hooks_off_registered_close.result == 1,
				"closing a registered fd with hooks off retires its table entry (%s)", hooks_off_registered_close.note);

			task_t hooks_off_dup3_bad_flags = {0};
			run_tasks(t_dup3_hooks_off_invalid_flags, &hooks_off_dup3_bad_flags, 1);
			CHECK(hooks_off_dup3_bad_flags.result == 1,
				"dup3 with invalid flags and hooks off leaves the registered target intact (%s)", hooks_off_dup3_bad_flags.note);

			for (int api = 0; api < 2; api++) {
				task_t hooks_off_dup2 = {.n = api};
				run_tasks(t_dup2_hooks_off_registered, &hooks_off_dup2, 1);
				CHECK(hooks_off_dup2.result == 1,
					"%s over a registered target with hooks off keeps fd state consistent (%s)",
					api == 0 ? "dup2" : "dup3", hooks_off_dup2.note);
			}

			for (int api = 0; api < 2; api++) {
				task_t too_many_iov = {.n = api};
				run_tasks(t_iovcnt_over_limit_no_register, &too_many_iov, 1);
				CHECK(too_many_iov.result == 1,
					"%s with iovcnt above _SC_IOV_MAX fails before fd registration or O_NONBLOCK mutation (%s)",
					api == 0 ? "readv" : "writev", too_many_iov.note);
			}

			for (int api = 0; api < 2; api++) {
				task_t zero_dgram = {.n = api};
				run_tasks(t_zero_dgram_blocking_write, &zero_dgram, 1);
				CHECK(zero_dgram.result == 1,
					"zero-length %s on a full datagram socket yields until queue space is available (%s)",
					api == 0 ? "send" : "write", zero_dgram.note);
			}

			memset(t, 0, sizeof(t));
			run_tasks(t_ioctl_cloexec_noarg, t, 1);
			CHECK(t[0].result == 1, "no-argument ioctl(FIOCLEX/FIONCLEX) toggles FD_CLOEXEC (%s)", t[0].note);

			memset(t, 0, sizeof(t));
			run_tasks(t_regular_file, t, 2);
			CHECK(t[0].result == 1 && t[1].result == 1, "普通文件不登记，读写原样");
		}

		printf("== 4. 协程之间经 pipe 通信、close 唤醒、大块写 ==\n");
		{
			int saved_stdin = dup(STDIN_FILENO);
			int lowfd_sv[2] = {-1, -1};
			bool lowfd_ready = saved_stdin >= 0 && socketpair(AF_UNIX, SOCK_STREAM, 0, lowfd_sv) == 0;
			if (lowfd_ready) {
				lowfd_ready = dup2(lowfd_sv[0], STDIN_FILENO) == STDIN_FILENO;
				close(lowfd_sv[0]);
				lowfd_sv[0] = -1;
			}
			task_t lowfd_reader = {0}, lowfd_marker = {0};
			void *writer_result = NULL;
			bool writer_started = false;
			if (lowfd_ready) {
				pthread_t writer;
				g_lowfd_peer = lowfd_sv[1];
				g_lowfd_start = now_ms();
				writer_started = pthread_create(&writer, NULL, t_lowfd_delayed_writer, NULL) == 0;
				if (writer_started) {
					static job_t lowfd_reader_job, lowfd_marker_job;
					lowfd_reader_job = (job_t) { t_lowfd_stdin_reader, &lowfd_reader };
					lowfd_marker_job = (job_t) { t_lowfd_scheduler_marker, &lowfd_marker };
					php_coro_spawn(job_main, &lowfd_reader_job);
					php_coro_spawn(job_main, &lowfd_marker_job);
					php_coro_run();
					pthread_join(writer, &writer_result);
				}
			}
			if (saved_stdin >= 0) {
				dup2(saved_stdin, STDIN_FILENO);
				close(saved_stdin);
			}
			if (lowfd_sv[0] >= 0) close(lowfd_sv[0]);
			if (lowfd_sv[1] >= 0) close(lowfd_sv[1]);
			g_lowfd_peer = -1;
			CHECK(lowfd_ready && writer_started && (intptr_t) writer_result == 1
				&& lowfd_reader.result == 1 && lowfd_marker.result == 1
				&& lowfd_marker.t0 - g_lowfd_start < 120
				&& lowfd_reader.t1 - g_lowfd_start >= 180,
				"blocking read from pollable fd 0 yields to another coroutine (marker=%.0fms read=%.0fms result=%d errno=%d)",
				lowfd_marker.t0 - g_lowfd_start, lowfd_reader.t1 - g_lowfd_start,
				lowfd_reader.result, lowfd_reader.err);

			pipe(g_pp);
			task_t t[2] = {0};
			static job_t j1, j2;
			j1 = (job_t) { t_pipe_reader, &t[0] }; j2 = (job_t) { t_pipe_writer, &t[1] };
			php_coro_spawn(job_main, &j1); php_coro_spawn(job_main, &j2);
			double w = now_ms(); php_coro_run(); w = now_ms() - w;
			CHECK(t[0].result == 1 && t[1].result == 1, "一个协程读 pipe 被另一个协程的写唤醒 (%.0fms)", w);
			close(g_pp[0]); close(g_pp[1]);

			/* 关闭写端 → 读端 EOF */
			pipe(g_cw);
			task_t cw[2] = {0};
			static job_t jc1, jc2;
			jc1 = (job_t) { t_cw_reader, &cw[0] }; jc2 = (job_t) { t_cw_closer, &cw[1] };
			php_coro_spawn(job_main, &jc1); php_coro_spawn(job_main, &jc2);
			w = now_ms(); php_coro_run(); w = now_ms() - w;
			CHECK(cw[0].result == 1 && cw[1].result == 1 && w < 300, "关闭写端：等待读的协程收到 EOF (%.0fms)", w);
			close(g_cw[0]);

			/* 等待者所在的 fd 被别的协程 close → EBADF，而不是永远睡下去 */
			socketpair(AF_UNIX, SOCK_STREAM, 0, g_cs);
			task_t cs[2] = {0};
			static job_t jd1, jd2;
			jd1 = (job_t) { t_cs_reader, &cs[0] }; jd2 = (job_t) { t_cs_closer, &cs[1] };
			php_coro_spawn(job_main, &jd1); php_coro_spawn(job_main, &jd2);
			w = now_ms(); php_coro_run(); w = now_ms() - w;
			CHECK(cs[0].result == 1 && cs[1].result == 1 && w < 300, "fd 被另一个协程 close：等待者得到 EBADF 而不是永久挂起 (errno=%d, %.0fms)", cs[0].err, w);
			close(g_cs[1]);

			/* 大块写：写协程要写 512KB，读协程隔一会儿慢慢读 */
			pipe(g_pp);
			fcntl(g_pp[1], F_SETPIPE_SZ, 65536);
			task_t bw = {0}, br = {0}, mf = {0};
			static job_t j5, j6, j7;
			j5 = (job_t) { t_big_writer, &bw }; j6 = (job_t) { t_big_reader, &br }; j7 = (job_t) { t_many_fds, &mf };
			php_coro_spawn(job_main, &j5); php_coro_spawn(job_main, &j6); php_coro_spawn(job_main, &j7);
			w = now_ms(); php_coro_run(); w = now_ms() - w;
			CHECK(bw.result == 1 && br.result == 1, "write 写够 %zu 字节才返回（写了 %d，读了 %d，%.0fms）", g_big, bw.n, br.n, w);
			CHECK(mf.result == 1, "写协程让出期间另一个协程登记了 %d 个新 fd（fd 表扩容），写仍然正确完成", mf.n);
			close(g_pp[0]); close(g_pp[1]);
		}

		printf("== 5. 锁与子进程：flock、waitpid ==\n");
		{
			int fd = mkstemp(g_lockpath);
			close(fd);
			task_t t[4] = {0};
			for (int i = 0; i < 4; i++) t[i].n = 100;
			php_coro_hook_get_stats(&hs0);
			double w = run_tasks(t_flock, t, 4);
			php_coro_hook_get_stats(&hs1);
			int okc = 0; for (int i = 0; i < 4; i++) okc += t[i].result == 1;
			CHECK(okc == 4, "4 个协程各自 open 同一文件并 flock(LOCK_EX)：全部完成，没有死锁 (%d/4)", okc);
			CHECK(w >= 380 && w < 3000, "锁是串行的：总 %.0fms（4 × 100ms 持锁，以实际串行为准）", w);
			CHECK(hs1.flock_polls > hs0.flock_polls, "flock 走了轮询让出 (+%llu)", (unsigned long long) (hs1.flock_polls - hs0.flock_polls));

			task_t interrupted_flock = {0};
			run_tasks(t_flock_interrupted, &interrupted_flock, 1);
			CHECK(interrupted_flock.result == 1,
				"SIGUSR1 interrupts blocking flock and returns EINTR before unlock (%s)",
				interrupted_flock.note);

#if defined(F_OFD_SETLK) && defined(F_OFD_SETLKW)
			g_ofd_lock_ready = 0;
			g_ofd_lock_error = 0;
			g_ofd_marker_time = 0;
			pthread_t locker;
			int thread_result = pthread_create(&locker, NULL, t_ofd_external_locker, NULL);
			if (thread_result == 0) {
				double ready_deadline = now_ms() + 1000;
				while (!__atomic_load_n(&g_ofd_lock_ready, __ATOMIC_ACQUIRE)
					&& now_ms() < ready_deadline) usleep(1000);
				bool ofd_lock_ready = __atomic_load_n(&g_ofd_lock_ready, __ATOMIC_ACQUIRE) != 0;
				task_t ofd = {0};
				if (ofd_lock_ready && !g_ofd_lock_error) {
					run_tasks(t_ofd_blocking_wait, &ofd, 1);
				}
				pthread_join(locker, NULL);
				CHECK(ofd_lock_ready && !g_ofd_lock_error && ofd.result == 1,
					"F_OFD_SETLKW yields while waiting for another open description (result=%ld wait=%dms marker=%.0fms error=%d)",
					ofd.result, ofd.n, g_ofd_marker_time - ofd.t0, g_ofd_lock_error);

				g_ofd_lock_ready = 0;
				g_ofd_lock_error = 0;
				thread_result = pthread_create(&locker, NULL, t_ofd_external_locker, NULL);
				if (thread_result == 0) {
					ready_deadline = now_ms() + 1000;
					while (!__atomic_load_n(&g_ofd_lock_ready, __ATOMIC_ACQUIRE)
						&& now_ms() < ready_deadline) usleep(1000);
					ofd_lock_ready = __atomic_load_n(&g_ofd_lock_ready, __ATOMIC_ACQUIRE) != 0;
					task_t canceled_ofd = {0};
					if (ofd_lock_ready && !g_ofd_lock_error) {
						run_tasks(t_ofd_cancel_wait, &canceled_ofd, 1);
					}
					pthread_join(locker, NULL);
					CHECK(ofd_lock_ready && !g_ofd_lock_error && canceled_ofd.result == 1,
						"F_OFD_SETLKW polling observes request cancel and returns ECANCELED before unlock (%s)",
						canceled_ofd.note);

					g_ofd_lock_ready = 0;
					g_ofd_lock_error = 0;
					thread_result = pthread_create(&locker, NULL, t_ofd_external_locker, NULL);
					if (thread_result == 0) {
						ready_deadline = now_ms() + 1000;
						while (!__atomic_load_n(&g_ofd_lock_ready, __ATOMIC_ACQUIRE)
							&& now_ms() < ready_deadline) usleep(1000);
						ofd_lock_ready = __atomic_load_n(&g_ofd_lock_ready, __ATOMIC_ACQUIRE) != 0;
						task_t interrupted_ofd = {0};
						if (ofd_lock_ready && !g_ofd_lock_error) {
							run_tasks(t_ofd_signal_wait, &interrupted_ofd, 1);
						}
						pthread_join(locker, NULL);
						CHECK(ofd_lock_ready && !g_ofd_lock_error && interrupted_ofd.result == 1,
							"SIGUSR1 interrupts F_OFD_SETLKW polling with EINTR before unlock (%s)",
							interrupted_ofd.note);
					} else {
						CHECK(false, "start OFD signal lock holder (pthread error=%d)", thread_result);
					}
				} else {
					CHECK(false, "start OFD cancellation lock holder (pthread error=%d)", thread_result);
				}
			} else {
				CHECK(false, "start OFD lock holder thread (pthread error=%d)", thread_result);
			}
#endif
			unlink(g_lockpath);

			task_t p[6] = {0};
			for (int i = 0; i < 6; i++) p[i].n = 200;
			w = run_tasks(t_waitpid, p, 6);
			okc = 0; for (int i = 0; i < 6; i++) okc += p[i].result == 1;
			CHECK(okc == 6 && w < 700, "6 个协程各 fork 一个睡 200ms 的子进程并 waitpid：%d/6，总 %.0fms（串行 1200ms）", okc, w);

			task_t interrupted_wait = {0};
			run_tasks(t_waitpid_interrupted, &interrupted_wait, 1);
			CHECK(interrupted_wait.result == 1,
				"SIGUSR1 interrupts blocking waitpid and returns EINTR before child exits (%s)",
				interrupted_wait.note);
		}

		printf("== 6. PHP 代码，零改动：同一批脚本在协程里并发 ==\n");
		{
			struct { const char *name; const char *code; int n; double max_wall; double serial; } cases[] = {
				{ "sleep+usleep", PHP_SLEEP, 6, 2000, 6 * 1100 },
				{ "curl_exec", PHP_CURL, 8, 900, 8 * 300 },
				{ "file_get_contents(http)", PHP_FGC, 8, 900, 8 * 300 },
				{ "fsockopen+fread", PHP_FSOCK, 8, 900, 8 * 300 },
				{ "stream_select", PHP_STREAM_SELECT, 8, 900, 8 * 300 },
				{ "一个请求内串行 3 次 IO", PHP_MULTI, 8, 900, 8 * 300 },
				{ "proc_open+管道+proc_close", PHP_PROC, 4, 700, 4 * 300 },
				{ "读写普通文件", PHP_FILE, 4, 3000, 0 },
				{ "gethostbyname(localhost)", PHP_GETHOSTBYNAME, 4, 3000, 0 },
				{ "gethostbyaddr(127.0.0.1)", PHP_GETHOSTBYADDR, 4, 3000, 0 },
				{ "dns_get_record(localhost)", PHP_DNS_GET_RECORD, 4, 5000, 0 },
			};
			for (size_t c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
				preq_t r[8];
				for (int i = 0; i < cases[c].n; i++) { char id[8]; snprintf(id, sizeof(id), "R%d", i); init_preq(&r[i], id, cases[c].code); }
				php_coro_hook_get_stats(&hs0);
				double w = run_preqs(r, cases[c].n);
				php_coro_hook_get_stats(&hs1);
				bool ok = all_result(r, cases[c].n, "ok");
				CHECK(ok, "[%s] %d 个请求结果都正确 (首个: %s)", cases[c].name, cases[c].n, r[0].result);
				if (cases[c].serial > 0) {
					CHECK(w < cases[c].max_wall, "[%s] 总 %.0fms < %.0fms（串行约 %.0fms；让出 +%llu 次）", cases[c].name, w, cases[c].max_wall, cases[c].serial, (unsigned long long) (hs1.yields - hs0.yields));
				}
			}

			preq_t stream_cancel;
			init_preq(&stream_cancel, "SC", PHP_STREAM_CANCEL_READ);
			stream_cancel.cancel_after_ms = 60;
			run_preqs(&stream_cancel, 1);
			CHECK(stream_cancel.ok && !strcmp(stream_cancel.result, "cancel-error")
				&& stream_cancel.t1 - stream_cancel.t0 < 300,
				"socket stream fread preserves cooperative ECANCELED instead of returning empty data (%s, %.0fms)",
				stream_cancel.result, stream_cancel.t1 - stream_cancel.t0);

			preq_t stream_get_contents_cancel;
			init_preq(&stream_get_contents_cancel, "SGC", PHP_STREAM_GET_CONTENTS_CANCEL);
			stream_get_contents_cancel.cancel_after_ms = 60;
			run_preqs(&stream_get_contents_cancel, 1);
			CHECK(stream_get_contents_cancel.ok && !strcmp(stream_get_contents_cancel.result, "cancel-error")
				&& stream_get_contents_cancel.t1 - stream_get_contents_cancel.t0 < 300,
				"stream_get_contents preserves cooperative ECANCELED instead of returning empty string (%s, %.0fms)",
				stream_get_contents_cancel.result, stream_get_contents_cancel.t1 - stream_get_contents_cancel.t0);

			preq_t stream_write_cancel;
			init_preq(&stream_write_cancel, "SWC", PHP_STREAM_WRITE_CANCEL);
			stream_write_cancel.cancel_after_ms = 60;
			run_preqs(&stream_write_cancel, 1);
			CHECK(stream_write_cancel.ok && !strcmp(stream_write_cancel.result, "cancel-error")
				&& stream_write_cancel.t1 - stream_write_cancel.t0 < 300,
				"blocking stream write preserves cooperative ECANCELED without an I/O warning (%s, %.0fms)",
				stream_write_cancel.result, stream_write_cancel.t1 - stream_write_cancel.t0);

			preq_t openssl_tls_cancel;
			init_preq(&openssl_tls_cancel, "OTC", PHP_OPENSSL_TLS_READ_CANCEL);
			openssl_tls_cancel.cancel_after_ms = 500;
			run_preqs(&openssl_tls_cancel, 1);
			CHECK(openssl_tls_cancel.ok && (!strcmp(openssl_tls_cancel.result, "cancel-error")
				|| !strcmp(openssl_tls_cancel.result, "skip-no-openssl"))
				&& openssl_tls_cancel.t1 - openssl_tls_cancel.t0 < 1200,
				"OpenSSL TLS stream propagates cooperative cancellation from a blocked read (%s, %.0fms)",
				openssl_tls_cancel.result, openssl_tls_cancel.t1 - openssl_tls_cancel.t0);

			preq_t file_get_contents_cancel;
			init_preq(&file_get_contents_cancel, "FGC", PHP_FILE_GET_CONTENTS_CANCEL);
			file_get_contents_cancel.cancel_after_ms = 60;
			run_preqs(&file_get_contents_cancel, 1);
			CHECK(file_get_contents_cancel.ok && !strcmp(file_get_contents_cancel.result, "cancel-error")
				&& file_get_contents_cancel.t1 - file_get_contents_cancel.t0 < 300,
				"file_get_contents propagates cooperative ECANCELED instead of returning empty string (%s, %.0fms)",
				file_get_contents_cancel.result, file_get_contents_cancel.t1 - file_get_contents_cancel.t0);

			preq_t dom_html_document_cancel;
			init_preq(&dom_html_document_cancel, "DHC", PHP_DOM_HTML_DOCUMENT_CANCEL);
			dom_html_document_cancel.cancel_after_ms = 60;
			run_preqs(&dom_html_document_cancel, 1);
			CHECK(dom_html_document_cancel.ok
				&& (!strcmp(dom_html_document_cancel.result, "cancel-error")
					|| !strcmp(dom_html_document_cancel.result, "skip-no-dom"))
				&& dom_html_document_cancel.t1 - dom_html_document_cancel.t0 < 300,
				"HTMLDocument::createFromFile propagates stream cancellation instead of returning a partial document (%s, %.0fms)",
				dom_html_document_cancel.result, dom_html_document_cancel.t1 - dom_html_document_cancel.t0);

			preq_t soap_http_body_cancel;
			init_preq(&soap_http_body_cancel, "SHB", PHP_SOAP_HTTP_BODY_CANCEL);
			soap_http_body_cancel.cancel_after_ms = 60;
			run_preqs(&soap_http_body_cancel, 1);
			CHECK(soap_http_body_cancel.ok && (!strcmp(soap_http_body_cancel.result, "cancel-error")
				|| !strcmp(soap_http_body_cancel.result, "skip-no-soap"))
				&& soap_http_body_cancel.t1 - soap_http_body_cancel.t0 < 300,
				"SoapClient rejects a Content-Length body truncated by cooperative cancellation (%s, %.0fms)",
				soap_http_body_cancel.result, soap_http_body_cancel.t1 - soap_http_body_cancel.t0);

			preq_t soap_chunked_body_cancel;
			init_preq(&soap_chunked_body_cancel, "SCB", PHP_SOAP_CHUNKED_BODY_CANCEL);
			soap_chunked_body_cancel.cancel_after_ms = 60;
			run_preqs(&soap_chunked_body_cancel, 1);
			CHECK(soap_chunked_body_cancel.ok && (!strcmp(soap_chunked_body_cancel.result, "cancel-error")
				|| !strcmp(soap_chunked_body_cancel.result, "skip-no-soap"))
				&& soap_chunked_body_cancel.t1 - soap_chunked_body_cancel.t0 < 300,
				"SoapClient rejects a chunked body truncated by cooperative cancellation (%s, %.0fms)",
				soap_chunked_body_cancel.result, soap_chunked_body_cancel.t1 - soap_chunked_body_cancel.t0);

			preq_t hash_update_stream_cancel;
			init_preq(&hash_update_stream_cancel, "HUS", PHP_HASH_UPDATE_STREAM_CANCEL);
			hash_update_stream_cancel.cancel_after_ms = 60;
			run_preqs(&hash_update_stream_cancel, 1);
			CHECK(hash_update_stream_cancel.ok && !strcmp(hash_update_stream_cancel.result, "cancel-error")
				&& hash_update_stream_cancel.t1 - hash_update_stream_cancel.t0 < 300,
				"hash_update_stream reports cancellation instead of partial-byte success (%s, %.0fms)",
				hash_update_stream_cancel.result, hash_update_stream_cancel.t1 - hash_update_stream_cancel.t0);

			preq_t pdo_sqlite_lob_cancel;
			init_preq(&pdo_sqlite_lob_cancel, "PSL", PHP_PDO_SQLITE_LOB_CANCEL);
			pdo_sqlite_lob_cancel.cancel_after_ms = 60;
			run_preqs(&pdo_sqlite_lob_cancel, 1);
			CHECK(pdo_sqlite_lob_cancel.ok && (!strcmp(pdo_sqlite_lob_cancel.result, "cancel-error")
				|| !strcmp(pdo_sqlite_lob_cancel.result, "skip-no-sqlite"))
				&& pdo_sqlite_lob_cancel.t1 - pdo_sqlite_lob_cancel.t0 < 300,
				"PDO_SQLITE rejects cancelled LOB stream instead of inserting an empty BLOB (%s, %.0fms)",
				pdo_sqlite_lob_cancel.result, pdo_sqlite_lob_cancel.t1 - pdo_sqlite_lob_cancel.t0);

			preq_t sqlite3_blob_cancel;
			init_preq(&sqlite3_blob_cancel, "S3B", PHP_SQLITE3_BLOB_STREAM_CANCEL);
			sqlite3_blob_cancel.cancel_after_ms = 60;
			run_preqs(&sqlite3_blob_cancel, 1);
			CHECK(sqlite3_blob_cancel.ok && (!strcmp(sqlite3_blob_cancel.result, "cancel-error")
				|| !strcmp(sqlite3_blob_cancel.result, "skip-no-sqlite3"))
				&& sqlite3_blob_cancel.t1 - sqlite3_blob_cancel.t0 < 300,
				"SQLite3Stmt rejects cancelled BLOB stream instead of binding SQL NULL (%s, %.0fms)",
				sqlite3_blob_cancel.result, sqlite3_blob_cancel.t1 - sqlite3_blob_cancel.t0);

			const char *mysql_test_dsn = getenv("PHP_CORO_TEST_MYSQL_DSN");
			bool mysql_test_configured = mysql_test_dsn && *mysql_test_dsn;
			preq_t pdo_mysql_lob_cancel;
			init_preq(&pdo_mysql_lob_cancel, "PML", PHP_PDO_MYSQL_LOB_CANCEL);
			pdo_mysql_lob_cancel.cancel_after_ms = 1000;
			run_preqs(&pdo_mysql_lob_cancel, 1);
			CHECK(pdo_mysql_lob_cancel.ok && (!strcmp(pdo_mysql_lob_cancel.result, "cancel-error")
				|| (!mysql_test_configured && !strcmp(pdo_mysql_lob_cancel.result, "skip-no-mysql-dsn")))
				&& pdo_mysql_lob_cancel.t1 - pdo_mysql_lob_cancel.t0 < 2000,
				"PDO_MYSQL rejects cancelled LOB stream instead of binding empty data (%s, %.0fms)",
				pdo_mysql_lob_cancel.result, pdo_mysql_lob_cancel.t1 - pdo_mysql_lob_cancel.t0);

			preq_t pdo_emulated_lob_cancel;
			init_preq(&pdo_emulated_lob_cancel, "PEL", PHP_PDO_MYSQL_EMULATED_LOB_CANCEL);
			pdo_emulated_lob_cancel.cancel_after_ms = 1000;
			run_preqs(&pdo_emulated_lob_cancel, 1);
			CHECK(pdo_emulated_lob_cancel.ok && (!strcmp(pdo_emulated_lob_cancel.result, "cancel-error")
				|| (!mysql_test_configured && !strcmp(pdo_emulated_lob_cancel.result, "skip-no-mysql-dsn")))
				&& pdo_emulated_lob_cancel.t1 - pdo_emulated_lob_cancel.t0 < 2000,
				"PDO emulated prepares reject a cancelled LOB instead of quoting empty data (%s, %.0fms)",
				pdo_emulated_lob_cancel.result, pdo_emulated_lob_cancel.t1 - pdo_emulated_lob_cancel.t0);

			preq_t sockets_read[4];
			for (int i = 0; i < 4; i++) { char id[8]; snprintf(id, sizeof(id), "SK%d", i); init_preq(&sockets_read[i], id, PHP_SOCKETS_READ); }
			double sockets_wall = run_preqs(sockets_read, 4);
			int sockets_ok = 0, sockets_skip = 0;
			for (int i = 0; i < 4; i++) { sockets_ok += !strcmp(sockets_read[i].result, "ok"); sockets_skip += !strcmp(sockets_read[i].result, "skip-no-sockets"); }
			CHECK(sockets_skip == 4 || (sockets_ok == 4 && sockets_wall < 900),
				"4 个协程经 ext/sockets 阻塞读同一上游：%d/4，总 %.0fms（串行约 1200ms）%s",
				sockets_ok, sockets_wall, sockets_skip == 4 ? "（未启用 sockets 扩展，跳过）" : "");

			preq_t sockets_normal_read;
			init_preq(&sockets_normal_read, "SNR", PHP_SOCKETS_NORMAL_READ_NONBLOCK);
			run_preqs(&sockets_normal_read, 1);
			CHECK(sockets_normal_read.ok && (!strcmp(sockets_normal_read.result, "ok")
				|| !strcmp(sockets_normal_read.result, "skip-no-sockets")),
				"non-blocking PHP_NORMAL_READ returns without spinning (%s)", sockets_normal_read.result);

		preq_t copy_backpressure[2];
		for (int i = 0; i < 2; i++) { char id[8]; snprintf(id, sizeof(id), "CB%d", i); init_preq(&copy_backpressure[i], id, PHP_STREAM_COPY_BACKPRESSURE); }
		double copy_wall = run_preqs(copy_backpressure, 2);
		CHECK(copy_backpressure[0].ok && copy_backpressure[1].ok
			&& !strcmp(copy_backpressure[0].result, "ok") && !strcmp(copy_backpressure[1].result, "ok")
			&& copy_wall < 4200,
			"stream_copy_to_stream() waits for a blocked peer instead of returning a short count (2 x 32 MiB, 对端每 64 KiB 停 5ms): %s / %s, 总 %.0fms",
			copy_backpressure[0].result, copy_backpressure[1].result, copy_wall);

		preq_t curl_get_cancel;
		init_preq(&curl_get_cancel, "CGC", PHP_CURL_GET_CANCEL);
		curl_get_cancel.cancel_after_ms = 300;
		run_preqs(&curl_get_cancel, 1);
		CHECK(curl_get_cancel.ok && !strncmp(curl_get_cancel.result, "cancel-error:", 13)
			&& curl_get_cancel.t1 - curl_get_cancel.t0 < 1500,
			"curl_exec() waiting for a slow upstream is aborted by cooperative cancellation (%s, %.0fms)",
			curl_get_cancel.result, curl_get_cancel.t1 - curl_get_cancel.t0);

		preq_t fgc_cancel;
		init_preq(&fgc_cancel, "FGC5", "$p = (int)getenv('PHP_CORO_TEST_PORT'); $ok = @file_get_contents('http://127.0.0.1:' . $p . '/delay?ms=5000');"
			"$__r = ($ok === false) ? 'cancel-error' : 'bad:' . strlen($ok);");
		fgc_cancel.cancel_after_ms = 300;
		run_preqs(&fgc_cancel, 1);
		CHECK(fgc_cancel.ok && !strcmp(fgc_cancel.result, "cancel-error") && fgc_cancel.t1 - fgc_cancel.t0 < 1500,
			"file_get_contents(http) waiting for a slow upstream is aborted by cooperative cancellation (%s, %.0fms)",
			fgc_cancel.result, fgc_cancel.t1 - fgc_cancel.t0);

		preq_t curl_upload_cancel;
		init_preq(&curl_upload_cancel, "CUC", PHP_CURL_UPLOAD_CANCEL);
		curl_upload_cancel.cancel_after_ms = 300;
		run_preqs(&curl_upload_cancel, 1);
		CHECK(curl_upload_cancel.ok && !strncmp(curl_upload_cancel.result, "cancel-error:", 13)
			&& curl_upload_cancel.t1 - curl_upload_cancel.t0 < 1500,
			"CURLOPT_INFILE upload stalled by a non-reading peer is aborted by cooperative cancellation (%s, %.0fms)",
			curl_upload_cancel.result, curl_upload_cancel.t1 - curl_upload_cancel.t0);

			preq_t mysql_sleep[4];
			for (int i = 0; i < 4; i++) { char id[8]; snprintf(id, sizeof(id), "MY%d", i); init_preq(&mysql_sleep[i], id, PHP_PDO_MYSQL_SLEEP); }
			double mysql_wall = run_preqs(mysql_sleep, 4);
			int mysql_ok = 0, mysql_skipped = 0;
			for (int i = 0; i < 4; i++) {
				mysql_ok += !strcmp(mysql_sleep[i].result, "ok");
				mysql_skipped += !strncmp(mysql_sleep[i].result, "skip-", 5);
			}
			CHECK(mysql_skipped == 4 || (mysql_ok == 4 && mysql_wall < 900),
				"4 个协程并发执行 MySQL SLEEP 查询：%d/4，总 %.0fms（串行约 1200ms）%s",
				mysql_ok, mysql_wall, mysql_skipped == 4 ? "（未提供 PHP_CORO_TEST_MYSQL_DSN 或数据库不可用，跳过）" : "");

			preq_t http_headers_cancel;
			init_preq(&http_headers_cancel, "HHC", PHP_HTTP_HEADERS_CANCEL);
			http_headers_cancel.cancel_after_ms = 60;
			run_preqs(&http_headers_cancel, 1);
			CHECK(http_headers_cancel.ok && !strcmp(http_headers_cancel.result, "cancel-error")
				&& http_headers_cancel.t1 - http_headers_cancel.t0 < 300,
				"HTTP wrapper rejects opening a response when cancellation interrupts headers (%s, %.0fms)",
				http_headers_cancel.result, http_headers_cancel.t1 - http_headers_cancel.t0);

			preq_t file_lines_cancel;
			init_preq(&file_lines_cancel, "FL", PHP_FILE_LINES_CANCEL);
			file_lines_cancel.cancel_after_ms = 60;
			run_preqs(&file_lines_cancel, 1);
			CHECK(file_lines_cancel.ok && !strcmp(file_lines_cancel.result, "cancel-error")
				&& file_lines_cancel.t1 - file_lines_cancel.t0 < 300,
				"file propagates cooperative ECANCELED instead of returning an empty array (%s, %.0fms)",
				file_lines_cancel.result, file_lines_cancel.t1 - file_lines_cancel.t0);

			preq_t spl_read_ahead_cancel;
			init_preq(&spl_read_ahead_cancel, "SRA", PHP_SPL_READ_AHEAD_CANCEL);
			spl_read_ahead_cancel.cancel_after_ms = 60;
			run_preqs(&spl_read_ahead_cancel, 1);
			CHECK(spl_read_ahead_cancel.ok && !strcmp(spl_read_ahead_cancel.result, "cancel-error")
				&& spl_read_ahead_cancel.t1 - spl_read_ahead_cancel.t0 < 300,
				"SplFileObject READ_AHEAD reports cancelled line read instead of natural EOF (%s, %.0fms)",
				spl_read_ahead_cancel.result, spl_read_ahead_cancel.t1 - spl_read_ahead_cancel.t0);

			preq_t spl_csv_cancel;
			init_preq(&spl_csv_cancel, "SFC", PHP_SPL_FGETCSV_MULTILINE_CANCEL);
			spl_csv_cancel.cancel_after_ms = 60;
			run_preqs(&spl_csv_cancel, 1);
			CHECK(spl_csv_cancel.ok && !strcmp(spl_csv_cancel.result, "cancel-error")
				&& spl_csv_cancel.t1 - spl_csv_cancel.t0 < 300,
				"SplFileObject READ_CSV propagates cancellation while reading a multiline field (%s, %.0fms)",
				spl_csv_cancel.result, spl_csv_cancel.t1 - spl_csv_cancel.t0);

			preq_t meta_tags_cancel;
			init_preq(&meta_tags_cancel, "MTC", PHP_META_TAGS_CANCEL);
			meta_tags_cancel.cancel_after_ms = 60;
			run_preqs(&meta_tags_cancel, 1);
			CHECK(meta_tags_cancel.ok && !strcmp(meta_tags_cancel.result, "cancel-error")
				&& meta_tags_cancel.t1 - meta_tags_cancel.t0 < 300,
				"get_meta_tags propagates cancellation inside a quoted attribute (%s, %.0fms)",
				meta_tags_cancel.result, meta_tags_cancel.t1 - meta_tags_cancel.t0);

			preq_t fgets_partial_cancel;
			init_preq(&fgets_partial_cancel, "FPC", PHP_FGETS_PARTIAL_CANCEL);
			fgets_partial_cancel.cancel_after_ms = 60;
			run_preqs(&fgets_partial_cancel, 1);
			CHECK(fgets_partial_cancel.ok && !strcmp(fgets_partial_cancel.result, "cancel-error")
				&& fgets_partial_cancel.t1 - fgets_partial_cancel.t0 < 300,
				"fgets discards an incomplete line on cooperative ECANCELED (%s, %.0fms)",
				fgets_partial_cancel.result, fgets_partial_cancel.t1 - fgets_partial_cancel.t0);

			preq_t fgetcsv_multiline_cancel;
			init_preq(&fgetcsv_multiline_cancel, "FMC", PHP_FGETCSV_MULTILINE_CANCEL);
			fgetcsv_multiline_cancel.cancel_after_ms = 60;
			run_preqs(&fgetcsv_multiline_cancel, 1);
			CHECK(fgetcsv_multiline_cancel.ok && !strcmp(fgetcsv_multiline_cancel.result, "cancel-error")
				&& fgetcsv_multiline_cancel.t1 - fgetcsv_multiline_cancel.t0 < 300,
				"fgetcsv propagates cancellation while reading a multiline quoted field (%s, %.0fms)",
				fgetcsv_multiline_cancel.result, fgetcsv_multiline_cancel.t1 - fgetcsv_multiline_cancel.t0);

			preq_t passthru_cancel;
			init_preq(&passthru_cancel, "PTC", PHP_FPASSTHRU_CANCEL);
			passthru_cancel.cancel_after_ms = 60;
			run_preqs(&passthru_cancel, 1);
			CHECK(passthru_cancel.ok && !strcmp(passthru_cancel.result, "cancel-error")
				&& passthru_cancel.t1 - passthru_cancel.t0 < 300,
				"fpassthru reports cancellation after partial output instead of success (%s, %.0fms)",
				passthru_cancel.result, passthru_cancel.t1 - passthru_cancel.t0);

			preq_t tidy_cancel;
			init_preq(&tidy_cancel, "TIDY", PHP_TIDY_REPAIR_FILE_CANCEL);
			tidy_cancel.cancel_after_ms = 60;
			run_preqs(&tidy_cancel, 1);
			CHECK(tidy_cancel.ok && (!strcmp(tidy_cancel.result, "cancel-error")
				|| !strcmp(tidy_cancel.result, "skip-no-tidy")),
				"tidy_repair_file propagates stream cancel when tidy extension is loaded (%s, %.0fms)",
				tidy_cancel.result, tidy_cancel.t1 - tidy_cancel.t0);
		}

		printf("== 7. session_start 同一个 sid：不死锁，串行完成 ==\n");
		{
			preq_t r[4];
			/* 8.6 默认 session.use_strict_mode=1：磁盘上不存在的 sid 会被换成新的，所以先建好文件 */
			mkdir("/tmp/phpco_hook_sess", 0700);
			unlink("/tmp/phpco_hook_sess/sess_hooksame");
			{ int f = open("/tmp/phpco_hook_sess/sess_hooksame", O_CREAT | O_WRONLY, 0600); close(f); }
			for (int i = 0; i < 4; i++) { char id[8]; snprintf(id, sizeof(id), "S%d", i); init_preq(&r[i], id, PHP_SESSION); }
			php_coro_hook_get_stats(&hs0);
			double w = run_preqs(r, 4);
			php_coro_hook_get_stats(&hs1);
			CHECK(all_result(r, 4, "ok"), "4 个请求都完成（没有死锁）：%s", r[0].result);
			CHECK(w >= 780 && w < 5000, "同一 sid 的持锁区间是串行的：总 %.0fms（4 × 200ms）", w);
			CHECK(hs1.flock_polls > hs0.flock_polls, "session 的 flock 走了轮询让出 (+%llu)", (unsigned long long) (hs1.flock_polls - hs0.flock_polls));

			/* 串行结果正确：4 次递增 */
			preq_t chk;
			init_preq(&chk, "C", "session_save_path('/tmp/phpco_hook_sess'); session_id('hooksame'); session_start(); $n = $_SESSION['n'] ?? -1; session_write_close(); @unlink('/tmp/phpco_hook_sess/sess_hooksame'); $__r = (string)$n;");
			run_preqs(&chk, 1);
			CHECK(!strcmp(chk.result, "4"), "4 个并发请求各递增一次，最终值 %s（没有丢更新）", chk.result);

			/* 不同 sid 互不阻塞 */
			preq_t d[4];
			static const char *ids[4] = { "d0", "d1", "d2", "d3" };
			char code[4][512];
			for (int i = 0; i < 4; i++) {
				{ char pth[96]; snprintf(pth, sizeof(pth), "/tmp/phpco_hook_sess/sess_hookdiff%d", i); int f = open(pth, O_CREAT | O_WRONLY, 0600); close(f); }
				snprintf(code[i], sizeof(code[i]), "session_save_path('/tmp/phpco_hook_sess'); session_id('hookdiff%d'); session_start(); $same = session_id() === 'hookdiff%d'; usleep(200000); session_write_close(); @unlink('/tmp/phpco_hook_sess/sess_hookdiff%d'); $__r = (string)($same ? 'ok' : 'sid-replaced');", i, i, i);
				init_preq(&d[i], ids[i], code[i]);
			}
			w = run_preqs(d, 4);
			CHECK(all_result(d, 4, "ok") && w < 600, "不同 sid 互不阻塞：4 个总 %.0fms（串行 800ms）", w);
		}

		printf("== 8. 收尾 ==\n");
		{
			srv_stop = 1;
			pthread_join(srv_th, NULL);
			close(ls);
			php_coro_stats st;
			php_coro_get_stats(&st);
			CHECK(st.live == 0 && st.spawned == st.finished, "没有存活的协程：spawned=%llu finished=%llu", (unsigned long long) st.spawned, (unsigned long long) st.finished);
			CHECK(tsrm_ctx_check_consistency(), "主上下文两条路径一致");
			php_coro_shutdown();
		}
	} zend_catch {
		printf("  [FAIL] 测试期间发生 bailout（致命错误）\n");
		fails++;
	} zend_end_try();

	php_embed_shutdown();
	printf("\n结果: checks=%d fails=%d\n", checks, fails);
	return fails ? 1 : 0;
}
