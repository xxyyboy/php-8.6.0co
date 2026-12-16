/* 阶段 1b：协程内核（main/coro）的 C 级测试。
 *
 * 在 embed SAPI 里，把"一个请求"放进一个协程：每个协程有自己的 C 栈和自己的 TSRM 上下文，
 * 请求里的 PHP 代码通过调试函数 __co_sleep()/__co_wait_fd() 在 VM、Fiber、内部函数回调的深处让出。
 * 被测的 PHP 代码本身不含任何协程 API 之外的东西（调试函数仅用来放置让出点）。
 *
 * 需要：ZTS + debug + --enable-coroutine + embed(shared)。
 */
#define _GNU_SOURCE
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "sapi/embed/php_embed.h"
#include "main/coro/php_coro.h"
#include "TSRM.h"
#include "zend_alloc.h"
#include "zend_exceptions.h"
#include "zend_globals_macros.h"
#include "zend_globals.h"
#include "main/SAPI.h"

static int fails = 0;
static int checks = 0;

#define CHECK(cond, ...) do { \
	checks++; \
	if (cond) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } \
	printf(__VA_ARGS__); printf("\n"); fflush(stdout); \
} while (0)

static double now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

/* ---------- eval 辅助 ---------- */

static bool eval_stmt(const char *code)
{
	zend_result r = zend_eval_string(code, NULL, "coro_test");
	if (EG(exception)) {
		zend_clear_exception();
		return false;
	}
	return r == SUCCESS;
}

static void eval_str(const char *expr, char *out, size_t n)
{
	zval rv;
	ZVAL_UNDEF(&rv);
	out[0] = '\0';
	if (zend_eval_string(expr, &rv, "coro_test") == SUCCESS && Z_TYPE(rv) == IS_STRING) {
		snprintf(out, n, "%s", Z_STRVAL(rv));
	} else {
		snprintf(out, n, "<eval failed>");
	}
	if (EG(exception)) {
		zend_clear_exception();
		snprintf(out, n, "<exception>");
	}
	zval_ptr_dtor(&rv);
}

static void subst(char *out, size_t cap, const char *tmpl, const char *id, const char *prec, int ms)
{
	char msbuf[16];
	char *w = out;
	snprintf(msbuf, sizeof(msbuf), "%d", ms);
	for (const char *p = tmpl; *p && (size_t)(w - out) < cap - 64; ) {
		const char *rep = NULL;
		size_t skip = 0;
		if (!strncmp(p, "@ID@", 4)) { rep = id; skip = 4; }
		else if (!strncmp(p, "@PREC@", 6)) { rep = prec; skip = 6; }
		else if (!strncmp(p, "@MS@", 4)) { rep = msbuf; skip = 4; }
		if (rep) { size_t l = strlen(rep); memcpy(w, rep, l); w += l; p += skip; }
		else { *w++ = *p++; }
	}
	*w = '\0';
}

/* ---------- 请求：一个协程里完整跑一次 php_request_startup..shutdown ---------- */

typedef struct {
	char id[8];
	const char *prog;
	const char *prec;
	int ms;
	char result[512];
	double t_start, t_end;
	int order;
	int startup_ok, bailed, exception, done, consistent;
	uint64_t co_id;
	void *heap;
} req_t;

static int g_order;
static int g_fatal_bailed, g_fatal_exception;

static void request_fn(void *arg)
{
	req_t *r = arg;
	char code[16384];

	r->co_id = php_coro_current_id();
	if (php_request_startup() == FAILURE) {
		r->done = 1;
		return;
	}
	r->startup_ok = 1;
	SG(headers_sent) = 1;
	SG(request_info).no_headers = 1;
	r->heap = zend_mm_get_heap();
	r->t_start = now_ms();

	zend_try {
		eval_stmt("set_time_limit(0); ini_set('log_errors','0'); ini_set('display_errors','0'); $__r = '';");
		subst(code, sizeof(code), r->prog, r->id, r->prec ? r->prec : "14", r->ms);
		if (!eval_stmt(code)) {
			r->exception = 1;
		}
		eval_str("(string)($__r ?? '')", r->result, sizeof(r->result));
	} zend_catch {
		r->bailed = 1;
	} zend_end_try();

	r->consistent = tsrm_ctx_check_consistency();
	php_request_shutdown((void *) 0);
	r->t_end = now_ms();
	r->order = ++g_order;
	r->done = 1;
}

static double run_requests(req_t *reqs, int n)
{
	g_order = 0;
	for (int i = 0; i < n; i++) {
		if (!php_coro_spawn(request_fn, &reqs[i])) {
			printf("  [FAIL] php_coro_spawn(%d) 失败\n", i);
			fails++;
			checks++;
		}
	}
	double t0 = now_ms();
	php_coro_run();
	return now_ms() - t0;
}

static void init_req(req_t *r, const char *id, const char *prog, int ms, const char *prec)
{
	memset(r, 0, sizeof(*r));
	snprintf(r->id, sizeof(r->id), "%s", id);
	r->prog = prog;
	r->ms = ms;
	r->prec = prec;
}

static bool all_ok(req_t *reqs, int n)
{
	for (int i = 0; i < n; i++) {
		if (!reqs[i].done || !reqs[i].startup_ok || reqs[i].bailed || reqs[i].result[0] != 'o' || strcmp(reqs[i].result, "ok")) {
			return false;
		}
	}
	return true;
}

/* ---------- 被测 PHP 程序（里面没有任何协程专用写法，只有放置让出点的 __co_sleep） ---------- */

static const char *PROG_SLEEP =
	"$who = '@ID@'; __co_sleep(@MS@); $__r = ($who === '@ID@') ? 'ok' : 'bad';\n";

static const char *PROG_ISO =
	"$who = '@ID@';\n"
	"function f_@ID@() { static $n = 0; return ++$n; }\n"
	"f_@ID@();\n"
	"class K_@ID@ { const V = '@ID@'; public static $s = '@ID@'; }\n"
	"define('CONST_@ID@', '@ID@');\n"
	"ini_set('precision', '@PREC@');\n"
	"$arr = range(1, 5000);\n"
	"spl_autoload_register(function ($c) { return '@ID@'; });\n"
	"spl_autoload_extensions('.@ID@');\n"
	"preg_match('/(?<v>\\d+)/', 'abc 123 def', $m); $pm = $m['v'];\n"
	"$u = new Uri\\WhatWg\\Url('https://example.com/@ID@?q=1');\n"
	"$gen = (function () { yield '@ID@1'; yield '@ID@2'; })(); $gen->current();\n"
	"$fiber = new Fiber(function () { Fiber::suspend('@ID@s'); return '@ID@done'; }); $fiber->start();\n"
	"ob_start(); echo '@ID@-buf';\n"
	"__co_sleep(@MS@);\n"
	"echo '@ID@-after';\n"
	"$__e = [];\n"
	"if ($who !== '@ID@') $__e[] = 'who=' . $who;\n"
	"if (f_@ID@() !== 2) $__e[] = 'static';\n"
	"foreach (['A', 'B', 'C'] as $o) { if ($o !== '@ID@') {\n"
	"  if (function_exists(\"f_$o\")) $__e[] = \"leak f_$o\";\n"
	"  if (class_exists(\"K_$o\", false)) $__e[] = \"leak K_$o\";\n"
	"  if (defined(\"CONST_$o\")) $__e[] = \"leak CONST_$o\";\n"
	"} }\n"
	"if (constant('CONST_@ID@') !== '@ID@') $__e[] = 'const';\n"
	"if (K_@ID@::$s !== '@ID@' || K_@ID@::V !== '@ID@') $__e[] = 'class';\n"
	"if (ini_get('precision') !== '@PREC@') $__e[] = 'ini=' . ini_get('precision');\n"
	"if (count($arr) !== 5000 || $arr[4999] !== 5000) $__e[] = 'arr';\n"
	"$fs = spl_autoload_functions();\n"
	"if (count($fs) !== 1) $__e[] = 'autoload_count=' . count($fs); elseif ($fs[0]('q') !== '@ID@') $__e[] = 'autoload_fn';\n"
	"if (spl_autoload_extensions() !== '.@ID@') $__e[] = 'spl_ext=' . spl_autoload_extensions();\n"
	"if ($pm !== '123') $__e[] = 'pm';\n"
	"if (preg_match('/(x+)/', 'axxxb', $m2) !== 1 || $m2[1] !== 'xxx') $__e[] = 'preg2';\n"
	"if ($u->toAsciiString() !== 'https://example.com/@ID@?q=1') $__e[] = 'uri=' . $u->toAsciiString();\n"
	"$u2 = new Uri\\WhatWg\\Url('https://example.org/@ID@/2'); if ($u2->getPath() !== '/@ID@/2') $__e[] = 'uri2=' . $u2->getPath();\n"
	"if ($gen->current() !== '@ID@1') $__e[] = 'gen=' . var_export($gen->current(), true);\n"
	"$gen->next(); if ($gen->current() !== '@ID@2') $__e[] = 'gen2';\n"
	"if (!$fiber->isSuspended()) $__e[] = 'fiber_state';\n"
	"$fiber->resume(); if ($fiber->getReturn() !== '@ID@done') $__e[] = 'fiber_ret';\n"
	"$__ob = ob_get_clean(); if ($__ob !== '@ID@-buf@ID@-after') $__e[] = 'ob=' . $__ob;\n"
	"gc_collect_cycles();\n"
	"$__r = $__e ? implode(',', $__e) : 'ok';\n";

/* 在 Fiber 内部、请求的 C 调用栈之外的另一个栈上让出 */
static const char *PROG_FIBER =
	"$log = [];\n"
	"$f = new Fiber(function () use (&$log) {\n"
	"  $log[] = 'in1'; __co_sleep(@MS@); $log[] = 'in2';\n"
	"  $x = Fiber::suspend('s1'); __co_sleep(@MS@); return 'ret' . $x;\n"
	"});\n"
	"$v = $f->start(); $log[] = 'main:' . $v; __co_sleep(@MS@);\n"
	"$f->resume('R');\n"
	"$__r = (implode(',', $log) . '|' . $f->getReturn()) === 'in1,in2,main:s1|retR' ? 'ok' : implode(',', $log) . '|' . $f->getReturn();\n";

/* 在内部函数的回调里（C 递归的深处）让出 */
static const char *PROG_CALLBACK =
	"$a = [5, 3, 9, 1, 7]; $calls = 0;\n"
	"usort($a, function ($x, $y) use (&$calls) { $calls++; __co_sleep(@MS@); return $x <=> $y; });\n"
	"$b = array_map(function ($v) { __co_sleep(2); return $v * 2; }, [1, 2, 3]);\n"
	"$__r = (implode(',', $a) === '1,3,5,7,9' && implode(',', $b) === '2,4,6' && $calls > 0) ? 'ok' : implode(',', $a) . '|' . implode(',', $b);\n";

/* 栈限制：回调递归会消耗 C 栈，应当得到可捕获的 Error，而不是段错误；浅递归必须正常 */
static const char *PROG_STACK =
	"function rec($n) { return $n ? 1 + array_sum(array_map('rec', [$n - 1])) : 0; }\n"
	"$shallow = rec(50);\n"
	"try { rec(50000000); $deep = 'no-error'; }\n"
	"catch (Error $e) { $deep = (strpos($e->getMessage(), 'Maximum call stack size') !== false) ? 'limit' : 'other:' . $e->getMessage(); }\n"
	"$__r = ($shallow === 50 && $deep === 'limit') ? 'ok' : \"shallow=$shallow deep=$deep\";\n";

static const char *PROG_FATAL =
	"__co_sleep(@MS@); ini_set('memory_limit', '8M'); $big = str_repeat('x', 64 * 1024 * 1024);\n";
static const char *PROG_UNCAUGHT =
	"__co_sleep(@MS@); undefined_function_that_does_not_exist_xyz();\n";
static const char *PROG_USERFATAL =
	"__co_sleep(@MS@); trigger_error('boom', E_USER_ERROR);\n";
static const char *PROG_EXIT =
	"__co_sleep(@MS@); $__r = 'ok'; exit(3);\n";

/* ---------- fd 等待（纯 C 协程，不含请求） ---------- */

typedef struct {
	int fd;
	uint32_t ev;
	int timeout;
	int result;
	double t0, t1;
	int sleep_before;
	int write_fd;
	int close_fd;
	int r1, r2, ok;				/* fork 用例：子进程里三个调用结果与退出码 */
	int exitcode;
} fdt_t;

typedef struct {
	php_coro_waitfd waits[2];
	int timeout_ms;
	int result;
} multi_fd_wait_t;

static void multi_fd_waiter(void *arg)
{
	multi_fd_wait_t *t = arg;
	t->result = php_coro_wait_fds(t->waits, 2, t->timeout_ms);
}

typedef struct {
	int fd;
	bool spinner_done;
	bool timer_before_spinner;
	bool fd_before_spinner;
	int timer_result;
	int fd_result;
} scheduler_fairness_t;

static void scheduler_spinner(void *arg)
{
	scheduler_fairness_t *t = arg;
	double deadline = now_ms() + 40;
	while (now_ms() < deadline) {
		php_coro_yield();
	}
	t->spinner_done = true;
}

static void scheduler_timer_waiter(void *arg)
{
	scheduler_fairness_t *t = arg;
	t->timer_result = php_coro_sleep_ms(1);
	t->timer_before_spinner = !t->spinner_done;
}

static void scheduler_fd_waiter(void *arg)
{
	scheduler_fairness_t *t = arg;
	t->fd_result = php_coro_wait_fd(t->fd, PHP_POLL_READ, 1000);
	t->fd_before_spinner = !t->spinner_done;
}

static void scheduler_stop_now(void *arg)
{
	(void) arg;
	php_coro_stop();
}

static void scheduler_stop_marker(void *arg)
{
	*(bool *) arg = true;
}

static void fd_waiter(void *a)
{
	fdt_t *t = a;
	t->t0 = now_ms();
	t->result = php_coro_wait_fd(t->fd, t->ev, t->timeout);
	t->t1 = now_ms();
}

static void fd_writer(void *a)
{
	fdt_t *t = a;
	php_coro_sleep_ms(t->sleep_before);
	if (write(t->write_fd, "x", 1) != 1) { /* ignore */ }
}

/* 在协程里 fork（proc_open 的真实形态）：子进程继承 co_cur，但 epoll 实例属于父进程。 */
static void fork_in_coro(void *a)
{
	fdt_t *t = a;
	static int *shared;			/* 子进程把三个返回值写回父进程可见的匿名映射 */
	pid_t pid;

	if (!shared) {
		shared = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
		if (shared == MAP_FAILED) {
			t->result = -1;
			return;
		}
		shared[0] = shared[1] = shared[2] = -99;
	}
	fflush(stdout);
	pid = fork();
	if (pid == 0) {
		int can = php_coro_can_yield();
		int wr = php_coro_wait_fd(t->fd, PHP_POLL_READ, 400);
		int sl = php_coro_sleep_ms(50);

		shared[0] = can; shared[1] = wr; shared[2] = sl;
		alarm(3);			/* 兜底：若真的挂住，3 秒后被 SIGALRM 杀掉 */
		_exit((can == 0 && wr == PHP_CORO_ERROR && sl == PHP_CORO_ERROR) ? 0 : 1);
	}
	if (pid < 0) {
		t->result = -1;
		return;
	}
	php_coro_sleep_ms(300);			/* 让子进程先跑完（它在子进程里 run，不占这里的调度器） */
	int st = -1;
	if (waitpid(pid, &st, 0) == pid && WIFEXITED(st)) {
		t->exitcode = WEXITSTATUS(st);
		t->r1 = shared[0];		/* can_yield */
		t->result = shared[1];		/* wait_fd 的返回值 */
		t->r2 = shared[2];		/* sleep_ms 的返回值 */
		t->ok = (t->exitcode == 0) ? 1 : 0;
	}
}

static void fd_closer(void *a)
{
	fdt_t *t = a;
	php_coro_sleep_ms(t->sleep_before);
	php_coro_fd_closed(t->close_fd);
}

static int g_watch_count, g_watch_in_coro, g_watch_fd;
static int g_closed_watch_count;
static int g_primary_fork_watch_count;
static int g_shutdown_watch_count, g_shutdown_probe_count, g_shutdown_probe_spawned;
static int g_batch_watch_b_fd, g_batch_replacement_read_fd;
static int g_batch_watch_a_count, g_batch_watch_old_b_count, g_batch_watch_new_b_count, g_batch_reuse_result;

static void poll_batch_reused_watch_cb(int fd, uint32_t revents, void *arg)
{
	(void) revents;
	(void) arg;
	g_batch_watch_new_b_count++;
	php_coro_unwatch_fd(fd);
}

static void poll_batch_old_watch_cb(int fd, uint32_t revents, void *arg)
{
	char byte;
	(void) revents;
	(void) arg;
	if (read(fd, &byte, 1) == 1) {
		g_batch_watch_old_b_count++;
	}
	php_coro_unwatch_fd(fd);
}

static void poll_batch_reuse_from_a_cb(int fd, uint32_t revents, void *arg)
{
	char byte;
	(void) revents;
	(void) arg;
	if (read(fd, &byte, 1) == 1) {
		g_batch_watch_a_count++;
	}
	php_coro_unwatch_fd(fd);
	close(g_batch_watch_b_fd);
	g_batch_reuse_result = dup2(g_batch_replacement_read_fd, g_batch_watch_b_fd) == g_batch_watch_b_fd;
	close(g_batch_replacement_read_fd);
	g_batch_replacement_read_fd = -1;
	if (g_batch_reuse_result) {
		g_batch_reuse_result = php_coro_watch_fd(g_batch_watch_b_fd, PHP_POLL_READ,
			poll_batch_reused_watch_cb, NULL) == SUCCESS;
	}
	php_coro_stop();
}

static void scheduler_shutdown_probe(void *arg)
{
	(void) arg;
	g_shutdown_probe_count++;
}

static void shutdown_from_watcher_cb(int fd, uint32_t revents, void *arg)
{
	char byte;
	(void) revents;
	(void) arg;
	if (read(fd, &byte, 1) == 1) {
		g_shutdown_watch_count++;
	}
	php_coro_unwatch_fd(fd);
	php_coro_shutdown();
	g_shutdown_probe_spawned = php_coro_spawn(scheduler_shutdown_probe, NULL) != NULL;
}

static void closed_watch_cb(int fd, uint32_t revents, void *arg)
{
	(void) revents;
	(void) arg;
	g_closed_watch_count++;
	php_coro_unwatch_fd(fd);
}

static void watch_cb(int fd, uint32_t revents, void *arg)
{
	char c;
	(void) revents; (void) arg;
	if (read(fd, &c, 1) == 1) {
		g_watch_count++;
	}
	if (php_coro_current() != NULL) {
		g_watch_in_coro = 1;
	}
	if (g_watch_count >= 3) {
		php_coro_unwatch_fd(fd);
	}
}

static void watch_feeder(void *a)
{
	fdt_t *t = a;
	for (int i = 0; i < 3; i++) {
		php_coro_sleep_ms(t->sleep_before);
		if (write(t->write_fd, "y", 1) != 1) { /* ignore */ }
	}
}

static void primary_fork_watch_cb(int fd, uint32_t revents, void *arg)
{
	char byte;
	(void) revents;
	(void) arg;
	if (read(fd, &byte, 1) == 1) {
		g_primary_fork_watch_count++;
	}
	php_coro_unwatch_fd(fd);
}

static void primary_fork_watch_timeout(void *arg)
{
	int fd = *(int *) arg;
	php_coro_sleep_ms(50);
	php_coro_unwatch_fd(fd);
	php_coro_stop();
}

/* 5b 用：只起一个等待者协程（外加一个"到点写入"的写者），让每轮的协程对象复用同一块内存。
 * 写者用 pthread 而不是协程，免得它的分配占用刚释放的那块。 */
static fdt_t g_w1;
static void *w1_writer_thread(void *a)
{
	fdt_t *t = a;
	struct timespec ts = { t->sleep_before / 1000, (t->sleep_before % 1000) * 1000000L };

	nanosleep(&ts, NULL);
	(void) write(t->write_fd, "x", 1);
	return NULL;
}

typedef struct {
	bool init_result;
} coro_lifecycle_thread_result;

static void *coro_lifecycle_wrong_thread(void *arg)
{
	coro_lifecycle_thread_result *result = arg;
	result->init_result = php_coro_init(0);
	php_coro_shutdown();
	return NULL;
}

static void run_one_waiter(int fd, int write_fd, int timeout, int write_after_ms)
{
	pthread_t th;
	fdt_t w = { .fd = fd, .ev = PHP_POLL_READ, .timeout = timeout };
	fdt_t wr = { .write_fd = write_fd, .sleep_before = write_after_ms };

	pthread_create(&th, NULL, w1_writer_thread, &wr);
	php_coro_spawn(fd_waiter, &w);
	php_coro_run();
	pthread_join(th, NULL);
	g_w1 = w;
}

int main(int argc, char **argv)
{
	php_embed_init(argc, argv);

	zend_first_try {
		php_coro_stats st;
		char buf[256];

		printf("== 0. 协程外的行为（不变量 I1）==\n");
		CHECK(!php_coro_init(SIZE_MAX), "reject overflowing coroutine stack size without initializing scheduler");
		CHECK(php_coro_init(0), "php_coro_init 成功（epoll 后端）");
		CHECK(!php_coro_can_yield(), "协程外 php_coro_can_yield() 为假");
		CHECK(php_coro_current() == NULL && php_coro_current_id() == 0, "协程外没有当前协程");
		CHECK(php_coro_sleep_ms(10) == PHP_CORO_ERROR, "协程外 php_coro_sleep_ms 返回 ERROR，不会阻塞或崩溃");
		CHECK(php_coro_wait_fd(0, PHP_POLL_READ, 10) == PHP_CORO_ERROR, "协程外 php_coro_wait_fd 返回 ERROR");
		eval_stmt("$main_marker = 'M'; function main_fn() { return 'main'; }");
		{
			double t = now_ms();
			eval_str("(string)__co_sleep(60)", buf, sizeof(buf));
			double dt = now_ms() - t;
			CHECK(!strcmp(buf, "-1") && dt >= 55 && dt < 400, "协程外 __co_sleep(60) 退化为 usleep：返回 %s，耗时 %.0fms", buf, dt);
		}
		void *primary = tsrm_ctx_current();
		void *primary_heap = zend_mm_get_heap();

		printf("== 1. 并发重叠：4 个请求各 sleep 200ms ==\n");
		{
			req_t r[4];
			const char *ids[4] = { "A", "B", "C", "D" };
			for (int i = 0; i < 4; i++) init_req(&r[i], ids[i], PROG_SLEEP, 200, NULL);
			double wall = run_requests(r, 4);
			double max_start = 0, min_end = 1e18;
			for (int i = 0; i < 4; i++) { if (r[i].t_start > max_start) max_start = r[i].t_start; if (r[i].t_end < min_end) min_end = r[i].t_end; }
			CHECK(all_ok(r, 4), "4 个请求全部成功且各自的 $who 未被串改");
			CHECK(wall < 400, "总耗时 %.0fms < 400ms（串行需约 800ms）", wall);
			CHECK(max_start < min_end, "所有请求都在第一个结束前已启动（时间区间重叠）");
			CHECK(r[0].heap != r[1].heap && r[1].heap != r[2].heap && r[0].heap != r[3].heap, "各请求使用各自的内存堆");
			CHECK(r[0].co_id != r[1].co_id && r[0].co_id != 0, "各请求有不同的协程 id");
			int cons = 1; for (int i = 0; i < 4; i++) cons &= r[i].consistent;
			CHECK(cons, "请求内 pthread key 与 _tsrm_ls_cache 一致");
			CHECK(tsrm_ctx_current() == primary && zend_mm_get_heap() == primary_heap, "调度结束后回到主上下文与主堆");
			php_coro_get_stats(&st);
			CHECK(st.live == 0 && st.spawned == st.finished, "无存活协程：spawned=%llu finished=%llu", (unsigned long long) st.spawned, (unsigned long long) st.finished);
			CHECK(st.contexts_created == 4 && st.pooled_contexts == 4, "创建 4 个 TSRM 上下文并全部回到池中");
		CHECK(st.stacks_created == 4 && st.stacks_reused == 0 && st.pooled_stacks == 4,
			"首批 4 个协程栈都是新 mmap 的，结束后全部回到栈池（新建 %llu，复用 %llu，池中 %zu）",
			(unsigned long long) st.stacks_created, (unsigned long long) st.stacks_reused, st.pooled_stacks);
		}
		printf("== 1b. scheduler lifecycle rejects foreign pthread ==\n");
		{
			pthread_t thread;
			coro_lifecycle_thread_result result = {0};
			int create_status = pthread_create(&thread, NULL, coro_lifecycle_wrong_thread, &result);
			int join_status = create_status == 0 ? pthread_join(thread, NULL) : -1;
			php_coro_get_stats(&st);
			CHECK(create_status == 0 && join_status == 0 && !result.init_result,
				"already-initialized scheduler rejects init from a foreign pthread");
			CHECK(create_status == 0 && join_status == 0 && st.pooled_contexts == 4
				&& st.live == 0 && tsrm_ctx_current() == primary && zend_mm_get_heap() == primary_heap,
				"foreign-thread shutdown is a no-op and preserves scheduler resources on the owner thread");
		}

		printf("== 1c. 连续 yield 不饿死 timer 与 ready fd ==\n");
		{
			int fairness_pipe[2];
			if (pipe(fairness_pipe) != 0 || write(fairness_pipe[1], "f", 1) != 1) {
				printf("scheduler fairness pipe setup failed\n");
				return 2;
			}
			scheduler_fairness_t fairness = { .fd = fairness_pipe[0] };
			bool timer_spawned = php_coro_spawn(scheduler_timer_waiter, &fairness) != NULL;
			bool fd_spawned = php_coro_spawn(scheduler_fd_waiter, &fairness) != NULL;
			bool spinner_spawned = php_coro_spawn(scheduler_spinner, &fairness) != NULL;
			php_coro_run();
			CHECK(timer_spawned && fd_spawned && spinner_spawned,
				"spawn fairness timer, ready-fd waiter and continuous yielder");
			CHECK(fairness.spinner_done && fairness.timer_result == PHP_CORO_READY
				&& fairness.timer_before_spinner,
				"timer fires while a coroutine continually yields (before spinner completion=%d)",
				fairness.timer_before_spinner);
			CHECK(fairness.fd_result == PHP_CORO_READY && fairness.fd_before_spinner,
				"ready fd is dispatched while a coroutine continually yields (before spinner completion=%d)",
				fairness.fd_before_spinner);
			close(fairness_pipe[0]);
			close(fairness_pipe[1]);
		}

		printf("== 1d. stop 立即暂停 ready 批次剩余协程 ==\n");
		{
			bool marker_ran = false;
			bool stop_spawned = php_coro_spawn(scheduler_stop_now, NULL) != NULL;
			bool marker_spawned = php_coro_spawn(scheduler_stop_marker, &marker_ran) != NULL;
			php_coro_run();
			CHECK(stop_spawned && marker_spawned && !marker_ran,
				"php_coro_stop leaves later ready coroutines queued until the next run");
			php_coro_run();
			CHECK(marker_ran, "a later php_coro_run resumes the ready coroutine deferred by stop");
		}

		printf("== 2. 状态隔离：让出前后状态不串，唤醒顺序与启动顺序不同 ==\n");
		{
			php_coro_get_stats(&st);
			uint64_t reused_before = st.stacks_reused;
			req_t r[3];
			init_req(&r[0], "A", PROG_ISO, 150, "9");
			init_req(&r[1], "B", PROG_ISO, 50, "10");
			init_req(&r[2], "C", PROG_ISO, 100, "11");
			double wall = run_requests(r, 3);
			for (int i = 0; i < 3; i++) {
				CHECK(r[i].done && !r[i].bailed && !strcmp(r[i].result, "ok"), "[%s] 让出前后状态完好：%s", r[i].id, r[i].result);
			}
			CHECK(r[1].order == 1 && r[2].order == 2 && r[0].order == 3, "完成顺序是 B,C,A（按 sleep 时长），实际 order: A=%d B=%d C=%d", r[0].order, r[1].order, r[2].order);
			CHECK(wall < 300, "总耗时 %.0fms < 300ms（串行约 300ms，取最长 150ms 左右）", wall);
			php_coro_get_stats(&st);
			CHECK(st.contexts_created == 4, "上下文被复用：仍然只创建过 4 个（本轮从池里取）");
		CHECK(st.stacks_created == 4 && st.stacks_reused == reused_before + 3,
			"栈被复用：仍然只 mmap 过 4 个，本轮 3 个请求都跑在上一个请求用过的栈上（复用 %llu，本轮之前 %llu）",
			(unsigned long long) st.stacks_reused, (unsigned long long) reused_before);
		}

		printf("== 3. 在 Fiber 里（另一个 C 栈上）和内部函数回调里（C 递归深处）让出 ==\n");
		{
			req_t r[6];
			for (int i = 0; i < 3; i++) { char id[4]; snprintf(id, sizeof(id), "F%d", i); init_req(&r[i], id, PROG_FIBER, 40 + i * 20, NULL); }
			for (int i = 0; i < 3; i++) { char id[4]; snprintf(id, sizeof(id), "U%d", i); init_req(&r[3 + i], id, PROG_CALLBACK, 5 + i * 5, NULL); }
			double wall = run_requests(r, 6);
			for (int i = 0; i < 6; i++) {
				CHECK(r[i].done && !r[i].bailed && !strcmp(r[i].result, "ok"), "[%s] %s", r[i].id, r[i].result);
			}
			CHECK(wall < 1500, "总耗时 %.0fms（6 个请求并发）", wall);
		}

		printf("== 4. 协程栈上的栈限制（EG(stack_limit) 必须指向协程栈，而不是线程栈）==\n");
		{
			req_t r[2];
			init_req(&r[0], "S0", PROG_STACK, 0, NULL);
			init_req(&r[1], "S1", PROG_STACK, 0, NULL);
			run_requests(r, 2);
			for (int i = 0; i < 2; i++) {
				CHECK(r[i].done && !r[i].bailed && !strcmp(r[i].result, "ok"), "[%s] 浅递归正常，深递归得到 Error 而不是崩溃：%s", r[i].id, r[i].result);
			}
		}

		printf("== 5. fd 等待（纯 C 协程）==\n");
		{
			int sv[7][2];
			for (int i = 0; i < 7; i++) {
				if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv[i]) != 0) { printf("socketpair 失败\n"); return 2; }
			}
			int devnull = open("/dev/null", O_RDONLY);
			printf("  (fd: sv0=%d,%d sv1=%d,%d sv2=%d,%d sv3=%d,%d sv4=%d,%d sv5=%d,%d devnull=%d)\n", sv[0][0], sv[0][1], sv[1][0], sv[1][1], sv[2][0], sv[2][1], sv[3][0], sv[3][1], sv[4][0], sv[4][1], sv[5][0], sv[5][1], devnull);
			fdt_t ra = { .fd = sv[0][0], .ev = PHP_POLL_READ, .timeout = 2000 };
			fdt_t wa = { .write_fd = sv[0][1], .sleep_before = 60 };
			fdt_t tb = { .fd = sv[1][0], .ev = PHP_POLL_READ, .timeout = 80 };
			fdt_t xc = { .fd = sv[2][0], .ev = PHP_POLL_READ, .timeout = 3000 };
			fdt_t cc = { .close_fd = sv[2][0], .sleep_before = 40 };
			fdt_t rd1 = { .fd = sv[3][0], .ev = PHP_POLL_READ, .timeout = 2000 };
			fdt_t rd2 = { .fd = sv[3][0], .ev = PHP_POLL_READ, .timeout = 2000 };
			fdt_t wd = { .write_fd = sv[3][1], .sleep_before = 50 };
			fdt_t we = { .fd = sv[4][0], .ev = PHP_POLL_WRITE, .timeout = 1000 };
			fdt_t nf = { .fd = devnull, .ev = PHP_POLL_READ, .timeout = 1000 };
			fdt_t rg = { .fd = sv[5][0], .ev = PHP_POLL_READ, .timeout = 2000 };
			fdt_t wg = { .fd = sv[5][0], .ev = PHP_POLL_WRITE, .timeout = 2000 };
			fdt_t fg = { .write_fd = sv[5][1], .sleep_before = 60 };
			fdt_t high_fd = { .fd = (int) PHP_CORO_MAX_TRACKED_FD, .ev = PHP_POLL_READ, .timeout = 0 };

			php_coro_spawn(fd_waiter, &high_fd);
			php_coro_spawn(fd_waiter, &ra); php_coro_spawn(fd_writer, &wa);
			php_coro_spawn(fd_waiter, &tb);
			php_coro_spawn(fd_waiter, &xc); php_coro_spawn(fd_closer, &cc);
			php_coro_spawn(fd_waiter, &rd1); php_coro_spawn(fd_waiter, &rd2); php_coro_spawn(fd_writer, &wd);
			php_coro_spawn(fd_waiter, &we);
			php_coro_spawn(fd_waiter, &nf);
			php_coro_spawn(fd_waiter, &rg); php_coro_spawn(fd_waiter, &wg); php_coro_spawn(fd_writer, &fg);

			double t0 = now_ms();
			php_coro_run();
			double wall = now_ms() - t0;

			CHECK(ra.result == PHP_CORO_READY && ra.t1 - ra.t0 >= 50 && ra.t1 - ra.t0 < 500, "可读：被另一个协程的写入唤醒（result=%d，%.0fms）", ra.result, ra.t1 - ra.t0);
			CHECK(tb.result == PHP_CORO_TIMEOUT && tb.t1 - tb.t0 >= 70 && tb.t1 - tb.t0 < 500, "超时：80ms 后返回 TIMEOUT（result=%d，%.0fms）", tb.result, tb.t1 - tb.t0);
			CHECK(xc.result == PHP_CORO_CANCEL && xc.t1 - xc.t0 < 500, "fd 被关闭：等待者收到 CANCEL（result=%d，%.0fms）", xc.result, xc.t1 - xc.t0);
			CHECK(rd1.result == PHP_CORO_READY && rd2.result == PHP_CORO_READY, "同一个 fd 上的两个等待者都被唤醒（result=%d,%d）", rd1.result, rd2.result);
			CHECK(we.result == PHP_CORO_READY && we.t1 - we.t0 < 50, "可写：立即 READY（%.0fms）", we.t1 - we.t0);
			CHECK(nf.result == PHP_CORO_ERROR, "不可 poll 的 fd（/dev/null）返回 ERROR，交给调用方走原路径");
			CHECK(high_fd.result == PHP_CORO_ERROR && high_fd.t1 - high_fd.t0 < 50,
				"out-of-range fd wait fails promptly without expanding the dense table (result=%d elapsed=%.0fms)",
				high_fd.result, high_fd.t1 - high_fd.t0);
			CHECK(wg.result == PHP_CORO_READY && wg.t1 - wg.t0 < 50, "同一 fd 上读等待者与写等待者并存：写者立即返回（%.0fms）", wg.t1 - wg.t0);
			CHECK(rg.result == PHP_CORO_READY && rg.t1 - rg.t0 >= 50, "读等待者在写入后才被唤醒，没有被写事件误唤醒（%.0fms）", rg.t1 - rg.t0);

			CHECK(write(sv[1][1], "y", 1) == 1, "prepare two simultaneously readable fds");
			multi_fd_wait_t multi_wait = {
				.timeout_ms = 1000,
				.waits = {
					{ .fd = sv[0][0], .events = PHP_POLL_READ },
					{ .fd = sv[1][0], .events = PHP_POLL_READ },
				},
			};
			php_coro_spawn(multi_fd_waiter, &multi_wait);
			php_coro_run();
			CHECK(multi_wait.result == PHP_CORO_READY
				&& (multi_wait.waits[0].revents & PHP_POLL_READ)
				&& (multi_wait.waits[1].revents & PHP_POLL_READ),
				"one wait_fds call preserves readiness for every fd in the same poll batch (revents=%u,%u)",
				multi_wait.waits[0].revents, multi_wait.waits[1].revents);
			char drained;
			(void) read(sv[0][0], &drained, 1);
			(void) read(sv[1][0], &drained, 1);

			CHECK(write(sv[0][1], "m", 1) == 1, "prepare same fd for read and write waits");
			multi_wait.timeout_ms = 1000;
			multi_wait.waits[0] = (php_coro_waitfd) { sv[0][0], PHP_POLL_READ, 0 };
			multi_wait.waits[1] = (php_coro_waitfd) { sv[0][0], PHP_POLL_WRITE, 0 };
			php_coro_spawn(multi_fd_waiter, &multi_wait);
			php_coro_run();
			CHECK(multi_wait.result == PHP_CORO_READY
				&& (multi_wait.waits[0].revents & PHP_POLL_READ)
				&& !(multi_wait.waits[0].revents & PHP_POLL_WRITE)
				&& (multi_wait.waits[1].revents & PHP_POLL_WRITE)
				&& !(multi_wait.waits[1].revents & PHP_POLL_READ),
				"same-fd wait results contain only requested readiness (revents=%u,%u)",
				multi_wait.waits[0].revents, multi_wait.waits[1].revents);
			(void) read(sv[0][0], &drained, 1);

			multi_wait.waits[0] = (php_coro_waitfd) { sv[0][0], PHP_POLL_READ, 0 };
			multi_wait.waits[1] = (php_coro_waitfd) { sv[1][0], PHP_POLL_READ, 0 };
			multi_wait.timeout_ms = 0;
			CHECK(write(sv[0][1], "z", 1) == 1, "prepare ready fd for zero-timeout wait");
			php_coro_spawn(multi_fd_waiter, &multi_wait);
			php_coro_run();
			CHECK(multi_wait.result == PHP_CORO_READY
				&& (multi_wait.waits[0].revents & PHP_POLL_READ)
				&& multi_wait.waits[1].revents == 0,
				"zero-timeout wait reports an already-ready fd (result=%d revents=%u,%u)",
				multi_wait.result, multi_wait.waits[0].revents, multi_wait.waits[1].revents);
			(void) read(sv[0][0], &drained, 1);
			php_coro_spawn(multi_fd_waiter, &multi_wait);
			php_coro_run();
			CHECK(multi_wait.result == PHP_CORO_TIMEOUT
				&& multi_wait.waits[0].revents == 0 && multi_wait.waits[1].revents == 0,
				"zero-timeout wait on empty fds returns immediately with no readiness");

			CHECK(wall < 400, "13 个协程并发，总耗时 %.0fms", wall);
			php_coro_get_stats(&st);
			CHECK(st.pending_timers == 0, "fd/timeout并发唤醒后 heap 中不残留 waiter timer（pending=%zu）", st.pending_timers);

				printf("== 5b. fd 先唤醒时立即移除定时器，避免引用已回收协程 ==\n");
			{
				/* 两个 waiter 都设置较长 timeout，但 fd 写入先触发唤醒并让协程退出。
				 * 每次 run 完成后检查 timer heap 为空，确保堆没有保存指向已回收协程的惰性过期记录；
				 * 再连续复用同一 fd 验证后续 waiter 不会被旧 generation 的 timer 误唤醒。 */
				int pa[2], pb[2], pc[2];
				enum { ROUNDS = 5 };
				int early = 0, okc = 0;
				double min_dt = 1e9;

				if (pipe(pa) != 0 || pipe(pb) != 0 || pipe(pc) != 0) { printf("pipe 失败\n"); return 2; }
				fcntl(pc[0], F_SETFL, fcntl(pc[0], F_GETFL) | O_NONBLOCK);	/* 收尾时不能卡在读空管上 */
				run_one_waiter(pa[0], pa[1], 500, 20);
				run_one_waiter(pb[0], pb[1], 500, 20);
				php_coro_get_stats(&st);
				CHECK(st.pending_timers == 0,
					"fd 优先唤醒并回收 waiter 后，长 timeout 不残留指向已释放协程的 timer（pending=%zu）",
					st.pending_timers);
				for (int i = 0; i < ROUNDS; i++) {
					fdt_t w;
					run_one_waiter(pc[0], pc[1], 150, 30);
					w = g_w1;
					if (w.result == PHP_CORO_READY && w.t1 - w.t0 > 20) {
						okc++;
						if (w.t1 - w.t0 < min_dt) min_dt = w.t1 - w.t0;
					} else {
						early++;
					}
					/* 清掉这一轮读走的字节，让 pc 在下一轮开始前重新变为"不可读" */
					char buf[8];
					while (read(pc[0], buf, sizeof(buf)) > 0) { }
				}
				CHECK(early == 0, "%d 轮里新协程都没有被已过期的旧记录唤醒（正常 %d 轮，最快 %.0fms）", ROUNDS, okc, okc ? min_dt : 0.0);
				close(pa[0]); close(pa[1]); close(pb[0]); close(pb[1]); close(pc[0]); close(pc[1]);
			}

			printf("== 5c. 协程里 fork 之后，子进程不再让出（继承的 epoll 属于父进程）==\n");
			{
				int pf[2];
				if (pipe(pf) != 0) { printf("pipe 失败\n"); return 2; }
				fdt_t fk = { .fd = pf[0] };
				php_coro_spawn(fork_in_coro, &fk);
				php_coro_run();
				CHECK(fk.ok == 1,
					"子进程（协程上下文仍有效）里 can_yield=%d、wait_fd=%d、sleep_ms=%d，全部拒绝让出（exit=%d）",
					fk.r1, fk.result, fk.r2, fk.exitcode);
				close(pf[0]); close(pf[1]);
			}

			printf("== 5d. primary context fork child never runs inherited scheduler ==\n");
			{
				int fork_pipe[2];
				if (pipe(fork_pipe) != 0) { printf("fork watcher pipe failed\n"); return 2; }
				g_primary_fork_watch_count = 0;
				zend_result watch_result = php_coro_watch_fd(fork_pipe[0], PHP_POLL_READ, primary_fork_watch_cb, NULL);
				CHECK(watch_result == SUCCESS, "register parent scheduler watcher before primary-context fork");
				if (watch_result == SUCCESS) {
					pid_t child = fork();
					if (child == 0) {
						alarm(2);
						int wrote = write(fork_pipe[1], "c", 1);
						php_coro_run();
						_exit(wrote == 1 && g_primary_fork_watch_count == 0 ? 0 : 1);
					}
					int status = 0;
					bool child_ok = child > 0 && waitpid(child, &status, 0) == child
						&& WIFEXITED(status) && WEXITSTATUS(status) == 0;
					CHECK(child_ok, "php_coro_run in a primary-context fork child does not dispatch inherited watchers");
					if (child > 0 && php_coro_spawn(primary_fork_watch_timeout, &fork_pipe[0])) {
						if (write(fork_pipe[1], "p", 1) != 1) {
						printf("parent fork watcher write failed\n");
						return 2;
					}
					php_coro_run();
					CHECK(g_primary_fork_watch_count == 1,
						"fork child leaves parent's epoll watcher registered (callbacks=%d)",
						g_primary_fork_watch_count);
				} else {
					CHECK(false, "start bounded wait to verify parent watcher after fork");
					php_coro_unwatch_fd(fork_pipe[0]);
				}
				} else {
				CHECK(false, "skip primary-context fork watcher test after registration failure");
				}
				close(fork_pipe[0]);
				close(fork_pipe[1]);
			}

		printf("== 6. 调度器级 watcher（FPM 监听 fd 的接入方式）==\n");
			g_watch_count = 0; g_watch_in_coro = 0; g_watch_fd = sv[6][0];
			const zend_result empty_watch = php_coro_watch_fd(sv[6][0], 0, watch_cb, NULL);
			if (empty_watch == SUCCESS) {
				php_coro_unwatch_fd(sv[6][0]);
			}
			CHECK(empty_watch == FAILURE, "php_coro_watch_fd rejects zero readiness interest");
			double idle_start = now_ms();
			php_coro_run();
			CHECK(now_ms() - idle_start < 20, "rejected empty watcher leaves scheduler idle (elapsed=%.0fms)", now_ms() - idle_start);
			fdt_t fd6 = { .write_fd = sv[6][1], .sleep_before = 15 };
			CHECK(php_coro_watch_fd(sv[6][0], PHP_POLL_READ, watch_cb, NULL) == SUCCESS, "php_coro_watch_fd 成功");
			php_coro_spawn(watch_feeder, &fd6);
			php_coro_run();
			CHECK(g_watch_count == 3, "watcher 回调被触发 3 次（%d）", g_watch_count);
			CHECK(!g_watch_in_coro, "watcher 回调运行在调度器上，不在任何请求里");

			int old_watch_pipe[2], reused_pipe[2];
			if (pipe(old_watch_pipe) != 0) {
				printf("watcher close regression pipe failed\n");
				return 2;
			}
			const int watched_fd = old_watch_pipe[0];
			g_closed_watch_count = 0;
			CHECK(php_coro_watch_fd(watched_fd, PHP_POLL_READ, closed_watch_cb, NULL) == SUCCESS,
				"register watcher for close/reuse regression");
			close(watched_fd);
			old_watch_pipe[0] = -1;
			if (pipe(reused_pipe) != 0) {
				printf("watcher close regression reuse pipe failed\n");
				close(old_watch_pipe[1]);
				return 2;
			}
			CHECK(reused_pipe[0] == watched_fd, "new pipe reuses the closed watched fd number");
			CHECK(write(reused_pipe[1], "z", 1) == 1, "make reused descriptor readable");
			fdt_t reused_wait = { .fd = watched_fd, .ev = PHP_POLL_READ, .timeout = 500 };
			php_coro_spawn(fd_waiter, &reused_wait);
			php_coro_run();
			CHECK(reused_wait.result == PHP_CORO_READY && g_closed_watch_count == 0,
				"closing a watched fd removes its callback before descriptor reuse (wait=%d callbacks=%d)",
				reused_wait.result, g_closed_watch_count);
			close(reused_pipe[0]);
			close(reused_pipe[1]);
			close(old_watch_pipe[1]);

			int batch_a[2], batch_b[2], batch_replacement[2];
			if (pipe(batch_a) != 0 || pipe(batch_b) != 0 || pipe(batch_replacement) != 0) {
				printf("poll-batch fd reuse regression pipe setup failed\n");
				return 2;
			}
			g_batch_watch_b_fd = batch_b[0];
			g_batch_replacement_read_fd = batch_replacement[0];
			g_batch_watch_a_count = g_batch_watch_old_b_count = g_batch_watch_new_b_count = 0;
			g_batch_reuse_result = 0;
			CHECK(php_coro_watch_fd(batch_a[0], PHP_POLL_READ, poll_batch_reuse_from_a_cb, NULL) == SUCCESS
				&& php_coro_watch_fd(batch_b[0], PHP_POLL_READ, poll_batch_old_watch_cb, NULL) == SUCCESS,
				"register two watchers for same-poll-batch fd reuse test");
			CHECK(write(batch_a[1], "a", 1) == 1, "make mutating watcher ready first");
			usleep(10000);
			CHECK(write(batch_b[1], "b", 1) == 1, "make old second watcher ready in same poll batch");
			php_coro_run();
			CHECK(g_batch_watch_a_count == 1 && g_batch_watch_old_b_count == 0
				&& g_batch_watch_new_b_count == 0 && g_batch_reuse_result,
				"old batch event is ignored after watcher fd close/reuse (first=%d old=%d new=%d reused=%d)",
				g_batch_watch_a_count, g_batch_watch_old_b_count, g_batch_watch_new_b_count, g_batch_reuse_result);
			php_coro_unwatch_fd(g_batch_watch_b_fd);
			close(g_batch_watch_b_fd);
			close(batch_b[1]);
			close(batch_replacement[1]);
			close(batch_a[0]);
			close(batch_a[1]);

			int shutdown_pipe[2];
			if (pipe(shutdown_pipe) != 0) {
				printf("watcher shutdown regression pipe failed\n");
				return 2;
			}
			g_shutdown_watch_count = 0;
			g_shutdown_probe_count = 0;
			g_shutdown_probe_spawned = 0;
			CHECK(php_coro_watch_fd(shutdown_pipe[0], PHP_POLL_READ, shutdown_from_watcher_cb, NULL) == SUCCESS,
				"register watcher that attempts scheduler shutdown from callback");
			CHECK(write(shutdown_pipe[1], "s", 1) == 1, "make shutdown watcher ready");
			php_coro_run();
			CHECK(g_shutdown_watch_count == 1 && g_shutdown_probe_spawned && g_shutdown_probe_count == 1,
				"shutdown from watcher callback is rejected until dispatch completes (callback=%d spawned=%d probe=%d)",
				g_shutdown_watch_count, g_shutdown_probe_spawned, g_shutdown_probe_count);
			close(shutdown_pipe[0]);
			close(shutdown_pipe[1]);

			for (int i = 0; i < 7; i++) { close(sv[i][0]); close(sv[i][1]); }
			close(devnull);
		}

		printf("== 7. 请求异常终止不影响其它请求（fatal / E_USER_ERROR / exit）==\n");
		{
			req_t r[5];
			init_req(&r[0], "N", PROG_SLEEP, 100, NULL);
			init_req(&r[1], "X1", PROG_FATAL, 40, NULL);
			init_req(&r[2], "X2", PROG_USERFATAL, 60, NULL);
			init_req(&r[3], "X3", PROG_EXIT, 30, NULL);
			init_req(&r[4], "X4", PROG_UNCAUGHT, 20, NULL);
			run_requests(r, 5);
			CHECK(r[0].done && !r[0].bailed && !strcmp(r[0].result, "ok"), "正常请求不受影响：%s", r[0].result);
			g_fatal_bailed = r[1].bailed; g_fatal_exception = r[1].exception;
			CHECK(r[1].done && (r[1].bailed || r[1].exception), "内存上限耗尽的请求在自己的协程里被终止，并正常走完收尾（bailed=%d exception=%d）", r[1].bailed, r[1].exception);
			CHECK(r[2].done && r[2].bailed, "E_USER_ERROR 在自己的协程里 bailout 并被捕获");
			CHECK(r[3].done && !r[3].bailed, "exit() 正常结束该请求");
			CHECK(r[4].done && r[4].exception && !r[4].bailed, "未捕获的 Error 只终止该请求脚本，不 bailout");
			CHECK(r[1].order < r[0].order && r[3].order < r[0].order, "出错的请求先结束，正常请求照常结束（order %d,%d,%d,%d,%d）", r[0].order, r[1].order, r[2].order, r[3].order, r[4].order);

			/* 出过 bailout 的上下文回到池里后还能正常用 */
			req_t again[4];
			const char *ids[4] = { "A", "B", "C", "D" };
			for (int i = 0; i < 4; i++) init_req(&again[i], ids[i], PROG_SLEEP, 30, NULL);
			run_requests(again, 4);
			CHECK(all_ok(again, 4), "出过 bailout 的上下文被复用后，请求正常");
		}

		printf("== 8. 规模与上下文复用：100 个请求各 sleep 50ms，连续两轮 ==\n");
		{
			enum { N = 100 };
			static req_t r[N];
			php_coro_get_stats(&st);
			uint64_t created_before = st.contexts_created;
			uint64_t stacks_before = st.stacks_created, reused_before = st.stacks_reused;
			size_t pooled_before = st.pooled_stacks;
			CHECK(pooled_before == PHP_CORO_STACK_POOL_SIZE, "进入本组时栈池是满的（%zu 个）", pooled_before);
			for (int i = 0; i < N; i++) { char id[8]; snprintf(id, sizeof(id), "R%d", i); init_req(&r[i], id, PROG_SLEEP, 50, NULL); }
			double wall1 = run_requests(r, N);
			bool ok1 = all_ok(r, N);
			php_coro_get_stats(&st);
			CHECK(ok1, "第一轮 %d 个请求全部成功", N);
			CHECK(wall1 < 1500, "第一轮总耗时 %.0fms（串行需 %d 毫秒）", wall1, N * 50);
			CHECK(st.max_live >= N, "峰值同时存活的协程 >= %d（%llu）", N, (unsigned long long) st.max_live);
			CHECK(st.stacks_reused == reused_before + PHP_CORO_STACK_POOL_SIZE
				&& st.stacks_created == stacks_before + N - PHP_CORO_STACK_POOL_SIZE,
				"第一轮：只有池里的 %d 个栈被复用，其余 %d 个协程各 mmap 一个新栈（复用 +%llu，新建 +%llu）",
				PHP_CORO_STACK_POOL_SIZE, N - PHP_CORO_STACK_POOL_SIZE,
				(unsigned long long) (st.stacks_reused - reused_before), (unsigned long long) (st.stacks_created - stacks_before));
			uint64_t created_mid = st.contexts_created;
			uint64_t stacks_mid = st.stacks_created, reused_mid = st.stacks_reused;
			for (int i = 0; i < N; i++) { char id[8]; snprintf(id, sizeof(id), "S%d", i); init_req(&r[i], id, PROG_SLEEP, 50, NULL); }
			double wall2 = run_requests(r, N);
			php_coro_get_stats(&st);
			CHECK(all_ok(r, N), "第二轮 %d 个请求全部成功", N);
			CHECK(st.contexts_created == created_mid, "第二轮没有新建上下文：全部从池里取（创建总数 %llu，本组之前 %llu）", (unsigned long long) st.contexts_created, (unsigned long long) created_before);
			CHECK(wall2 < 1500, "第二轮总耗时 %.0fms", wall2);
			CHECK(st.pooled_contexts == st.contexts_created, "所有上下文都回到池中（%zu/%llu）", st.pooled_contexts, (unsigned long long) st.contexts_created);
			CHECK(st.pooled_stacks == PHP_CORO_STACK_POOL_SIZE && st.stacks_reused == reused_mid + PHP_CORO_STACK_POOL_SIZE
				&& st.stacks_created == stacks_mid + N - PHP_CORO_STACK_POOL_SIZE,
				"栈池有上限：%d 个协程结束后只保留 %d 个栈（池中 %zu），第二轮同样只复用这么多（复用 +%llu，新建 +%llu）",
				N, PHP_CORO_STACK_POOL_SIZE, st.pooled_stacks,
				(unsigned long long) (st.stacks_reused - reused_mid), (unsigned long long) (st.stacks_created - stacks_mid));
			CHECK(st.live == 0 && st.spawned == st.finished, "无泄漏的协程：spawned=%llu finished=%llu", (unsigned long long) st.spawned, (unsigned long long) st.finished);
		}

		printf("== 9. 收尾：主上下文完好 ==\n");
		{
			char r[64];
			CHECK(tsrm_ctx_current() == primary && zend_mm_get_heap() == primary_heap, "主上下文与主堆未变");
			CHECK(tsrm_ctx_check_consistency(), "主上下文 pthread key 与 _tsrm_ls_cache 一致");
			eval_str("$main_marker . main_fn()", r, sizeof(r));
			CHECK(!strcmp(r, "Mmain"), "主请求里的变量与函数仍在 (%s)", r);
			php_coro_shutdown();
			php_coro_get_stats(&st);
			CHECK(st.pooled_contexts == 0, "php_coro_shutdown 释放了池中的上下文");
		CHECK(st.pooled_stacks == 0, "php_coro_shutdown 释放了栈池里的映射");
			eval_str("$main_marker . main_fn()", r, sizeof(r));
			CHECK(!strcmp(r, "Mmain"), "释放池之后主请求仍可运行 PHP (%s)", r);
		}

		printf("== 10. 差分对照：同一段内存耗尽代码在协程之外（主请求）的表现 ==\n");
		{
			int bailed = 0, exc = 0;
			char code[512];
			subst(code, sizeof(code), PROG_FATAL, "R", "14", 0);
			zend_try {
				if (!eval_stmt(code)) {
					exc = 1;
				}
			} zend_catch {
				bailed = 1;
			} zend_end_try();
			CHECK(bailed == g_fatal_bailed && exc == g_fatal_exception,
				"协程内外表现一致：协程里 bailed=%d exception=%d；协程外 bailed=%d exception=%d", g_fatal_bailed, g_fatal_exception, bailed, exc);
		}
	} zend_catch {
		printf("  [FAIL] 测试期间发生 bailout（致命错误）\n");
		fails++;
	} zend_end_try();

	php_embed_shutdown();
	printf("\n结果: checks=%d fails=%d\n", checks, fails);
	return fails ? 1 : 0;
}
