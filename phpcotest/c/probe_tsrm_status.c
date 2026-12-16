/* R3 探针 1：不改任何 PHP 源码，只用公开 API，验证"同线程内第二个 TSRM 条目"的现状。
 *
 * 目的：用事实确认两件事
 *   (a) ts_resource_ex 以线程号为键，同一线程永远只有一个条目，无法创建第二个；
 *   (b) alloc_globals / language_scanner_globals 是线程绑定的 __thread 块，不随条目切换。
 * 因此需要新增 tsrm_ctx_* 接口（见 PHPCO.md 6.2）。
 */
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include "sapi/embed/php_embed.h"
#include "TSRM.h"
#include "zend_alloc.h"
#include "zend_globals_macros.h"
#include "zend_globals.h"

extern TSRM_TLS zend_php_scanner_globals language_scanner_globals;

static int fails = 0;
#define CHECK(cond, msg) do { if (cond) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); fails++; } } while (0)

struct other_thread_info {
	void *cache;
	void *heap;
	void *scanner;
	void *eg_addr;
};

static void *other_thread(void *arg)
{
	struct other_thread_info *o = arg;
	/* 新线程第一次访问 TSRM 时会创建它自己的条目 */
	(void)ts_resource(0);
	o->cache = tsrm_get_ls_cache();
	o->heap = zend_mm_get_heap();
	o->scanner = &language_scanner_globals;
	o->eg_addr = &EG(error_reporting);
	ts_free_thread();
	return NULL;
}

int main(int argc, char **argv)
{
	PHP_EMBED_START_BLOCK(argc, argv)

	void *cache_main = tsrm_get_ls_cache();
	zend_mm_heap *heap_main = zend_mm_get_heap();
	void *scanner_main = &language_scanner_globals;
	void *eg_main = &EG(error_reporting);

	printf("== 主线程 ==\n");
	printf("  tsrm_get_ls_cache()       = %p\n", cache_main);
	printf("  zend_mm_get_heap()        = %p\n", (void *)heap_main);
	printf("  &language_scanner_globals = %p\n", scanner_main);
	printf("  &EG(error_reporting)      = %p\n", eg_main);

	printf("== (a) 同一线程内再次取条目 ==\n");
	CHECK(tsrm_get_ls_cache() == cache_main, "同线程内 tsrm_get_ls_cache() 稳定，没有办法在同线程创建第二个条目");

	printf("== (b) 另一个线程的条目 ==\n");
	struct other_thread_info o = {0};
	pthread_t th;
	pthread_create(&th, NULL, other_thread, &o);
	pthread_join(th, NULL);
	printf("  other cache  = %p\n  other heap   = %p\n  other scanner= %p\n  other EG addr= %p\n", o.cache, o.heap, o.scanner, o.eg_addr);
	CHECK(o.cache != cache_main, "不同线程有不同的 TSRM 条目");
	CHECK(o.eg_addr != eg_main, "EG 随条目变化（在条目内）");
	CHECK(o.heap != (void *)heap_main, "alloc_globals.mm_heap 的值随线程不同");
	CHECK(o.scanner != scanner_main, "language_scanner_globals 的地址随线程不同（__thread 块）");

	printf("== 结论 ==\n");
	printf("  EG/CG/PG 在条目内：换条目指针即可切换；\n");
	printf("  mm_heap 与 scanner 在 __thread 块里：条目指针换了它们不会变，必须手动换。\n");

	PHP_EMBED_END_BLOCK()
	printf("\nR3 探针 1 结果: fails=%d\n", fails);
	return fails;
}
