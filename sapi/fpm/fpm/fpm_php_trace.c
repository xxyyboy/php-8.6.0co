	/* (c) 2007,2008 Andrei Nigmatulin */

#include "fpm_config.h"

#if HAVE_FPM_TRACE

#include "php.h"
#include "php_main.h"

#include <stdio.h>
#include <stddef.h>
#include <inttypes.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/types.h>
#include <errno.h>

#include "fpm_trace.h"
#include "fpm_php_trace.h"
#include "fpm_children.h"
#include "fpm_worker_pool.h"
#include "fpm_process_ctl.h"
#include "fpm_scoreboard.h"
#include "fpm_request.h"

#include "zlog.h"


#define valid_ptr(p) ((p) && 0 == ((p) & (sizeof(long) - 1)))

#if SIZEOF_LONG == 4
#define PTR_FMT "08"
#elif SIZEOF_LONG == 8
#define PTR_FMT "016"
#endif


static int fpm_php_trace_dump_snapshot(struct fpm_child_s *child, FILE *slowlog, const fpm_request_trace_snapshot *snapshot)
{
	struct timeval tv;
	char time_buffer[64];
	unsigned int i, limit = child->wp->config->request_slowlog_trace_depth;
	const char *script = "unknown";

	if (!snapshot || !snapshot->request_key
		|| snapshot->frame_count > FPM_REQUEST_TRACE_MAX_FRAMES) {
		return -1;
	}
	for (i = 0; i < snapshot->frame_count; i++) {
		if (snapshot->frames[i].filename[0]) {
			script = snapshot->frames[i].filename;
			break;
		}
	}
	gettimeofday(&tv, NULL);
	zlog_print_time(&tv, time_buffer, sizeof(time_buffer));
	fprintf(slowlog, "\n%s [pool %s] pid %d request key %llu (worker safe-point snapshot)\n",
		time_buffer, child->wp->config->name, (int) child->pid, snapshot->request_key);
	fprintf(slowlog, "script_filename = %s\n", script);
	for (i = 0; i < snapshot->frame_count && limit; i++, limit--) {
		const fpm_request_trace_frame *frame = &snapshot->frames[i];
		if (frame->class_name[0]) {
			fprintf(slowlog, "%s::%s()", frame->class_name, frame->function);
		} else {
			fprintf(slowlog, "%s()", frame->function);
		}
		fprintf(slowlog, " %s:%u\n", frame->filename[0] ? frame->filename : "unknown", frame->line);
	}
	if (snapshot->truncated) {
		fprintf(slowlog, "+++ trace truncated at %u frames\n", FPM_REQUEST_TRACE_MAX_FRAMES);
	}
	return 0;
}

static int fpm_php_trace_dump(struct fpm_child_s *child, FILE *slowlog, const fpm_request_trace_remote_context *remote_context) /* {{{ */
{
	int callers_limit = child->wp->config->request_slowlog_trace_depth;
	pid_t pid = child->pid;
	struct timeval tv;
	char buf[1024];
	long execute_data;
	long path_translated;
	long l;
	uintptr_t execute_data_address, path_translated_address;

#ifdef PHP_COROUTINE
	if (!remote_context || !remote_context->current_execute_data || !remote_context->path_translated) {
		zlog(ZLOG_WARNING, "missing owner Zend globals addresses for ptrace slowlog child %d key %llu",
			(int) pid, child->trace_request_key);
		return -1;
	}
	execute_data_address = remote_context->current_execute_data;
	path_translated_address = remote_context->path_translated;
#else
	execute_data_address = (uintptr_t) &EG(current_execute_data);
	path_translated_address = (uintptr_t) &SG(request_info).path_translated;
#endif

	gettimeofday(&tv, 0);

	zlog_print_time(&tv, buf, sizeof(buf));

	fprintf(slowlog, "\n%s [pool %s] pid %d request key %llu\n",
		buf, child->wp->config->name, (int) pid, child->trace_request_key);

	if (0 > fpm_trace_get_long((long) path_translated_address, &l)) {
		return -1;
	}

	path_translated = l;

	if (0 > fpm_trace_get_strz(buf, sizeof(buf), path_translated)) {
		return -1;
	}

	fprintf(slowlog, "script_filename = %s\n", buf);

	if (0 > fpm_trace_get_long((long) execute_data_address, &l)) {
		return -1;
	}

	execute_data = l;

	while (execute_data) {
		long function;
		long function_name;
		long file_name;
		long prev;
		uint32_t lineno = 0;

		if (0 > fpm_trace_get_long(execute_data + offsetof(zend_execute_data, func), &l)) {
			return -1;
		}

		function = l;

		if (valid_ptr(function)) {
			if (0 > fpm_trace_get_long(function + offsetof(zend_function, common.function_name), &l)) {
				return -1;
			}

			function_name = l;

			if (function_name == 0) {
				uint32_t *call_info = (uint32_t *)&l;
				if (0 > fpm_trace_get_long(execute_data + offsetof(zend_execute_data, This.u1.type_info), &l)) {
					return -1;
				}

				if (ZEND_CALL_KIND_EX(*call_info) == ZEND_CALL_TOP_CODE) {
					return 0;
				} else if (ZEND_CALL_KIND_EX(*call_info) == ZEND_CALL_NESTED_CODE) {
					memcpy(buf, "[INCLUDE_OR_EVAL]", sizeof("[INCLUDE_OR_EVAL]"));
				} else {
					ZEND_UNREACHABLE();
				}
			} else {
				if (0 > fpm_trace_get_strz(buf, sizeof(buf), function_name + offsetof(zend_string, val))) {
					return -1;
				}

			}
		} else {
			memcpy(buf, "???", sizeof("???"));
		}

		fprintf(slowlog, "[0x%" PTR_FMT "lx] ", execute_data);

		fprintf(slowlog, "%s()", buf);

		*buf = '\0';

		if (0 > fpm_trace_get_long(execute_data + offsetof(zend_execute_data, prev_execute_data), &l)) {
			return -1;
		}

		execute_data = prev = l;

		while (prev) {
			zend_uchar *type;

			if (0 > fpm_trace_get_long(prev + offsetof(zend_execute_data, func), &l)) {
				return -1;
			}

			function = l;

			if (!valid_ptr(function)) {
				break;
			}

			type = (zend_uchar *)&l;
			if (0 > fpm_trace_get_long(function + offsetof(zend_function, type), &l)) {
				return -1;
			}

			if (ZEND_USER_CODE(*type)) {
				if (0 > fpm_trace_get_long(function + offsetof(zend_op_array, filename), &l)) {
					return -1;
				}

				file_name = l;

				if (0 > fpm_trace_get_strz(buf, sizeof(buf), file_name + offsetof(zend_string, val))) {
					return -1;
				}

				if (0 > fpm_trace_get_long(prev + offsetof(zend_execute_data, opline), &l)) {
					return -1;
				}

				if (valid_ptr(l)) {
					long opline = l;
					uint32_t *lu = (uint32_t *) &l;

					if (0 > fpm_trace_get_long(opline + offsetof(struct _zend_op, lineno), &l)) {
						return -1;
					}

					lineno = *lu;
				}
				break;
			}

			if (0 > fpm_trace_get_long(prev + offsetof(zend_execute_data, prev_execute_data), &l)) {
				return -1;
			}

			prev = l;
		}

		fprintf(slowlog, " %s:%u\n", *buf ? buf : "unknown", lineno);

		if (0 == --callers_limit) {
			break;
		}
	}

	return 0;
}
/* }}} */

static bool fpm_php_trace_close_allows_resume(int close_status)
{
	return close_status == 0;
}

#ifdef ZEND_DEBUG
unsigned int fpm_php_trace_cleanup_selftest(void)
{
	unsigned int result = 0;
	if (fpm_php_trace_close_allows_resume(0)) {
		result |= 1u << 0;
	}
	if (!fpm_php_trace_close_allows_resume(-1)) {
		result |= 1u << 1;
	}
	return result;
}
#endif

int fpm_php_trace_snapshot(struct fpm_child_s *child, const fpm_request_trace_snapshot *snapshot)
{
	FILE *slowlog;
	int result;

	if (!child || !snapshot || !snapshot->request_key
		|| !fpm_request_trace_key_is_current_for_child(child, snapshot->request_key)) {
		return 0;
	}
	slowlog = fopen(child->wp->config->slowlog, "a+");
	if (!slowlog) {
		zlog(ZLOG_SYSERROR, "unable to open slowlog (%s)", child->wp->config->slowlog);
		return 0;
	}
	result = fpm_php_trace_dump_snapshot(child, slowlog, snapshot) == 0;
	fclose(slowlog);
	if (result) {
		fpm_scoreboard_update(0, 0, 0, 0, 0, 0, 1, 0, FPM_SCOREBOARD_ACTION_INC, child->wp->scoreboard);
	}
	return result;
}

void fpm_php_trace(struct fpm_child_s *child) /* {{{ */
{
	FILE *slowlog = NULL;
	fpm_request_trace_snapshot worker_snapshot;
	fpm_request_trace_remote_context remote_context = {0};
	int has_worker_snapshot = 0;
	int has_remote_context = 0;
#ifndef PHP_COROUTINE
	int trace_written = 0;
#endif

	zlog(ZLOG_NOTICE, "about to trace %d request key %llu", (int) child->pid, child->trace_request_key);

	if (fpm_trace_ready(child->pid) < 0) {
		goto done;
	}

	if (!fpm_request_trace_key_is_current(child, child->trace_request_key)) {
		zlog(ZLOG_NOTICE, "discarding stale slowlog trace for child %d request key %llu",
			(int) child->pid, child->trace_request_key);
		goto done;
	}
	has_worker_snapshot = fpm_request_copy_trace_snapshot_for_child(child, child->trace_request_key, &worker_snapshot);
	has_remote_context = fpm_request_copy_trace_remote_context_for_child(child, child->trace_request_key, &remote_context);

	fpm_scoreboard_update(0, 0, 0, 0, 0, 0, 1, 0, FPM_SCOREBOARD_ACTION_INC, child->wp->scoreboard);
	slowlog = fopen(child->wp->config->slowlog, "a+");
	if (!slowlog) {
		zlog(ZLOG_SYSERROR, "unable to open slowlog (%s)", child->wp->config->slowlog);
		goto done;
	}

	if ((has_worker_snapshot
			? fpm_php_trace_dump_snapshot(child, slowlog, &worker_snapshot)
			: fpm_php_trace_dump(child, slowlog, has_remote_context ? &remote_context : NULL)) < 0) {
		fprintf(slowlog, "+++ dump failed\n");
	} else {
#ifndef PHP_COROUTINE
		trace_written = 1;
#endif
	}

done:
	if (!fpm_php_trace_close_allows_resume(fpm_trace_close(child->pid))) {
		if (slowlog) {
			fclose(slowlog);
		}
		zlog(ZLOG_ALERT, "unable to detach slowlog trace for child %d; terminating traced worker without resuming it",
			(int) child->pid);
		if (fpm_pctl_kill(child->pid, FPM_PCTL_KILL) < 0) {
			zlog(ZLOG_SYSERROR, "unable to kill child %d after slowlog trace detach failure", (int) child->pid);
		}
		return;
	}
	if (slowlog) {
		fclose(slowlog);
	}
#ifndef PHP_COROUTINE
	if (trace_written) {
		child->trace_logged_key = child->trace_request_key;
	}
#endif
	fpm_pctl_kill(child->pid, FPM_PCTL_CONT);
	child->tracer = NULL;
	child->trace_request_key = 0;
#ifndef PHP_COROUTINE
	child->trace_pending_since.tv_sec = 0;
	child->trace_pending_since.tv_usec = 0;
#endif

	zlog(ZLOG_NOTICE, "finished trace of %d", (int) child->pid);
}
/* }}} */

#endif
