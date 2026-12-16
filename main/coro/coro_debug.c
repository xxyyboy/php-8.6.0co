/*
   +----------------------------------------------------------------------+
   | Native coroutines: functions that only exist in debug builds         |
   +----------------------------------------------------------------------+
   | These let the test suite put a yield point inside real PHP code. The |
   | production path needs no PHP-visible function at all: sleep(), curl, |
   | sockets, ... yield through the libc hooks.                           |
   +----------------------------------------------------------------------+
*/

#include "php.h"
#include "php_coro.h"

#if defined(PHP_COROUTINE) && ZEND_DEBUG

#include <poll.h>
#include <unistd.h>

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo___co_sleep, 0, 1, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, ms, IS_LONG, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo___co_wait_fd, 0, 3, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, fd, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, events, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, timeout_ms, IS_LONG, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo___co_yield, 0, 0, IS_VOID, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo___co_id, 0, 0, IS_LONG, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo___co_stat, 0, 1, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, key, IS_STRING, 0)
ZEND_END_ARG_INFO()

/* __co_sleep(int $ms): int  - PHP_CORO_READY(0) after yielding; -1 if it could not yield (it then
 * simply sleeps, exactly as usleep() would, so code behaves the same outside a coroutine). */
ZEND_FUNCTION(__co_sleep)
{
	zend_long ms;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_LONG(ms)
	ZEND_PARSE_PARAMETERS_END();

	if (php_coro_can_yield()) {
		RETURN_LONG(php_coro_sleep_ms((int) ms));
	}
	if (ms > 0) {
		usleep((useconds_t) ms * 1000);
	}
	RETURN_LONG(PHP_CORO_ERROR);
}

/* __co_wait_fd(int $fd, int $events, int $timeout_ms): int  - events: 1 = readable, 2 = writable */
ZEND_FUNCTION(__co_wait_fd)
{
	zend_long fd, events, timeout_ms;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		Z_PARAM_LONG(fd)
		Z_PARAM_LONG(events)
		Z_PARAM_LONG(timeout_ms)
	ZEND_PARSE_PARAMETERS_END();

	if (php_coro_can_yield()) {
		RETURN_LONG(php_coro_wait_fd((int) fd, (uint32_t) events, (int) timeout_ms));
	}

	struct pollfd p = { (int) fd, (short) (((events & PHP_POLL_READ) ? POLLIN : 0) | ((events & PHP_POLL_WRITE) ? POLLOUT : 0)), 0 };
	int r = poll(&p, 1, (int) timeout_ms);

	RETURN_LONG(r > 0 ? PHP_CORO_READY : (r == 0 ? PHP_CORO_TIMEOUT : PHP_CORO_ERROR));
}

ZEND_FUNCTION(__co_yield)
{
	ZEND_PARSE_PARAMETERS_NONE();
	php_coro_yield();
}

ZEND_FUNCTION(__co_id)
{
	ZEND_PARSE_PARAMETERS_NONE();
	RETURN_LONG((zend_long) php_coro_current_id());
}

ZEND_FUNCTION(__co_stat)
{
	zend_string *key;
	php_coro_stats s;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_STR(key)
	ZEND_PARSE_PARAMETERS_END();

	php_coro_get_stats(&s);
	if (zend_string_equals_literal(key, "live")) RETURN_LONG((zend_long) s.live);
	if (zend_string_equals_literal(key, "spawned")) RETURN_LONG((zend_long) s.spawned);
	if (zend_string_equals_literal(key, "finished")) RETURN_LONG((zend_long) s.finished);
	if (zend_string_equals_literal(key, "switches")) RETURN_LONG((zend_long) s.switches);
	if (zend_string_equals_literal(key, "contexts")) RETURN_LONG((zend_long) s.contexts_created);
	if (zend_string_equals_literal(key, "pooled")) RETURN_LONG((zend_long) s.pooled_contexts);
	if (zend_string_equals_literal(key, "stacks")) RETURN_LONG((zend_long) s.stacks_created);
	if (zend_string_equals_literal(key, "stacks_reused")) RETURN_LONG((zend_long) s.stacks_reused);
	if (zend_string_equals_literal(key, "pooled_stacks")) RETURN_LONG((zend_long) s.pooled_stacks);
	RETURN_LONG(-1);
}

static const zend_function_entry php_coro_debug_functions[] = {
	ZEND_FE(__co_sleep, arginfo___co_sleep)
	ZEND_FE(__co_wait_fd, arginfo___co_wait_fd)
	ZEND_FE(__co_yield, arginfo___co_yield)
	ZEND_FE(__co_id, arginfo___co_id)
	ZEND_FE(__co_stat, arginfo___co_stat)
	ZEND_FE_END
};

/* Called from php_module_startup() with EG(current_module) set. */
void php_coro_register_debug_functions(void)
{
	zend_register_functions(NULL, php_coro_debug_functions, NULL, MODULE_PERSISTENT);
}

#endif
