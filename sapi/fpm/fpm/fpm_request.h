	/* (c) 2007,2008 Andrei Nigmatulin */

#ifndef FPM_REQUEST_H
#define FPM_REQUEST_H 1

#include <stdint.h>

typedef struct _fcgi_request fcgi_request;

/* hanging in accept() */
void fpm_request_accepting(void);
void fpm_request_accepting_for(fcgi_request *request);
/* a connection was accepted; the worker is busy even before BEGIN_REQUEST arrives */
void fpm_request_connection_accepted(void);
int fpm_request_connection_accepted_for(fcgi_request *request);
int fpm_request_connection_accounting_has_failed(void);
/* Give the worker's connection tracker room for active_slots active connections (plus idle keepalive margin).
 * Call once, before the first connection is accepted; returns -1 on allocation failure. */
int fpm_request_connections_prepare(unsigned int active_slots);
/* start reading fastcgi request from very first byte */
void fpm_request_reading_headers(void);
void fpm_request_reading_headers_for(fcgi_request *request);
/* not a stage really but a point in the php code, where all request params have become known to sapi */
void fpm_request_info(void);
void fpm_request_info_for(fcgi_request *request);
/* the script is executing */
void fpm_request_executing(void);
void fpm_request_executing_for(fcgi_request *request);
/* request ended: script response have been sent to web server */
void fpm_request_end(void);
void fpm_request_end_for(fcgi_request *request);
int fpm_request_shutdown_started_for(fcgi_request *request);
int fpm_request_shutdown_started_for(fcgi_request *request);
int fpm_request_shutdown_complete_for(fcgi_request *request);
/* Returns 0 when request connection accounting cannot be reconciled; callers must fail closed. */
int fpm_request_complete_for(fcgi_request *request);
/* request processed: cleaning current request */
void fpm_request_finished(void);
void fpm_request_finished_for(fcgi_request *request);

struct fpm_child_s;
struct fpm_scoreboard_proc_s;
struct timeval;

#define FPM_REQUEST_TRACE_MAX_FRAMES 32
#define FPM_REQUEST_TRACE_FUNCTION_SIZE 128
#define FPM_REQUEST_TRACE_CLASS_SIZE 128
#define FPM_REQUEST_TRACE_FILENAME_SIZE 256

typedef struct {
	uintptr_t current_execute_data;
	uintptr_t path_translated;
} fpm_request_trace_remote_context;

typedef struct {
	char function[FPM_REQUEST_TRACE_FUNCTION_SIZE];
	char class_name[FPM_REQUEST_TRACE_CLASS_SIZE];
	char filename[FPM_REQUEST_TRACE_FILENAME_SIZE];
	unsigned int line;
	unsigned int flags;
} fpm_request_trace_frame;

typedef struct {
	unsigned long long request_key;
	unsigned int frame_count;
	unsigned int truncated;
	fpm_request_trace_frame frames[FPM_REQUEST_TRACE_MAX_FRAMES];
} fpm_request_trace_snapshot;

int fpm_request_capture_trace_snapshot(fpm_request_trace_snapshot *snapshot, unsigned long long request_key);
int fpm_request_trace_owner_matches(unsigned long long owner_id, unsigned long long current_id);
int fpm_request_capture_trace_snapshot_for(fcgi_request *request);
unsigned long long fpm_request_trace_key_for(fcgi_request *request);
int fpm_request_context_is_valid_for(fcgi_request *request);
#ifdef ZEND_DEBUG
int fpm_request_debug_drop_context_for(fcgi_request *request);
#ifdef PHP_COROUTINE
int fpm_request_debug_corrupt_owner_for(fcgi_request *request);
int fpm_request_debug_corrupt_slot_key_for(fcgi_request *request);
int fpm_request_debug_corrupt_tracker_idle_for(fcgi_request *request);
#endif
#endif
int fpm_request_trace_request_for(fcgi_request *request, unsigned long long request_key);
zend_result fpm_request_trace_interrupt_activate(void);
void fpm_request_trace_interrupt_deactivate(void);
#if defined(PHP_COROUTINE) && ZEND_DEBUG
int fpm_request_trace_interrupt_selftest(fpm_request_trace_snapshot *snapshot, unsigned long long request_key);
#endif
int fpm_request_copy_trace_snapshot_for(fcgi_request *request, unsigned long long request_key, fpm_request_trace_snapshot *snapshot);
int fpm_request_trace_snapshot_copy_keyed(const fpm_request_trace_snapshot *source, unsigned long long request_key, fpm_request_trace_snapshot *snapshot);
int fpm_request_trace_slot_matches(const struct fpm_scoreboard_proc_s *proc, unsigned long long key);
int fpm_request_trace_slot_key_matches(const struct fpm_scoreboard_proc_s *proc, unsigned long long key);
int fpm_request_trace_key_is_current_for_child(struct fpm_child_s *child, unsigned long long key);
#if defined(PHP_COROUTINE) && ZEND_DEBUG
unsigned int fpm_request_slowlog_state_selftest(void);
unsigned int fpm_request_context_owner_selftest(void);
unsigned int fpm_request_child_terminate_state_selftest(void);
unsigned int fpm_request_trace_grace_selftest(void);
unsigned int fpm_request_trace_context_selftest(void);
unsigned int fpm_request_trace_pending_selftest(void);
unsigned int fpm_request_timeout_slot_selftest(void);
unsigned int fpm_request_stage_name_selftest(void);
unsigned int fpm_request_proc_stage_selftest(void);
unsigned int fpm_request_connection_state_selftest(void);
int fpm_request_monitor_deferred_close_selftest(void);
#ifdef HAVE_TIMES
unsigned int fpm_request_cpu_slot_selftest(void);
#endif
#endif

void fpm_request_check_timed_out(struct fpm_child_s *child, struct timeval *tv, int terminate_timeout, int slowlog_timeout, int track_finished);
int fpm_request_trace_key_is_current(struct fpm_child_s *child, unsigned long long key);
int fpm_request_copy_trace_snapshot_for_child(struct fpm_child_s *child, unsigned long long key, fpm_request_trace_snapshot *snapshot);
int fpm_request_copy_trace_remote_context_for_child(struct fpm_child_s *child, unsigned long long key, fpm_request_trace_remote_context *remote_context);
enum fpm_request_mailbox_candidate_e {
	FPM_REQUEST_MAILBOX_TRACE = 1u << 0,
	FPM_REQUEST_MAILBOX_TERMINATE = 1u << 1
};
unsigned int fpm_request_pending_mailbox_peek_for(fcgi_request *request, unsigned long long request_key);
int fpm_request_trace_pending_publish_for_child(struct fpm_child_s *child, unsigned long long key);
void fpm_request_trace_pending_clear_for_child(struct fpm_child_s *child, unsigned long long key);
int fpm_request_trace_pending_take_for(fcgi_request *request, unsigned long long request_key);
int fpm_request_terminate_pending_publish_for_child(struct fpm_child_s *child, unsigned long long key);
int fpm_request_terminate_pending_take_for(fcgi_request *request, unsigned long long request_key);
int fpm_request_terminate_interrupt_pending_for(fcgi_request *request);
int fpm_request_terminate_was_triggered_for(fcgi_request *request);
int fpm_request_is_idle(struct fpm_child_s *child);
const char *fpm_request_get_stage_name(int stage);
int fpm_request_last_activity(struct fpm_child_s *child, struct timeval *tv);

enum fpm_request_stage_e {
	FPM_REQUEST_CREATING,
	FPM_REQUEST_ACCEPTING,
	FPM_REQUEST_READING_HEADERS,
	FPM_REQUEST_INFO,
	FPM_REQUEST_EXECUTING,
	FPM_REQUEST_END,
	FPM_REQUEST_FINISHED
};

#endif
