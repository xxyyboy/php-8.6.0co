/* 阶段 1 / R3：验证 tsrm_ctx_*（同一线程内多套 TSRM 上下文）。
 *
 * 三个上下文：A = embed 启动时的线程自带上下文；B、C = tsrm_ctx_new() 新建。
 * 每个上下文里各自建立请求并写入"独有标记"，再乱序交错切换，核对互不串扰。
 * 被校验的状态覆盖：EG(函数表/类表/常量/符号表)、INI、PG/SG、输出缓冲(OG)、
 * 以及放在 __thread 里的 alloc_globals / language_scanner_globals / 各扩展的 ZEND_TLS 变量
 * (autoload 注册表、spl 扩展名、pcre 上下文、uri 的 lexbor 状态)、生成器、Fiber。
 *
 * 环境变量 TSRM_CTX_TEST_LEAK=1 为"负对照"：故意在 B 里泄漏 321 字节，用来证明泄漏检测有效。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sapi/embed/php_embed.h"
#include "TSRM.h"
#include "zend_alloc.h"
#include "zend_exceptions.h"
#include "zend_globals_macros.h"
#include "zend_globals.h"
#include "main/SAPI.h"

static int fails = 0;
static int checks = 0;

typedef struct {
	int marker;
} ctx_test_resource;

static int ctx_test_resource_ctors;
static int ctx_test_resource_dtors;

static void ctx_test_resource_ctor(void *resource)
{
	((ctx_test_resource *) resource)->marker = ++ctx_test_resource_ctors;
}

static void ctx_test_resource_dtor(void *resource)
{
	(void) resource;
	ctx_test_resource_dtors++;
}

#define CHECK(cond, ...) do { \
	checks++; \
	if (cond) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } \
	printf(__VA_ARGS__); printf("\n"); fflush(stdout); \
} while (0)

/* ---------- eval 辅助 ---------- */

static bool eval_stmt(const char *code)
{
	zend_result r = zend_eval_string(code, NULL, "tsrm_ctx_test");
	if (EG(exception)) {
		zend_object *ex = EG(exception);
		printf("    (eval 抛出异常: %s)\n", ZSTR_VAL(ex->ce->name));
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
	if (zend_eval_string(expr, &rv, "tsrm_ctx_test") == SUCCESS && Z_TYPE(rv) == IS_STRING) {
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

static const char *subst(const char *tmpl, const char *id, const char *prec, const char *n)
{
	static char buf[16384];
	char *w = buf;
	for (const char *p = tmpl; *p; ) {
		const char *rep = NULL;
		size_t skip = 0;
		if (!strncmp(p, "@ID@", 4)) { rep = id; skip = 4; }
		else if (!strncmp(p, "@PREC@", 6)) { rep = prec; skip = 6; }
		else if (!strncmp(p, "@N@", 3)) { rep = n; skip = 3; }
		if (rep) { size_t l = strlen(rep); memcpy(w, rep, l); w += l; p += skip; }
		else { *w++ = *p++; }
	}
	*w = '\0';
	return buf;
}

/* ---------- 每个上下文里执行的 PHP ---------- */

static const char *PART1 =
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
	"ob_start(); echo '@ID@-buf';\n";

static const char *VERIFY =
	"$__r = [];\n"
	"echo '@ID@-v@N@';\n"
	"if ($who !== '@ID@') $__r[] = 'who=' . $who;\n"
	"if (f_@ID@() !== @N@) $__r[] = 'static';\n"
	"foreach (['A', 'B', 'C'] as $o) {\n"
	"  if ($o !== '@ID@') {\n"
	"    if (function_exists(\"f_$o\")) $__r[] = \"leak f_$o\";\n"
	"    if (class_exists(\"K_$o\", false)) $__r[] = \"leak K_$o\";\n"
	"    if (defined(\"CONST_$o\")) $__r[] = \"leak CONST_$o\";\n"
	"  }\n"
	"}\n"
	"if (!defined('CONST_@ID@') || constant('CONST_@ID@') !== '@ID@') $__r[] = 'const';\n"
	"if (K_@ID@::$s !== '@ID@' || K_@ID@::V !== '@ID@') $__r[] = 'class';\n"
	"if (ini_get('precision') !== '@PREC@') $__r[] = 'ini=' . ini_get('precision');\n"
	"if (count($arr) !== 5000 || $arr[4999] !== 5000) $__r[] = 'arr';\n"
	"$fs = spl_autoload_functions();\n"
	"if (count($fs) !== 1) $__r[] = 'autoload_count=' . count($fs); elseif ($fs[0]('q') !== '@ID@') $__r[] = 'autoload_fn';\n"
	"if (spl_autoload_extensions() !== '.@ID@') $__r[] = 'spl_ext=' . spl_autoload_extensions();\n"
	"if ($pm !== '123') $__r[] = 'pm';\n"
	"if (preg_match('/(x+)/', 'axxxb', $m2) !== 1 || $m2[1] !== 'xxx') $__r[] = 'preg2';\n"
	"if (preg_last_error() !== PREG_NO_ERROR) $__r[] = 'preg_err';\n"
	"if ($u->toAsciiString() !== 'https://example.com/@ID@?q=1') $__r[] = 'uri=' . $u->toAsciiString();\n"
	"$u2 = new Uri\\WhatWg\\Url('https://example.org/@ID@/' . @N@);\n"
	"if ($u2->getPath() !== '/@ID@/' . @N@) $__r[] = 'uri2=' . $u2->getPath();\n"
	"$exp = (@N@ === 2) ? '@ID@1' : '@ID@2';\n"
	"if ($gen->current() !== $exp) $__r[] = 'gen=' . var_export($gen->current(), true);\n"
	"$gen->next();\n"
	"if (@N@ === 2) { if (!$fiber->isSuspended()) $__r[] = 'fiber_state'; }\n"
	"else { $fiber->resume(); if ($fiber->getReturn() !== '@ID@done') $__r[] = 'fiber_ret'; }\n"
	"gc_collect_cycles();\n"
	"$__r = implode(',', $__r);\n";

static const char *OB_FINAL =
	"$__ob = ob_get_clean(); $__ob;\n";

typedef struct {
	const char *id;
	const char *prec;
	void *ctx;
	zend_mm_heap *heap;
	void *entry;
} ctxinfo;

static void enter(ctxinfo *c)
{
	tsrm_ctx_switch(c->ctx);
	/* 簿记变量不应随上下文变化：线程仍是主线程，且没有被判定为已关闭 */
	if (!tsrm_is_main_thread() || tsrm_is_shutdown() || tsrm_ctx_current() != c->ctx) {
		printf("  [FAIL] 切入 %s 后线程簿记变量被覆盖 (main=%d shutdown=%d cur_ok=%d)\n", c->id,
			tsrm_is_main_thread(), tsrm_is_shutdown(), tsrm_ctx_current() == c->ctx);
		checks++;
		fails++;
	}
}

static void verify(ctxinfo *c, const char *n)
{
	char res[512];
	enter(c);
	CHECK(tsrm_ctx_check_consistency(), "[%s] 切入后 pthread key 与 _tsrm_ls_cache 一致", c->id);
	CHECK(tsrm_get_ls_cache() == c->entry, "[%s] tsrm_get_ls_cache() 指向本上下文的条目", c->id);
	CHECK(zend_mm_get_heap() == c->heap, "[%s] 内存管理器堆是本上下文自己的", c->id);
	if (!eval_stmt(subst(VERIFY, c->id, c->prec, n))) {
		CHECK(0, "[%s] VERIFY 代码执行失败", c->id);
		return;
	}
	eval_str("$__r", res, sizeof(res));
	CHECK(res[0] == '\0', "[%s] 第 %s 次校验：状态完好%s%s", c->id, n, res[0] ? "，问题: " : "", res);
	/* 从测试程序一侧(pthread key 路径)读取同一个变量，与库内(_tsrm_ls_cache 路径)的结果核对 */
	zval *who = zend_hash_str_find(&EG(symbol_table), "who", 3);
	CHECK(who && Z_TYPE_P(who) == IS_STRING && !strcmp(Z_STRVAL_P(who), c->id),
		"[%s] 两条路径看到同一个符号表($who='%s')", c->id, who && Z_TYPE_P(who) == IS_STRING ? Z_STRVAL_P(who) : "?");
}

int main(int argc, char **argv)
{
	php_embed_init(argc, argv);

	zend_first_try {
		const int leak_control = getenv("TSRM_CTX_TEST_LEAK") != NULL;

		printf("== 0. 初始状态 ==\n");
		CHECK(tsrm_ctx_check_consistency(), "初始 pthread key 与 _tsrm_ls_cache 一致");
		CHECK(tsrm_ctx_tls_segment_size() == 0, "段定位是惰性的：首次使用上下文接口之前尚未定位");
		(void) tsrm_ctx_current();
		CHECK(tsrm_ctx_tls_segment_size() > 0, "首次调用 tsrm_ctx_current() 后已定位 TLS 段，每次切换交换 %zu 字节", tsrm_ctx_tls_segment_size());
		CHECK(tsrm_is_main_thread(), "初始 tsrm_is_main_thread() 为真（线程簿记变量）");
		ctxinfo A = { "A", "9", NULL, NULL, NULL };
		ctxinfo B = { "B", "10", NULL, NULL, NULL };
		ctxinfo C = { "C", "11", NULL, NULL, NULL };

		A.ctx = tsrm_ctx_current();
		A.heap = zend_mm_get_heap();
		A.entry = tsrm_get_ls_cache();
		CHECK(A.ctx != NULL, "tsrm_ctx_current() 返回主上下文");
		CHECK(tsrm_ctx_ls_cache(A.ctx) == A.entry, "主上下文的条目与 tsrm_get_ls_cache() 相同");
		CHECK(tsrm_ctx_current() == A.ctx, "tsrm_ctx_current() 稳定");
		CHECK(!tsrm_ctx_free(A.ctx), "不能释放当前上下文");
		CHECK(!tsrm_ctx_free(NULL), "释放 NULL 返回 false");

		ts_rsrc_id free_test_id = 0;
		CHECK(ts_allocate_id(&free_test_id, sizeof(ctx_test_resource), ctx_test_resource_ctor, ctx_test_resource_dtor) != 0
			&& free_test_id != 0 && ctx_test_resource_ctors == 1,
			"register test resource before creating coroutine contexts");

		/* A 的请求在 php_embed_init 里已启动；先留下标记 */
		eval_stmt("$pre = 'A-pre'; function pre_fn() { return 'A-pre-fn'; }");

		printf("== 1. 创建 B、C ==\n");
		B.ctx = tsrm_ctx_new();
		C.ctx = tsrm_ctx_new();
		CHECK(B.ctx && C.ctx && B.ctx != C.ctx && B.ctx != A.ctx, "B、C 创建成功且互不相同");
		B.entry = tsrm_ctx_ls_cache(B.ctx);
		C.entry = tsrm_ctx_ls_cache(C.ctx);
		CHECK(B.entry != A.entry && C.entry != A.entry && B.entry != C.entry, "三个条目互不相同");
		CHECK(tsrm_ctx_current() == A.ctx, "创建后当前上下文仍是 A");
		CHECK(tsrm_get_ls_cache() == A.entry, "创建后 tsrm_get_ls_cache() 仍是 A 的条目");
		CHECK(zend_mm_get_heap() == A.heap, "创建后内存管理器堆仍是 A 的（新条目构造未污染 __thread 块）");
		CHECK(tsrm_ctx_check_consistency(), "创建后两条路径一致");
		{
			char r[128];
			eval_str("pre_fn() . $pre", r, sizeof(r));
			CHECK(!strcmp(r, "A-pre-fnA-pre"), "创建 B、C 后 A 的函数与变量仍在 (%s)", r);
		}

		printf("== 2. 在 B、C 中启动请求 ==\n");
		ctxinfo *bc[2] = { &B, &C };
		for (int i = 0; i < 2; i++) {
			enter(bc[i]);
			bc[i]->heap = zend_mm_get_heap();
			CHECK(bc[i]->heap != A.heap, "[%s] 堆与 A 不同", bc[i]->id);
			CHECK(php_request_startup() == SUCCESS, "[%s] php_request_startup() 成功", bc[i]->id);
			SG(headers_sent) = 1;
			SG(request_info).no_headers = 1;
		}
		CHECK(B.heap != C.heap, "B、C 堆互不相同");
		enter(&A);
		CHECK(zend_mm_get_heap() == A.heap, "切回 A 后堆是 A 的");

		printf("== 3. 第一轮：各自写入独有状态（顺序 A, B, C）==\n");
		ctxinfo *order1[3] = { &A, &B, &C };
		for (int i = 0; i < 3; i++) {
			enter(order1[i]);
			CHECK(eval_stmt(subst(PART1, order1[i]->id, order1[i]->prec, "")), "[%s] 写入状态成功", order1[i]->id);
		}

		printf("== 4. 第一轮校验（乱序 C, A, B）==\n");
		ctxinfo *order2[3] = { &C, &A, &B };
		for (int i = 0; i < 3; i++) verify(order2[i], "2");

		printf("== 5. 堆归属：B 上分配的指针，在 A 里不属于 A 的堆 ==\n");
		enter(&B);
		void *pb = emalloc(512);
		CHECK(is_zend_ptr(pb), "指针在 B 里属于 B 的堆");
		enter(&A);
		CHECK(!is_zend_ptr(pb), "同一指针在 A 里不属于 A 的堆");
		enter(&B);
		efree(pb);
		if (leak_control) {
			(void) emalloc(321);
			printf("  (负对照：已在 B 中故意泄漏 321 字节)\n");
		}

		printf("== 6. 第二轮：再次乱序切换并校验（顺序 B, C, A）==\n");
		ctxinfo *order3[3] = { &B, &C, &A };
		for (int i = 0; i < 3; i++) verify(order3[i], "3");

		printf("== 7. 收尾：各上下文的输出缓冲内容 ==\n");
		{
			ctxinfo *all[3] = { &A, &B, &C };
			for (int i = 0; i < 3; i++) {
				char r[128], want[64];
				enter(all[i]);
				eval_stmt(OB_FINAL);
				eval_str("$__ob", r, sizeof(r));
				snprintf(want, sizeof(want), "%s-buf%s-v2%s-v3", all[i]->id, all[i]->id, all[i]->id);
				CHECK(!strcmp(r, want), "[%s] 输出缓冲只含自己的内容 (%s)", all[i]->id, r);
			}
		}

		printf("== 8. 关闭 C、B 的请求并释放 ==\n");
		enter(&C);
		php_request_shutdown((void *) 0);
		enter(&B);
		php_request_shutdown((void *) 0);
		enter(&A);
		CHECK(tsrm_ctx_check_consistency(), "回到 A 后两条路径一致");
		int resource_dtor_before_free_id = ctx_test_resource_dtors;
		int resource_instances = ctx_test_resource_ctors;
		ts_free_id(free_test_id);
		CHECK(resource_instances == 3
			&& ctx_test_resource_dtors - resource_dtor_before_free_id == resource_instances,
			"ts_free_id destroys resources in primary and detached coroutine contexts (instances=%d dtors=%d)",
			resource_instances, ctx_test_resource_dtors - resource_dtor_before_free_id);
		bool resources_cleared = ts_resource_ex(free_test_id, NULL) == NULL;
		enter(&B);
		resources_cleared &= ts_resource_ex(free_test_id, NULL) == NULL;
		enter(&C);
		resources_cleared &= ts_resource_ex(free_test_id, NULL) == NULL;
		enter(&A);
		CHECK(resources_cleared, "ts_free_id clears the resource slot in every coroutine context");
		int resource_dtors_after_free_id = ctx_test_resource_dtors;
		CHECK(tsrm_ctx_free(C.ctx), "tsrm_ctx_free(C)");
		CHECK(tsrm_ctx_free(B.ctx), "tsrm_ctx_free(B)");
		CHECK(ctx_test_resource_dtors == resource_dtors_after_free_id,
			"freeing contexts after ts_free_id does not invoke resource destructors twice");
		CHECK(tsrm_ctx_current() == A.ctx && zend_mm_get_heap() == A.heap, "释放 B、C 后 A 的堆与上下文未受影响");
		{
			char r[64];
			eval_str("$who . pre_fn()", r, sizeof(r));
			CHECK(!strcmp(r, "AA-pre-fn"), "释放后 A 仍可正常执行 PHP (%s)", r);
		}
	} zend_catch {
		printf("  [FAIL] 测试期间发生 bailout（致命错误）\n");
		fails++;
	} zend_end_try();

	php_embed_shutdown();
	printf("\n结果: checks=%d fails=%d\n", checks, fails);
	return fails ? 1 : 0;
}
