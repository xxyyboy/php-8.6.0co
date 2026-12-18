	/* (c) 2007,2008 Andrei Nigmatulin */
#include <limits.h>
#include <stdlib.h>
#ifdef HAVE_TIMES
#include <sys/times.h>
#endif

#include "fpm_config.h"

#include "php.h"
#include "fastcgi.h"
#include "fpm.h"
#include "fpm_php.h"
#include "SAPI.h"
#include "fpm_str.h"
#include "fpm_clock.h"
#include "fpm_conf.h"
#include "fpm_trace.h"
#include "fpm_php_trace.h"
#include "fpm_process_ctl.h"
#include "fpm_children.h"
#include "fpm_scoreboard.h"
#include "fpm_status.h"
#include "fpm_request.h"
#include "fpm_log.h"
#ifdef PHP_COROUTINE
#include "coro/php_coro.h"
#endif

#include "zlog.h"

static bool fpm_request_scoreboard_idle = false;
/* Entries of the built-in connection tracker: the request slot capacity a worker always had (2) plus one idle
 * keepalive that no longer owns a slot. Selftests build trackers of this size on the stack. A coroutine worker
 * with a larger pm.max_coroutines replaces the table through fpm_request_connections_prepare(). */
#define FPM_REQUEST_CONNECTION_STATE_COUNT 3

typedef struct {
	fcgi_request *request;
	bool busy;
	bool closed;
	bool accounting_invalid;
} fpm_request_connection_state;

static fpm_request_connection_state fpm_request_connections_inline[FPM_REQUEST_CONNECTION_STATE_COUNT];
static fpm_request_connection_state *fpm_request_connections = fpm_request_connections_inline;
static unsigned int fpm_request_connection_state_count = FPM_REQUEST_CONNECTION_STATE_COUNT;
static unsigned int fpm_request_busy_connection_count;
static bool fpm_request_connection_accounting_failed;
#ifdef ZEND_DEBUG
static bool fpm_request_debug_fail_next_keepalive_accounting;
#endif

/* Capacity of a tracker: the worker's own table has its run-time size, a caller-supplied one (selftests) the
 * built-in size. */
static unsigned int fpm_request_connection_capacity(const fpm_request_connection_state *states)
{
	return states == fpm_request_connections ? fpm_request_connection_state_count : FPM_REQUEST_CONNECTION_STATE_COUNT;
}

int fpm_request_connections_prepare(unsigned int active_slots)
{
	fpm_request_connection_state *table;
	unsigned int count;

	if (active_slots > FPM_MAX_COROUTINES) {
		return -1;
	}
	count = active_slots + 1 < FPM_REQUEST_CONNECTION_STATE_COUNT ? FPM_REQUEST_CONNECTION_STATE_COUNT : active_slots + 1;
	if (count <= fpm_request_connection_state_count) {
		return 0;
	}
	table = calloc(count, sizeof(*table));
	if (!table) {
		return -1;
	}
	fpm_request_connections = table;
	fpm_request_connection_state_count = count;
	return 0;
}

static void fpm_request_latch_connection_accounting_failure(void)
{
	fpm_request_connection_accounting_failed = true;
}

int fpm_request_connection_accounting_has_failed(void)
{
	return fpm_request_connection_accounting_failed;
}

static void fpm_request_fail_worker_connection_accounting(void)
{
	fpm_request_latch_connection_accounting_failure();
	fcgi_terminate();
}

enum {
	FPM_REQUEST_CONNECTION_NO_CHANGE = 0,
	FPM_REQUEST_CONNECTION_BECAME_BUSY = 1,
	FPM_REQUEST_CONNECTION_BECAME_IDLE = 2,
	FPM_REQUEST_CONNECTION_STATE_ERROR = -1
};

static fpm_request_connection_state *fpm_request_connection_state_find(
	fpm_request_connection_state *states, fcgi_request *request)
{
	unsigned int i;

	if (!states || !request) {
		return NULL;
	}
	for (i = 0; i < fpm_request_connection_capacity(states); i++) {
		if (states[i].request == request) {
			return &states[i];
		}
	}
	return NULL;
}

static int fpm_request_connection_accounting_is_valid(
	fpm_request_connection_state *states, unsigned int *busy_count)
{
	unsigned int i, observed_busy = 0;
	int valid = states != NULL && busy_count != NULL;

	if (!valid) {
		return 0;
	}
	for (i = 0; i < fpm_request_connection_capacity(states); i++) {
		unsigned int j;
		if (!states[i].request) {
			if (states[i].busy || states[i].closed || states[i].accounting_invalid) {
				valid = 0;
			}
			continue;
		}
		if (states[i].accounting_invalid || (states[i].closed && !states[i].busy)) {
			valid = 0;
		}
		if (states[i].busy) {
			observed_busy++;
		}
		for (j = i + 1; j < fpm_request_connection_capacity(states); j++) {
			if (states[j].request == states[i].request) {
				valid = 0;
			}
		}
	}
	if (observed_busy != *busy_count) {
		valid = 0;
	}
	if (!valid) {
		for (i = 0; i < fpm_request_connection_capacity(states); i++) {
			if (states[i].request) {
				states[i].accounting_invalid = true;
			}
		}
		if (states == fpm_request_connections && busy_count == &fpm_request_busy_connection_count) {
			fpm_request_latch_connection_accounting_failure();
		}
		return 0;
	}
	return 1;
}

#ifdef PHP_COROUTINE
static int fpm_request_legacy_connection_transition_is_safe(
	fpm_request_connection_state *states, unsigned int *busy_count)
{
	return fpm_request_connection_accounting_is_valid(states, busy_count) && *busy_count == 0;
}

static int fpm_request_legacy_connection_accepted_is_allowed(fcgi_request *request)
{
	return request != NULL;
}

static int fpm_request_legacy_reading_headers_is_allowed(fcgi_request *request)
{
	return request != NULL;
}
#endif

static fpm_request_connection_state *fpm_request_connection_state_get(
	fpm_request_connection_state *states, fcgi_request *request, int create)
{
	fpm_request_connection_state *state = fpm_request_connection_state_find(states, request);
	unsigned int i;

	if (state || !create || !request) {
		return state;
	}
	for (i = 0; i < fpm_request_connection_capacity(states); i++) {
		if (!states[i].request) {
			states[i].request = request;
			return &states[i];
		}
	}
	return NULL;
}

static int fpm_request_connection_mark_busy(fpm_request_connection_state *states,
	unsigned int *busy_count, fcgi_request *request)
{
	fpm_request_connection_state *state;

	if (!fpm_request_connection_accounting_is_valid(states, busy_count)) {
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	state = fpm_request_connection_state_get(states, request, 1);
	if (!state || state->closed || state->accounting_invalid) {
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	if (state->busy) {
		return FPM_REQUEST_CONNECTION_NO_CHANGE;
	}
	state->busy = true;
	(*busy_count)++;
	return *busy_count == 1 ? FPM_REQUEST_CONNECTION_BECAME_BUSY : FPM_REQUEST_CONNECTION_NO_CHANGE;
}

static int fpm_request_connection_mark_idle(fpm_request_connection_state *states,
	unsigned int *busy_count, fcgi_request *request)
{
	fpm_request_connection_state *state;

	if (!fpm_request_connection_accounting_is_valid(states, busy_count)) {
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	state = fpm_request_connection_state_get(states, request, 1);
	if (!state || state->closed || state->accounting_invalid) {
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	if (!state->busy) {
		return FPM_REQUEST_CONNECTION_NO_CHANGE;
	}
	if (!*busy_count) {
		state->accounting_invalid = true;
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	state->busy = false;
	(*busy_count)--;
	return *busy_count == 0 ? FPM_REQUEST_CONNECTION_BECAME_IDLE : FPM_REQUEST_CONNECTION_NO_CHANGE;
}

static int fpm_request_connection_close(fpm_request_connection_state *states,
	unsigned int *busy_count, fcgi_request *request, int defer_busy_release)
{
	fpm_request_connection_state *state;
	int was_busy;

	if (!states || !busy_count) {
		return FPM_REQUEST_CONNECTION_NO_CHANGE;
	}
	if (!fpm_request_connection_accounting_is_valid(states, busy_count)) {
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	state = fpm_request_connection_state_find(states, request);
	if (!state) {
		return FPM_REQUEST_CONNECTION_NO_CHANGE;
	}
	if (defer_busy_release && state->busy) {
		state->closed = true;
		return FPM_REQUEST_CONNECTION_NO_CHANGE;
	}
	was_busy = state->busy;
	if (was_busy) {
		if (!*busy_count) {
			state->closed = true;
			return FPM_REQUEST_CONNECTION_STATE_ERROR;
		}
		(*busy_count)--;
	}
	memset(state, 0, sizeof(*state));
	return was_busy && *busy_count == 0
		? FPM_REQUEST_CONNECTION_BECAME_IDLE : FPM_REQUEST_CONNECTION_NO_CHANGE;
}

static int fpm_request_connection_complete_closed(fpm_request_connection_state *states,
	unsigned int *busy_count, fcgi_request *request)
{
	fpm_request_connection_state *state = fpm_request_connection_state_find(states, request);

	if (!states || !busy_count) {
		return FPM_REQUEST_CONNECTION_NO_CHANGE;
	}
	if (!fpm_request_connection_accounting_is_valid(states, busy_count)) {
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	state = fpm_request_connection_state_find(states, request);
	if (!state) {
		return FPM_REQUEST_CONNECTION_NO_CHANGE;
	}
	if (!state->closed) {
		return FPM_REQUEST_CONNECTION_NO_CHANGE;
	}
	return fpm_request_connection_close(states, busy_count, request, 0);
}

static void fpm_request_scoreboard_connection_edge_deltas(int edge, int *idle_delta, int *active_delta)
{
	if (idle_delta) {
		*idle_delta = 0;
	}
	if (active_delta) {
		*active_delta = 0;
	}
	if (edge == FPM_REQUEST_CONNECTION_BECAME_BUSY && fpm_request_scoreboard_idle) {
		if (idle_delta) *idle_delta = -1;
		if (active_delta) *active_delta = 1;
		fpm_request_scoreboard_idle = false;
	} else if (edge == FPM_REQUEST_CONNECTION_BECAME_IDLE && !fpm_request_scoreboard_idle) {
		if (idle_delta) *idle_delta = 1;
		if (active_delta) *active_delta = -1;
		fpm_request_scoreboard_idle = true;
	}
}

static void fpm_request_scoreboard_apply_connection_edge(int edge)
{
	int idle_delta, active_delta;

	fpm_request_scoreboard_connection_edge_deltas(edge, &idle_delta, &active_delta);
	fpm_scoreboard_update_commit(idle_delta, active_delta, 0, 0, 0, 0, 0, 0,
		FPM_SCOREBOARD_ACTION_INC, NULL);
}

static void fpm_request_scoreboard_update_connection_edge(int edge)
{
	if ((edge != FPM_REQUEST_CONNECTION_BECAME_BUSY && edge != FPM_REQUEST_CONNECTION_BECAME_IDLE)
		|| !fpm_scoreboard_get()) {
		return;
	}
	fpm_scoreboard_update_begin(NULL);
	fpm_request_scoreboard_apply_connection_edge(edge);
}

#ifdef PHP_COROUTINE
static int fpm_request_trace_grace_expired(const struct timeval *now, const struct timeval *requested_at, int grace_seconds)
{
	struct timeval elapsed;

	if (!now || !requested_at || !requested_at->tv_sec
		|| now->tv_sec < requested_at->tv_sec
		|| (now->tv_sec == requested_at->tv_sec && now->tv_usec < requested_at->tv_usec)) {
		return 0;
	}
	if (grace_seconds <= 0) {
		return 1;
	}
	timersub(now, requested_at, &elapsed);
	return elapsed.tv_sec >= grace_seconds;
}
#endif

#if defined(PHP_COROUTINE) && ZEND_DEBUG
unsigned int fpm_request_trace_grace_selftest(void)
{
	struct timeval requested_at = {50, 500000};
	struct timeval now = {51, 499999};
	unsigned int result = 0;

	if (!fpm_request_trace_grace_expired(&now, &requested_at, 1)) {
		result |= 1u << 0;
	}
	now.tv_usec = 500000;
	if (fpm_request_trace_grace_expired(&now, &requested_at, 1)) {
		result |= 1u << 1;
	}
	if (fpm_request_trace_grace_expired(&requested_at, &requested_at, 0)) {
		result |= 1u << 2;
	}
	now.tv_sec = 50;
	now.tv_usec = 499999;
	if (!fpm_request_trace_grace_expired(&now, &requested_at, 0)) {
		result |= 1u << 3;
	}
	return result;
}
#endif

/* Slot count of a stack-built proc in selftests. */
#define FPM_REQUEST_SELFTEST_SLOTS FPM_SCOREBOARD_REQUEST_SLOTS_MIN
/* "no slot" value for the unsigned slot indexes below. */
#define FPM_REQUEST_SLOT_NONE UINT_MAX

typedef struct {
	fcgi_request *request;
	unsigned long long key;
	unsigned int slot;
	/* Slot count of the proc this context was registered against; indexes below it are valid. */
	unsigned int slot_count;
	uint64_t owner_coroutine_id;
	bool shutdown_complete;
	bool admission_invalid;
#ifdef PHP_COROUTINE
	zend_atomic_bool *vm_interrupt;
	unsigned long long trace_pending_key;
	unsigned long long terminate_pending_key;
	unsigned long long terminate_triggered_key;
	unsigned int trace_interrupt_count;
	bool executing;
#endif
#if ZEND_DEBUG
	fpm_request_trace_snapshot trace_test_snapshot;
	bool trace_test_snapshot_valid;
#endif
} fpm_request_context;

/* One context per request slot of this worker's pool. The table is allocated on first use, with the slot
 * count of the proc the first request registers against (fpm_request_context_register()). */
static fpm_request_context *fpm_request_contexts;
static unsigned int fpm_request_context_capacity;
static unsigned long long fpm_request_next_key;

/* Make sure the context table can hold `count` contexts. It is sized once per process; a later, larger
 * request does not resize it (a worker only ever serves one pool). */
static bool fpm_request_contexts_ensure(unsigned int count)
{
	fpm_request_context *table;

	if (fpm_request_context_capacity) {
		return fpm_request_context_capacity >= count;
	}
	if (count < FPM_REQUEST_SELFTEST_SLOTS) {
		count = FPM_REQUEST_SELFTEST_SLOTS;
	}
	table = calloc(count, sizeof(*table));
	if (!table) {
		return false;
	}
	fpm_request_contexts = table;
	fpm_request_context_capacity = count;
	return true;
}

/* Give a proc that does not own shared request slots (selftests, copies) a caller-owned slot array. */
#if ZEND_DEBUG
static void fpm_request_proc_use_slots(struct fpm_scoreboard_proc_s *proc,
	struct fpm_scoreboard_request_s *slots, unsigned int count)
{
	proc->request_slots = slots;
	proc->request_slot_count = count;
}

/* Same for a child built on the stack (selftests): point its per-request state tables at caller-owned arrays. */
static void fpm_request_child_use_local_states(struct fpm_child_s *child,
	struct fpm_child_terminate_state_s *terminate_states, struct fpm_child_slowlog_state_s *slowlog_states,
	unsigned int count)
{
	child->terminate_states = terminate_states;
	child->slowlog_states = slowlog_states;
	child->request_slot_count = count;
	memset(terminate_states, 0, sizeof(*terminate_states) * count);
	memset(slowlog_states, 0, sizeof(*slowlog_states) * count);
}
#endif

static int fpm_request_allocate_generation_key(unsigned long long *counter, unsigned long long *key)
{
	if (!counter || !key || *counter == ULLONG_MAX) {
		return 0;
	}
	*counter += 1;
	*key = *counter;
	return 1;
}

static struct fpm_scoreboard_request_s *fpm_request_context_slot(fcgi_request *request, struct fpm_scoreboard_proc_s *proc);

static fpm_request_context *fpm_request_context_find(fcgi_request *request)
{
	unsigned int i;
	if (!request) {
		return NULL;
	}
	for (i = 0; i < fpm_request_context_capacity; i++) {
		if (fpm_request_contexts[i].request == request) {
			return &fpm_request_contexts[i];
		}
	}
	return NULL;
}

#ifdef PHP_COROUTINE
static void (*fpm_request_previous_interrupt_function)(zend_execute_data *execute_data);
static bool fpm_request_interrupt_function_active;

static fpm_request_context *fpm_request_context_find_owner(uint64_t owner_id)
{
	unsigned int i;
	if (!owner_id) {
		return NULL;
	}
	for (i = 0; i < fpm_request_context_capacity; i++) {
		if (fpm_request_contexts[i].request
			&& fpm_request_contexts[i].owner_coroutine_id == owner_id
			&& (fpm_request_contexts[i].trace_pending_key || fpm_request_contexts[i].terminate_pending_key)) {
			return &fpm_request_contexts[i];
		}
	}
	return NULL;
}

static int fpm_request_trace_mark_pending(fpm_request_context *context, unsigned long long key)
{
	if (!context || !key || context->key != key || !context->executing || !context->vm_interrupt) {
		return 0;
	}
	if (context->trace_pending_key && context->trace_pending_key != key) {
		return 0;
	}
	context->trace_pending_key = key;
	zend_atomic_bool_store_ex(context->vm_interrupt, true);
	return 1;
}

static void fpm_request_interrupt_function(zend_execute_data *execute_data)
{
	fpm_request_context *context = fpm_request_context_find_owner(php_coro_current_id());
	bool terminate = context && context->terminate_pending_key == context->key && context->executing;

	if (terminate) {
		context->terminate_pending_key = 0;
		context->terminate_triggered_key = context->key;
	} else if (context && context->trace_pending_key == context->key && context->executing) {
		context->trace_pending_key = 0;
		context->trace_interrupt_count++;
		if (fpm_scoreboard_get()) {
			(void) fpm_request_capture_trace_snapshot_for(context->request);
#if ZEND_DEBUG
		} else {
			context->trace_test_snapshot_valid = fpm_request_capture_trace_snapshot(&context->trace_test_snapshot, context->key) > 0;
#endif
		}
	}
	if (fpm_request_previous_interrupt_function) {
		fpm_request_previous_interrupt_function(execute_data);
	}
	if (terminate) {
		zend_bailout();
	}
}
#endif

static void fpm_request_trace_snapshot_clear_for_key(struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	fpm_scoreboard_trace_snapshot_clear_for_key(proc, key);
}

static const struct fpm_scoreboard_request_s *fpm_request_trace_snapshot_slot(
	const struct fpm_scoreboard_proc_s *proc, unsigned long long key, unsigned int *slot_index)
{
	unsigned int i;

	if (!proc || !key || !proc->request_slots) {
		return NULL;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		const struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key) {
			if (slot_index) {
				*slot_index = i;
			}
			return slot;
		}
	}
	return NULL;
}

static void fpm_request_trace_remote_context_clear_for_key(struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	unsigned int i;

	if (!proc || !key || !proc->request_slots) {
		return;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key && slot->trace_remote_context_key == key) {
			slot->trace_remote_context_key = 0;
			slot->trace_remote_current_execute_data = 0;
			slot->trace_remote_path_translated = 0;
			return;
		}
	}
}

static int fpm_request_trace_remote_context_copy_proc(const struct fpm_scoreboard_proc_s *proc,
	unsigned long long key, fpm_request_trace_remote_context *remote_context)
{
	unsigned int i;

	if (!proc || !key || !remote_context || !proc->request_slots) {
		return 0;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		const struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key && slot->request_stage == FPM_REQUEST_EXECUTING
			&& slot->trace_remote_context_key == key
			&& slot->trace_remote_current_execute_data && slot->trace_remote_path_translated) {
			remote_context->current_execute_data = slot->trace_remote_current_execute_data;
			remote_context->path_translated = slot->trace_remote_path_translated;
			return 1;
		}
	}
	return 0;
}

static int fpm_request_trace_snapshot_publish_proc(struct fpm_scoreboard_proc_s *proc, unsigned long long key, const fpm_request_trace_snapshot *snapshot)
{
	unsigned int slot_index;
	const struct fpm_scoreboard_request_s *slot = fpm_request_trace_snapshot_slot(proc, key, &slot_index);
	fpm_request_trace_snapshot *slot_snapshot;

	if (!proc || !proc->trace_snapshot || !slot || slot->request_stage != FPM_REQUEST_EXECUTING
		|| !key || !snapshot || snapshot->request_key != key
		|| snapshot->frame_count > FPM_REQUEST_TRACE_MAX_FRAMES) {
		return 0;
	}
	slot_snapshot = (fpm_request_trace_snapshot *) ((char *) proc->trace_snapshot
		+ (size_t) slot_index * proc->trace_snapshot_stride);
	memcpy(slot_snapshot, snapshot, sizeof(*slot_snapshot));
	proc->request_slots[slot_index].trace_snapshot_key = key;
	proc->request_slots[slot_index].trace_snapshot_valid = 1;
	return 1;
}

static int fpm_request_trace_snapshot_copy_proc(const struct fpm_scoreboard_proc_s *proc, unsigned long long key, fpm_request_trace_snapshot *snapshot)
{
	unsigned int slot_index;
	const struct fpm_scoreboard_request_s *slot = fpm_request_trace_snapshot_slot(proc, key, &slot_index);
	const fpm_request_trace_snapshot *slot_snapshot;

	if (!proc || !proc->trace_snapshot || !slot || !key || !snapshot
		|| !slot->trace_snapshot_valid || slot->trace_snapshot_key != key
		|| slot->request_stage != FPM_REQUEST_EXECUTING) {
		return 0;
	}
	slot_snapshot = (const fpm_request_trace_snapshot *) ((const char *) proc->trace_snapshot
		+ (size_t) slot_index * proc->trace_snapshot_stride);
	return fpm_request_trace_snapshot_copy_keyed(slot_snapshot, key, snapshot);
}

static int fpm_request_trace_snapshot_copy_context(const fpm_request_context *context, const struct fpm_scoreboard_proc_s *proc, unsigned long long key, fpm_request_trace_snapshot *snapshot)
{
	const struct fpm_scoreboard_request_s *slot;

	if (!context || !context->request || !proc || !key || context->key != key
		|| !proc->request_slots || context->slot >= proc->request_slot_count) {
		return 0;
	}
	slot = &proc->request_slots[context->slot];
	if (!slot->used || slot->key != key || slot->request_stage != FPM_REQUEST_EXECUTING) {
		return 0;
	}
	return fpm_request_trace_snapshot_copy_proc(proc, key, snapshot);
}

static fpm_request_context *fpm_request_context_register(fcgi_request *request, struct fpm_scoreboard_proc_s *proc)
{
	unsigned int i, slot_index = FPM_REQUEST_SLOT_NONE;
	unsigned long long key;
	fpm_request_context *context = fpm_request_context_find(request);

	if (!request || !proc || !proc->request_slots || !proc->request_slot_count
		|| !fpm_request_contexts_ensure(proc->request_slot_count)) {
		return NULL;
	}
	if (context) {
		context->admission_invalid = true;
		return NULL;
	}
	if (!context) {
		for (i = 0; i < fpm_request_context_capacity; i++) {
			if (!fpm_request_contexts[i].request) {
				context = &fpm_request_contexts[i];
				break;
			}
		}
	}
	if (!context) {
		return NULL;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		if (!proc->request_slots[i].used) {
			slot_index = i;
			break;
		}
	}
	if (slot_index == FPM_REQUEST_SLOT_NONE
		|| !fpm_request_allocate_generation_key(&fpm_request_next_key, &key)) {
		return NULL;
	}
	context->request = request;
	context->key = key;
	context->slot = slot_index;
	context->slot_count = proc->request_slot_count;
	context->shutdown_complete = false;
	context->admission_invalid = false;
#ifdef PHP_COROUTINE
	context->owner_coroutine_id = php_coro_current_id();
	context->vm_interrupt = &EG(vm_interrupt);
#endif
	proc->request_slots[slot_index].used = 1;
	proc->request_slots[slot_index].key = context->key;
	proc->request_slots[slot_index].request_stage = FPM_REQUEST_READING_HEADERS;
	proc->request_slots[slot_index].memory_peak = 0;
	proc->request_slots[slot_index].memory_peak_valid = 0;
	proc->request_slots[slot_index].trace_pending = 0;
	proc->request_slots[slot_index].trace_pending_key = 0;
	proc->request_slots[slot_index].trace_remote_context_key = 0;
	proc->request_slots[slot_index].trace_remote_current_execute_data = 0;
	proc->request_slots[slot_index].trace_remote_path_translated = 0;
	proc->request_slots[slot_index].terminate_pending = 0;
	proc->request_slots[slot_index].terminate_pending_key = 0;
	return context;
}

static int fpm_request_context_slot_matches(const fpm_request_context *context,
	const struct fpm_scoreboard_request_s *slot)
{
	return context && context->key && context->slot < context->slot_count
		&& slot && slot->used && slot->key == context->key;
}

static struct fpm_scoreboard_request_s *fpm_request_context_slot(fcgi_request *request, struct fpm_scoreboard_proc_s *proc)
{
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_request_s *slot;

	if (!context || !proc || !proc->request_slots || context->slot >= proc->request_slot_count) {
		return NULL;
	}
	slot = &proc->request_slots[context->slot];
	return fpm_request_context_slot_matches(context, slot) ? slot : NULL;
}

static int fpm_request_slot_store_memory_peak(struct fpm_scoreboard_request_s *slot,
	unsigned long long key, size_t memory_peak)
{
#if defined(PHP_COROUTINE) && !defined(ZTS)
	(void) slot;
	(void) key;
	(void) memory_peak;
	return 0;
#else
	if (!slot || !key || !slot->used || slot->key != key) {
		return 0;
	}
	slot->memory_peak = memory_peak;
	slot->memory_peak_valid = 1;
	return 1;
#endif
}

#ifdef HAVE_TIMES
static void fpm_request_cpu_invalidate_slots(struct fpm_scoreboard_proc_s *proc)
{
	unsigned int i;

	if (!proc || !proc->request_slots) {
		return;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		if (proc->request_slots[i].used) {
			proc->request_slots[i].request_cpu_eligible = 0;
			proc->request_slots[i].request_cpu_valid = 0;
		}
	}
}

static void fpm_request_cpu_slot_begin(struct fpm_scoreboard_proc_s *proc,
	struct fpm_scoreboard_request_s *slot, unsigned long long key, const struct tms *cpu)
{
	unsigned int i, used = 0;

	if (!proc || !slot || !cpu || !key || !slot->used || slot->key != key) {
		return;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		if (proc->request_slots[i].used) {
			used++;
		}
	}
	if (used != 1) {
		fpm_request_cpu_invalidate_slots(proc);
		return;
	}
	slot->cpu_accepted = *cpu;
	memset(&slot->request_cpu, 0, sizeof(slot->request_cpu));
	slot->request_cpu_eligible = 1;
	slot->request_cpu_valid = 0;
}

static int fpm_request_cpu_slot_finish(struct fpm_scoreboard_request_s *slot,
	unsigned long long key, const struct tms *cpu)
{
	if (!slot || !cpu || !key || !slot->used || slot->key != key || !slot->request_cpu_eligible) {
		return 0;
	}
	slot->request_cpu.tms_utime = cpu->tms_utime - slot->cpu_accepted.tms_utime;
	slot->request_cpu.tms_stime = cpu->tms_stime - slot->cpu_accepted.tms_stime;
	slot->request_cpu.tms_cutime = cpu->tms_cutime - slot->cpu_accepted.tms_cutime;
	slot->request_cpu.tms_cstime = cpu->tms_cstime - slot->cpu_accepted.tms_cstime;
	slot->request_cpu_eligible = 0;
	slot->request_cpu_valid = 1;
	return 1;
}
#endif

static int fpm_request_response_close_mark_ending(fpm_request_context *context,
	struct fpm_scoreboard_request_s *slot, const struct timeval *now)
{
	if (!context || !slot || !now || context->shutdown_complete || !context->key
		|| !slot->used || slot->key != context->key || slot->request_stage != FPM_REQUEST_EXECUTING) {
		return 0;
	}
	slot->request_stage = FPM_REQUEST_END;
	slot->tv = *now;
	return 1;
}

static int fpm_request_response_close_is_deferred(const fpm_request_context *context,
	const struct fpm_scoreboard_request_s *slot)
{
	return context && slot && !context->shutdown_complete
		&& (slot->request_stage == FPM_REQUEST_EXECUTING || slot->request_stage == FPM_REQUEST_END);
}

static int fpm_request_slot_mark_shutdown_started(fpm_request_context *context,
	struct fpm_scoreboard_request_s *slot, const struct timeval *now)
{
	if (!context || !slot || !now || !context->key || context->shutdown_complete
		|| !slot->used || slot->key != context->key || slot->request_stage != FPM_REQUEST_END) {
		return 0;
	}
	if (!slot->shutdown_started) {
		slot->shutdown_started_at = *now;
		slot->shutdown_started = 1;
	}
	return 1;
}

static int fpm_request_slot_mark_shutdown_complete(fpm_request_context *context,
	struct fpm_scoreboard_request_s *slot, const struct timeval *now)
{
	if (!context || !slot || !now || !context->key || context->shutdown_complete
		|| !slot->used || slot->key != context->key || !slot->shutdown_started
		|| slot->request_stage != FPM_REQUEST_END) {
		return 0;
	}
	context->shutdown_complete = true;
	slot->request_stage = FPM_REQUEST_FINISHED;
	slot->tv = *now;
	timersub(now, &slot->accepted, &slot->duration);
	return 1;
}

#ifdef PHP_COROUTINE
static int fpm_request_context_owner_matches(const fpm_request_context *context, uint64_t owner_id)
{
	return context && context->owner_coroutine_id && owner_id
		&& context->owner_coroutine_id == owner_id;
}
#endif

static int fpm_request_context_connection_matches(const fpm_request_context *context,
	fpm_request_connection_state *states, unsigned int *busy_count, int allow_closed)
{
	fpm_request_connection_state *state;

	if (!context || !context->request || !states || !busy_count
		|| !fpm_request_connection_accounting_is_valid(states, busy_count)) {
		return 0;
	}
	state = fpm_request_connection_state_find(states, context->request);
	return state && state->busy && !state->accounting_invalid && (allow_closed || !state->closed);
}

static int fpm_request_context_owner_is_current_for(fcgi_request *request,
	int require_context, const char *operation)
{
	fpm_request_context *context = fpm_request_context_find(request);

#ifdef PHP_COROUTINE
	if (!request || (!context && require_context)
		|| (context && !fpm_request_context_owner_matches(context, php_coro_current_id()))) {
		fpm_request_fail_worker_connection_accounting();
		zlog(ZLOG_ALERT, "refusing FPM %s from a non-owner coroutine or without its request context", operation);
		return 0;
	}
#else
	(void) require_context;
#endif
	if (context) {
		struct fpm_scoreboard_proc_s *proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
		int slot_matches = proc && proc->request_slots && context->slot < proc->request_slot_count
			&& fpm_request_context_slot_matches(context, &proc->request_slots[context->slot]);
		if (proc) {
			fpm_scoreboard_proc_release(proc);
		}
		if (!slot_matches || !fpm_request_context_connection_matches(context,
			fpm_request_connections, &fpm_request_busy_connection_count, 1)) {
			fpm_request_fail_worker_connection_accounting();
			zlog(ZLOG_ALERT, "refusing FPM %s with stale request generation or connection state", operation);
			return 0;
		}
	}
#ifndef PHP_COROUTINE
	(void) request;
#endif
	(void) operation;
	return 1;
}

static int fpm_request_context_matches_reading_headers(fcgi_request *request, struct fpm_scoreboard_proc_s *proc)
{
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_request_s *slot = fpm_request_context_slot(request, proc);

	return context && context->key && !context->admission_invalid
		&& slot && slot->request_stage == FPM_REQUEST_READING_HEADERS;
}

static void fpm_request_context_remove(fcgi_request *request, struct fpm_scoreboard_proc_s *proc)
{
	fpm_request_context *context = fpm_request_context_find(request);
	if (!context) {
		return;
	}
	if (proc) {
		fpm_request_trace_snapshot_clear_for_key(proc, context->key);
		fpm_request_trace_remote_context_clear_for_key(proc, context->key);
		if (proc->request_slots && context->slot < proc->request_slot_count
			&& proc->request_slots[context->slot].used && proc->request_slots[context->slot].key == context->key) {
			memset(&proc->request_slots[context->slot], 0, sizeof(proc->request_slots[context->slot]));
		}
	}
	memset(context, 0, sizeof(*context));
}

static void fpm_request_sync_proc_stage_from_slots(struct fpm_scoreboard_proc_s *proc,
	enum fpm_request_stage_e fallback_stage);

static int fpm_request_complete_connection_then_remove_context(
	fpm_request_connection_state *states, unsigned int *busy_count,
	fcgi_request *request, struct fpm_scoreboard_proc_s *proc)
{
	fpm_request_context *context = fpm_request_context_find(request);
	int connection_edge;

	if (context && (!proc || !fpm_request_context_slot(request, proc)
		|| !fpm_request_context_connection_matches(context, states, busy_count, 1))) {
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	connection_edge = fpm_request_connection_complete_closed(states, busy_count, request);
	if (connection_edge == FPM_REQUEST_CONNECTION_STATE_ERROR) {
		return connection_edge;
	}
	if (proc) {
		enum fpm_request_stage_e fallback_stage = proc->request_stage;
		fpm_request_context_remove(request, proc);
		fpm_request_sync_proc_stage_from_slots(proc, fallback_stage);
	}
	return connection_edge;
}

#ifdef PHP_COROUTINE
static int fpm_request_defer_connection_close_for_monitor(fpm_request_context *context,
	fpm_request_connection_state *states, unsigned int *busy_count, fcgi_request *request)
{
	fpm_request_connection_state *state;
	int edge;

	if (!context || context->request != request
		|| !fpm_request_context_connection_matches(context, states, busy_count, 1)) {
		return 0;
	}
	edge = fpm_request_connection_close(states, busy_count, request, 1);
	state = fpm_request_connection_state_find(states, request);
	return edge != FPM_REQUEST_CONNECTION_STATE_ERROR && state && state->busy && state->closed;
}

static int fpm_request_defer_closed_reading_request_for_monitor(fcgi_request *request)
{
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_proc_s *proc;
	struct fpm_scoreboard_request_s *slot;
	int deferred;

	if (!request || !context || fpm_request_context_owner_matches(context, php_coro_current_id())
		|| !fcgi_is_closed(request)) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (!proc) {
		return 0;
	}
	slot = fpm_request_context_slot(request, proc);
	if (!slot || slot->request_stage != FPM_REQUEST_READING_HEADERS || context->executing) {
		fpm_scoreboard_proc_release(proc);
		return 0;
	}
	deferred = fpm_request_defer_connection_close_for_monitor(context,
		fpm_request_connections, &fpm_request_busy_connection_count, request);
	fpm_scoreboard_proc_release(proc);
	return deferred;
}
#endif

static int fpm_request_close_connection_before_context_cleanup(
	fpm_request_connection_state *states, unsigned int *busy_count,
	fcgi_request *request, struct fpm_scoreboard_proc_s *proc, const struct timeval *now)
{
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_request_s *slot = fpm_request_context_slot(request, proc);
	int defer_connection_release = fpm_request_response_close_is_deferred(context, slot);
	int connection_edge;

	if (!states || !busy_count || !proc || !now) {
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	if (context && (!slot || !fpm_request_context_connection_matches(context, states, busy_count, 1))) {
		return FPM_REQUEST_CONNECTION_STATE_ERROR;
	}
	connection_edge = fpm_request_connection_close(states, busy_count, request, defer_connection_release);
	if (connection_edge == FPM_REQUEST_CONNECTION_STATE_ERROR) {
		return connection_edge;
	}
	if (fpm_request_response_close_mark_ending(context, slot, now)) {
		proc->tv = *now;
	} else if (!defer_connection_release) {
		proc->tv = *now;
		fpm_request_context_remove(request, proc);
	}
	return connection_edge;
}

static const char *requests_stages[] = {
	[FPM_REQUEST_CREATING]        = "Creating",
	[FPM_REQUEST_ACCEPTING]       = "Idle",
	[FPM_REQUEST_READING_HEADERS] = "Reading headers",
	[FPM_REQUEST_INFO]            = "Getting request information",
	[FPM_REQUEST_EXECUTING]       = "Running",
	[FPM_REQUEST_END]             = "Ending",
	[FPM_REQUEST_FINISHED]        = "Finishing",
};

const char *fpm_request_get_stage_name(int stage) {
	const size_t stage_count = sizeof(requests_stages) / sizeof(requests_stages[0]);

	if (stage < FPM_REQUEST_CREATING || (size_t) stage >= stage_count || !requests_stages[stage]) {
		return "Unknown";
	}
	return requests_stages[stage];
}

static int fpm_request_clear_proc_request_info_if_unoccupied(struct fpm_scoreboard_proc_s *proc)
{
	unsigned int i;

	if (!proc) {
		return 0;
	}
	for (i = 0; proc->request_slots && i < proc->request_slot_count; i++) {
		if (proc->request_slots[i].used) {
			return 0;
		}
	}
	proc->request_uri[0] = '\0';
	proc->request_method[0] = '\0';
	proc->script_filename[0] = '\0';
	proc->query_string[0] = '\0';
	proc->auth_user[0] = '\0';
	proc->content_length = 0;
	return 1;
}

static void fpm_request_sync_proc_stage_from_slots(struct fpm_scoreboard_proc_s *proc,
	enum fpm_request_stage_e fallback_stage)
{
	struct fpm_scoreboard_request_s *selected = NULL;
	unsigned int i, used = 0;

	for (i = 0; proc->request_slots && i < proc->request_slot_count; i++) {
		if (proc->request_slots[i].used) {
			selected = &proc->request_slots[i];
			used++;
		}
	}
	if (used == 0) {
		proc->request_stage = fallback_stage;
	} else if (used == 1) {
		proc->request_stage = selected->request_stage;
	} else {
		proc->request_stage = (enum fpm_request_stage_e) (FPM_REQUEST_FINISHED + 1);
	}
}

#if defined(PHP_COROUTINE) && ZEND_DEBUG
unsigned int fpm_request_stage_name_selftest(void)
{
	unsigned int result = 0;

	if (!strcmp(fpm_request_get_stage_name(FPM_REQUEST_CREATING), "Creating")
		&& !strcmp(fpm_request_get_stage_name(FPM_REQUEST_FINISHED), "Finishing")) {
		result |= 1u << 0;
	}
	if (!strcmp(fpm_request_get_stage_name(-1), "Unknown")) {
		result |= 1u << 1;
	}
	if (!strcmp(fpm_request_get_stage_name(FPM_REQUEST_FINISHED + 1), "Unknown")) {
		result |= 1u << 2;
	}
	return result;
}

unsigned int fpm_request_proc_stage_selftest(void)
{
	struct fpm_scoreboard_proc_s proc = {0};
	struct fpm_scoreboard_request_s proc_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	fpm_request_proc_use_slots(&proc, proc_slots, FPM_REQUEST_SELFTEST_SLOTS);
	unsigned int result = 0;

	fpm_request_sync_proc_stage_from_slots(&proc, FPM_REQUEST_ACCEPTING);
	if (proc.request_stage == FPM_REQUEST_ACCEPTING) {
		result |= 1u << 0;
	}
	proc.request_slots[0].used = 1;
	proc.request_slots[0].request_stage = FPM_REQUEST_EXECUTING;
	fpm_request_sync_proc_stage_from_slots(&proc, FPM_REQUEST_FINISHED);
	if (proc.request_stage == FPM_REQUEST_EXECUTING) {
		result |= 1u << 1;
	}
	proc.request_slots[1].used = 1;
	proc.request_slots[1].request_stage = FPM_REQUEST_END;
	fpm_request_sync_proc_stage_from_slots(&proc, FPM_REQUEST_FINISHED);
	if (proc.request_stage == FPM_REQUEST_FINISHED + 1
		&& proc.request_slots[0].request_stage == FPM_REQUEST_EXECUTING
		&& proc.request_slots[1].request_stage == FPM_REQUEST_END) {
		result |= 1u << 2;
	}
	proc.request_slots[1].request_stage = FPM_REQUEST_FINISHED;
	fpm_request_sync_proc_stage_from_slots(&proc, FPM_REQUEST_FINISHED);
	if (proc.request_stage == FPM_REQUEST_FINISHED + 1
		&& proc.request_slots[0].request_stage == FPM_REQUEST_EXECUTING) {
		result |= 1u << 3;
	}
	proc.request_slots[1].used = 0;
	fpm_request_sync_proc_stage_from_slots(&proc, FPM_REQUEST_FINISHED);
	if (proc.request_stage == FPM_REQUEST_EXECUTING) {
		result |= 1u << 4;
	}
	proc.request_slots[0].used = 0;
	fpm_request_sync_proc_stage_from_slots(&proc, FPM_REQUEST_ACCEPTING);
	if (proc.request_stage == FPM_REQUEST_ACCEPTING) {
		result |= 1u << 5;
	}
	strlcpy(proc.request_uri, "/old.php?stale=1", sizeof(proc.request_uri));
	strlcpy(proc.request_method, "GET", sizeof(proc.request_method));
	strlcpy(proc.script_filename, "/srv/old.php", sizeof(proc.script_filename));
	strlcpy(proc.query_string, "stale=1", sizeof(proc.query_string));
	strlcpy(proc.auth_user, "old-user", sizeof(proc.auth_user));
	proc.content_length = 17;
	if (fpm_request_clear_proc_request_info_if_unoccupied(&proc)
		&& !proc.request_uri[0] && !proc.request_method[0] && !proc.script_filename[0]
		&& !proc.query_string[0] && !proc.auth_user[0] && proc.content_length == 0) {
		result |= 1u << 6;
	}
	proc.request_slots[0].used = 1;
	strlcpy(proc.request_uri, "/active.php?keep=1", sizeof(proc.request_uri));
	proc.content_length = 23;
	if (!fpm_request_clear_proc_request_info_if_unoccupied(&proc)
		&& !strcmp(proc.request_uri, "/active.php?keep=1") && proc.content_length == 23) {
		result |= 1u << 7;
	}
	return result;
}

#ifdef HAVE_TIMES
unsigned int fpm_request_cpu_slot_selftest(void)
{
	struct fpm_scoreboard_proc_s proc = {0};
	struct fpm_scoreboard_request_s proc_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	fpm_request_proc_use_slots(&proc, proc_slots, FPM_REQUEST_SELFTEST_SLOTS);
	struct fpm_scoreboard_request_s *slot;
	struct tms cpu_start = {0}, cpu_end = {0};
	unsigned int result = 0;

	slot = &proc.request_slots[0];
	slot->used = 1;
	slot->key = 11;
	cpu_start.tms_utime = 10;
	cpu_start.tms_stime = 4;
	cpu_start.tms_cutime = 2;
	cpu_start.tms_cstime = 1;
	cpu_end.tms_utime = 35;
	cpu_end.tms_stime = 9;
	cpu_end.tms_cutime = 5;
	cpu_end.tms_cstime = 3;
	fpm_request_cpu_slot_begin(&proc, slot, 11, &cpu_start);
	if (slot->request_cpu_eligible && !slot->request_cpu_valid
		&& !fpm_request_cpu_slot_finish(slot, 12, &cpu_end)
		&& !slot->request_cpu_valid
		&& fpm_request_cpu_slot_finish(slot, 11, &cpu_end)
		&& slot->request_cpu_valid && !slot->request_cpu_eligible
		&& slot->request_cpu.tms_utime == 25 && slot->request_cpu.tms_stime == 5
		&& slot->request_cpu.tms_cutime == 3 && slot->request_cpu.tms_cstime == 2) {
		result |= 1u << 0;
	}

	proc.request_slots[1].used = 1;
	proc.request_slots[1].key = 22;
	fpm_request_cpu_slot_begin(&proc, &proc.request_slots[1], 22, &cpu_start);
	if (!slot->request_cpu_eligible && !slot->request_cpu_valid
		&& !proc.request_slots[1].request_cpu_eligible && !proc.request_slots[1].request_cpu_valid
		&& !fpm_request_cpu_slot_finish(slot, 11, &cpu_end)
		&& !fpm_request_cpu_slot_finish(&proc.request_slots[1], 22, &cpu_end)) {
		result |= 1u << 1;
	}
	memset(slot, 0, sizeof(*slot));
	if (!slot->request_cpu_eligible && !slot->request_cpu_valid
		&& !slot->request_cpu.tms_utime && !slot->request_cpu.tms_stime) {
		result |= 1u << 2;
	}
	return result;
}
#endif
#endif

void fpm_request_accepting(void)
{
	fpm_request_accepting_for(NULL);
}

void fpm_request_accepting_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	struct timeval now;
	int connection_edge = FPM_REQUEST_CONNECTION_NO_CHANGE;

#ifdef PHP_COROUTINE
	if (!request && !fpm_request_legacy_connection_transition_is_safe(
		fpm_request_connections, &fpm_request_busy_connection_count)) {
		fpm_request_fail_worker_connection_accounting();
		zlog(ZLOG_ALERT, "refusing unkeyed FPM idle transition while a connection is busy or accounting is invalid");
		return;
	}
#endif
	fpm_clock_get(&now);

	if (!fpm_scoreboard_get()) {
		return;
	}
	fpm_scoreboard_update_begin(NULL);

	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (proc == NULL) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard");
		fpm_scoreboard_update_commit(0, 0, 0, 0, 0, 0, 0, 0, FPM_SCOREBOARD_ACTION_INC, NULL);
		return;
	}

	if (request) {
#ifdef ZEND_DEBUG
		if (fpm_request_debug_fail_next_keepalive_accounting) {
			zlog(ZLOG_WARNING, "debug test injecting keepalive connection accounting failure");
			fpm_request_debug_fail_next_keepalive_accounting = false;
			fpm_request_busy_connection_count = 0;
		}
#endif
		connection_edge = fpm_request_connection_mark_idle(fpm_request_connections,
			&fpm_request_busy_connection_count, request);
		if (connection_edge == FPM_REQUEST_CONNECTION_STATE_ERROR) {
			fpm_request_fail_worker_connection_accounting();
			zlog(ZLOG_ALERT, "unable to update connection scoreboard state while entering keepalive");
			fpm_scoreboard_proc_release(proc);
			fpm_scoreboard_update_commit(0, 0, 0, 0, 0, 0, 0, 0, FPM_SCOREBOARD_ACTION_INC, NULL);
			return;
		}
		if (!fpm_request_busy_connection_count && !fpm_request_scoreboard_idle) {
			connection_edge = FPM_REQUEST_CONNECTION_BECAME_IDLE;
		}
	}
	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_ACCEPTING);
	proc->tv = now;
	fpm_scoreboard_proc_release(proc);

	if (request) {
		fpm_request_scoreboard_apply_connection_edge(connection_edge);
	} else {
		int idle_delta = 0, active_delta = 0;
		if (!fpm_request_scoreboard_idle) {
			/* Legacy accept-loop entry transitions to idle once. */
			idle_delta = 1;
			active_delta = -1;
			fpm_request_scoreboard_idle = true;
		}
		fpm_scoreboard_update_commit(idle_delta, active_delta, 0, 0, 0, 0, 0, 0,
			FPM_SCOREBOARD_ACTION_INC, NULL);
	}
}

void fpm_request_connection_accepted(void)
{
	(void) fpm_request_connection_accepted_for(NULL);
}

int fpm_request_connection_accepted_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	struct timeval now;
	int connection_edge = FPM_REQUEST_CONNECTION_NO_CHANGE;

#ifdef PHP_COROUTINE
	if (!fpm_request_legacy_connection_accepted_is_allowed(request)) {
		fpm_request_fail_worker_connection_accounting();
		zlog(ZLOG_ALERT, "refusing unkeyed accepted FPM connection accounting in coroutine worker");
		return 0;
	}
#endif
	fpm_clock_get(&now);
	if (!fpm_scoreboard_get()) {
		return 0;
	}
	fpm_scoreboard_update_begin(NULL);
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (proc == NULL) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard");
		fpm_scoreboard_update_commit(0, 0, 0, 0, 0, 0, 0, 0, FPM_SCOREBOARD_ACTION_INC, NULL);
		return 0;
	}
	if (request) {
		connection_edge = fpm_request_connection_mark_busy(fpm_request_connections,
			&fpm_request_busy_connection_count, request);
		if (connection_edge == FPM_REQUEST_CONNECTION_STATE_ERROR) {
			zlog(ZLOG_ALERT, "unable to register accepted connection in the worker scoreboard state");
			fpm_scoreboard_proc_release(proc);
			fpm_scoreboard_update_commit(0, 0, 0, 0, 0, 0, 0, 0, FPM_SCOREBOARD_ACTION_INC, NULL);
			return 0;
		}
	}
	(void) fpm_request_clear_proc_request_info_if_unoccupied(proc);
	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_READING_HEADERS);
	proc->tv = now;
	proc->accepted = now;
	proc->accepted_epoch = time(NULL);
	fpm_scoreboard_proc_release(proc);

	if (request) {
		fpm_request_scoreboard_apply_connection_edge(connection_edge);
	} else {
		int idle_delta = 0, active_delta = 0;
		if (fpm_request_scoreboard_idle) {
			idle_delta = -1;
			active_delta = 1;
			fpm_request_scoreboard_idle = false;
		}
		fpm_scoreboard_update_commit(idle_delta, active_delta, 0, 0, 0, 0, 0, 0,
			FPM_SCOREBOARD_ACTION_INC, NULL);
	}
	return 1;
}

void fpm_request_reading_headers(void)
{
	fpm_request_reading_headers_for(NULL);
}

void fpm_request_reading_headers_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	fpm_request_context *context = NULL;
	int connection_edge = FPM_REQUEST_CONNECTION_NO_CHANGE;
	int idle_delta = 0, active_delta = 0;

	struct timeval now;
	clock_t now_epoch;
#ifdef HAVE_TIMES
	struct tms cpu;
#endif

#ifdef PHP_COROUTINE
	if (!fpm_request_legacy_reading_headers_is_allowed(request)) {
		fpm_request_fail_worker_connection_accounting();
		zlog(ZLOG_ALERT, "refusing unkeyed FastCGI BEGIN_REQUEST accounting in coroutine worker");
		return;
	}
#endif
	fpm_clock_get(&now);
	now_epoch = time(NULL);
#ifdef HAVE_TIMES
	times(&cpu);
#endif

	if (!fpm_scoreboard_get()) {
		return;
	}
	fpm_scoreboard_update_begin(NULL);

	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (proc == NULL) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard");
		fpm_scoreboard_update_commit(0, 0, 0, 0, 0, 0, 0, 0, FPM_SCOREBOARD_ACTION_INC, NULL);
		return;
	}
	if (request) {
		context = fpm_request_context_register(request, proc);
		if (!context) {
			zlog(ZLOG_ALERT, "unable to register a new generation-keyed request scoreboard slot");
			fpm_scoreboard_proc_release(proc);
			fpm_scoreboard_update_commit(0, 0, 0, 0, 0, 0, 0, 0, FPM_SCOREBOARD_ACTION_INC, NULL);
			return;
		}
		connection_edge = fpm_request_connection_mark_busy(fpm_request_connections,
			&fpm_request_busy_connection_count, request);
		if (connection_edge == FPM_REQUEST_CONNECTION_STATE_ERROR) {
			zlog(ZLOG_ALERT, "unable to account for application request connection state");
			fpm_request_context_remove(request, proc);
			fpm_scoreboard_proc_release(proc);
			fpm_scoreboard_update_commit(0, 0, 0, 0, 0, 0, 0, 0, FPM_SCOREBOARD_ACTION_INC, NULL);
			return;
		}
	} else if (fpm_request_scoreboard_idle) {
		connection_edge = FPM_REQUEST_CONNECTION_BECAME_BUSY;
	}
	fpm_request_scoreboard_connection_edge_deltas(connection_edge, &idle_delta, &active_delta);

	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_READING_HEADERS);
	proc->tv = now;
	proc->accepted = now;
	proc->accepted_epoch = now_epoch;
	if (context) {
		struct fpm_scoreboard_request_s *request_slot = &proc->request_slots[context->slot];
		request_slot->accepted = now;
		request_slot->tv = now;
		request_slot->request_stage = FPM_REQUEST_READING_HEADERS;
#ifdef HAVE_TIMES
		fpm_request_cpu_slot_begin(proc, request_slot, context->key, &cpu);
#endif
	}
	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_READING_HEADERS);
#ifdef HAVE_TIMES
	proc->cpu_accepted = cpu;
#endif
	proc->requests++;
	proc->request_uri[0] = '\0';
	proc->request_method[0] = '\0';
	proc->script_filename[0] = '\0';
	proc->query_string[0] = '\0';
	proc->auth_user[0] = '\0';
	proc->content_length = 0;
	fpm_scoreboard_proc_release(proc);

	/* Count each valid application request; worker busy/idle follows connection edges. */
	fpm_scoreboard_update_commit(idle_delta, active_delta, 0, 0, 1, 0, 0, 0,
		FPM_SCOREBOARD_ACTION_INC, NULL);
}

void fpm_request_info(void)
{
	fpm_request_info_for(NULL);
}

void fpm_request_info_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	char *request_uri;
	char *request_method;
	char *script_filename;
	char *query_string;
	char *auth_user;
	size_t content_length;
	struct timeval now;

	if (!fpm_request_context_owner_is_current_for(request, 1, "request-info update")) {
		return;
	}
	request_uri = fpm_php_request_uri();
	request_method = fpm_php_request_method();
	script_filename = fpm_php_script_filename();
	query_string = fpm_php_query_string();
	auth_user = fpm_php_auth_user();
	content_length = fpm_php_content_length();
	fpm_clock_get(&now);

	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (proc == NULL) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard");
		return;
	}

	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_INFO);
	proc->tv = now;

	if (request_uri) {
		strlcpy(proc->request_uri, request_uri, sizeof(proc->request_uri));
	}

	if (request_method) {
		strlcpy(proc->request_method, request_method, sizeof(proc->request_method));
	}

	if (query_string) {
		strlcpy(proc->query_string, query_string, sizeof(proc->query_string));
	}

	if (auth_user) {
		strlcpy(proc->auth_user, auth_user, sizeof(proc->auth_user));
	}

	proc->content_length = content_length;

	/* if cgi.fix_pathinfo is set to "1" and script cannot be found (404)
		the sapi_globals.request_info.path_translated is set to NULL */
	if (script_filename) {
		strlcpy(proc->script_filename, script_filename, sizeof(proc->script_filename));
	}

	if (request) {
		struct fpm_scoreboard_request_s *request_slot = fpm_request_context_slot(request, proc);
		if (request_slot) {
			request_slot->request_stage = FPM_REQUEST_INFO;
			request_slot->tv = now;
			if (request_uri) strlcpy(request_slot->request_uri, request_uri, sizeof(request_slot->request_uri));
			if (request_method) strlcpy(request_slot->request_method, request_method, sizeof(request_slot->request_method));
			if (query_string) strlcpy(request_slot->query_string, query_string, sizeof(request_slot->query_string));
			if (script_filename) strlcpy(request_slot->script_filename, script_filename, sizeof(request_slot->script_filename));
			if (auth_user) strlcpy(request_slot->auth_user, auth_user, sizeof(request_slot->auth_user));
			request_slot->content_length = content_length;
		}
	}
	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_INFO);

	fpm_scoreboard_proc_release(proc);
#ifdef ZEND_DEBUG
	if (request) {
		const char *fail_query = getenv("PHP_FPM_TEST_KEEPALIVE_ACCOUNTING_QUERY");
		const char *request_query = fcgi_getenv(request, "QUERY_STRING", sizeof("QUERY_STRING") - 1);
		if (fail_query && request_query && !strcmp(fail_query, request_query)) {
			fpm_request_debug_fail_next_keepalive_accounting = true;
		}
	}
#endif
}

void fpm_request_executing(void)
{
	fpm_request_executing_for(NULL);
}

void fpm_request_executing_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	struct timeval now;

	if (!fpm_request_context_owner_is_current_for(request, 1, "request-executing update")) {
		return;
	}
	fpm_clock_get(&now);

	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (proc == NULL) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard");
		return;
	}

	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_EXECUTING);
	proc->tv = now;
	if (request) {
		struct fpm_scoreboard_request_s *request_slot = fpm_request_context_slot(request, proc);
		if (request_slot) {
			request_slot->request_stage = FPM_REQUEST_EXECUTING;
			request_slot->tv = now;
#ifdef PHP_COROUTINE
			fpm_request_context *context = fpm_request_context_find(request);
			if (context) {
				context->executing = true;
				request_slot->trace_remote_context_key = context->key;
				request_slot->trace_remote_current_execute_data = (uintptr_t) &EG(current_execute_data);
				request_slot->trace_remote_path_translated = (uintptr_t) &SG(request_info).path_translated;
			}
#endif
		}
	}
	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_EXECUTING);
	fpm_scoreboard_proc_release(proc);
}

void fpm_request_end(void)
{
	fpm_request_end_for(NULL);
}

void fpm_request_end_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	struct timeval now;
#ifdef HAVE_TIMES
	struct tms cpu;
#endif
	size_t memory;

	if (!fpm_request_context_owner_is_current_for(request, 1, "request-end update")) {
		return;
	}
	memory = zend_memory_peak_usage(1);
	fpm_clock_get(&now);
#ifdef HAVE_TIMES
	times(&cpu);
#endif

	if (!fpm_scoreboard_get()) {
		return;
	}
	fpm_scoreboard_update_begin(NULL);
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (proc == NULL) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard");
		fpm_scoreboard_update_commit(0, 0, 0, 0, 0, 0, 0, 0, FPM_SCOREBOARD_ACTION_INC, NULL);
		return;
	}
	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_FINISHED);
	proc->tv = now;
#ifdef PHP_COROUTINE
	if (request) {
		fpm_request_context *context = fpm_request_context_find(request);
		if (context) {
			context->executing = false;
			context->trace_pending_key = 0;
			context->terminate_pending_key = 0;
		}
	}
#endif
	timersub(&now, &proc->accepted, &proc->duration);
	if (request) {
		struct fpm_scoreboard_request_s *request_slot = fpm_request_context_slot(request, proc);
		if (request_slot) {
			request_slot->request_stage = FPM_REQUEST_END;
			request_slot->tv = now;
#if !defined(PHP_COROUTINE) || defined(ZTS)
			(void) fpm_request_slot_store_memory_peak(request_slot,
				fpm_request_trace_key_for(request), memory);
#endif
			request_slot->terminate_pending = 0;
			request_slot->terminate_pending_key = 0;
#ifdef HAVE_TIMES
			(void) fpm_request_cpu_slot_finish(request_slot,
				fpm_request_trace_key_for(request), &cpu);
#endif
		}
	}
	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_FINISHED);
#ifdef HAVE_TIMES
	timersub(&proc->tv, &proc->accepted, &proc->cpu_duration);
	proc->last_request_cpu.tms_utime = cpu.tms_utime - proc->cpu_accepted.tms_utime;
	proc->last_request_cpu.tms_stime = cpu.tms_stime - proc->cpu_accepted.tms_stime;
	proc->last_request_cpu.tms_cutime = cpu.tms_cutime - proc->cpu_accepted.tms_cutime;
	proc->last_request_cpu.tms_cstime = cpu.tms_cstime - proc->cpu_accepted.tms_cstime;
#endif
	proc->memory = memory;
	if (request) {
		struct fpm_scoreboard_request_s *request_slot = fpm_request_context_slot(request, proc);
		if (request_slot) {
			request_slot->tv = now;
		}
	}
	fpm_scoreboard_proc_release(proc);

	/* memory_peak */
	fpm_scoreboard_update_commit(-1, -1, -1, -1, -1, -1, -1, memory, FPM_SCOREBOARD_ACTION_SET, NULL);
}

int fpm_request_shutdown_started_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	fpm_request_context *context;
	struct fpm_scoreboard_request_s *request_slot;
	struct timeval now;
	int started;

	if (!fpm_request_context_owner_is_current_for(request, 1, "shutdown-start update")
		|| !fpm_scoreboard_get()) {
		return 0;
	}
	fpm_clock_get(&now);
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (!proc) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard while starting PHP request shutdown");
		return 0;
	}
	context = fpm_request_context_find(request);
	request_slot = fpm_request_context_slot(request, proc);
	started = fpm_request_slot_mark_shutdown_started(context, request_slot, &now);
	fpm_scoreboard_proc_release(proc);
	return started;
}

int fpm_request_shutdown_complete_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	fpm_request_context *context;
	struct fpm_scoreboard_request_s *request_slot;
	struct timeval now;

	if (!fpm_request_context_owner_is_current_for(request, 1, "shutdown-complete update")
		|| !fpm_scoreboard_get()) {
		return 0;
	}
	fpm_clock_get(&now);
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (!proc) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard while completing PHP request shutdown");
		return 0;
	}
	context = fpm_request_context_find(request);
	request_slot = fpm_request_context_slot(request, proc);
	if (!context || !fpm_request_slot_mark_shutdown_complete(context, request_slot, &now)) {
		fpm_scoreboard_proc_release(proc);
		return 0;
	}
	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_FINISHED);
	proc->tv = now;
	fpm_scoreboard_proc_release(proc);
	return 1;
}

void fpm_request_finished(void)
{
	fpm_request_finished_for(NULL);
}

void fpm_request_finished_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	struct timeval now;
	int connection_edge = FPM_REQUEST_CONNECTION_NO_CHANGE;

#ifdef PHP_COROUTINE
	if (request) {
		fpm_request_context *context = fpm_request_context_find(request);
		if (context && !fpm_request_context_owner_matches(context, php_coro_current_id())) {
			if (fpm_request_defer_closed_reading_request_for_monitor(request)) {
				return;
			}
			(void) fpm_request_context_owner_is_current_for(request, 0, "response-close update");
			return;
		}
	}
#endif
	if (!fpm_request_context_owner_is_current_for(request, 0, "response-close update")) {
		return;
	}
	fpm_clock_get(&now);
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (proc == NULL) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard");
		return;
	}

	if (request) {
		connection_edge = fpm_request_close_connection_before_context_cleanup(fpm_request_connections,
			&fpm_request_busy_connection_count, request, proc, &now);
		if (connection_edge == FPM_REQUEST_CONNECTION_STATE_ERROR) {
			zlog(ZLOG_ALERT, "connection scoreboard activity count is inconsistent while closing a connection");
			fpm_scoreboard_proc_release(proc);
			fpm_request_fail_worker_connection_accounting();
			return;
		}
	} else {
		proc->tv = now;
	}
	fpm_request_sync_proc_stage_from_slots(proc, FPM_REQUEST_FINISHED);
	fpm_scoreboard_proc_release(proc);
	fpm_request_scoreboard_update_connection_edge(connection_edge);
}

int fpm_request_complete_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	int connection_edge;

	if (!request || !fpm_scoreboard_get()
		|| !fpm_request_context_owner_is_current_for(request, 0, "connection-complete update")) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (!proc) {
		zlog(ZLOG_WARNING, "failed to acquire proc scoreboard while completing request");
		return 0;
	}
	connection_edge = fpm_request_complete_connection_then_remove_context(fpm_request_connections,
		&fpm_request_busy_connection_count, request, proc);
	fpm_scoreboard_proc_release(proc);
	if (connection_edge == FPM_REQUEST_CONNECTION_STATE_ERROR) {
		zlog(ZLOG_ALERT, "connection scoreboard activity count is inconsistent while completing a request");
		return 0;
	}
	fpm_request_scoreboard_update_connection_edge(connection_edge);
	return 1;
}

int fpm_request_trace_owner_matches(unsigned long long owner_id, unsigned long long current_id)
{
	return owner_id == current_id;
}

zend_result fpm_request_trace_interrupt_activate(void)
{
#ifdef PHP_COROUTINE
	if (fpm_request_interrupt_function_active) {
		return SUCCESS;
	}
	fpm_request_previous_interrupt_function = zend_interrupt_function;
	zend_interrupt_function = fpm_request_interrupt_function;
	fpm_request_interrupt_function_active = true;
#endif
	return SUCCESS;
}

void fpm_request_trace_interrupt_deactivate(void)
{
#ifdef PHP_COROUTINE
	if (!fpm_request_interrupt_function_active) {
		return;
	}
	if (zend_interrupt_function == fpm_request_interrupt_function) {
		zend_interrupt_function = fpm_request_previous_interrupt_function;
	} else {
		zlog(ZLOG_NOTICE, "Zend interrupt callback changed after FPM trace hook installation; leaving the newer callback in place");
	}
	fpm_request_previous_interrupt_function = NULL;
	fpm_request_interrupt_function_active = false;
#endif
}

unsigned long long fpm_request_trace_key_for(fcgi_request *request)
{
	fpm_request_context *context = fpm_request_context_find(request);
	return context ? context->key : 0;
}

int fpm_request_context_is_valid_for(fcgi_request *request)
{
	struct fpm_scoreboard_proc_s *proc;
	int valid;

	if (!fpm_request_context_owner_is_current_for(request, 1, "request admission")) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (!proc) {
		return 0;
	}
	valid = fpm_request_context_matches_reading_headers(request, proc);
	fpm_scoreboard_proc_release(proc);
	if (!valid || !fpm_request_context_connection_matches(fpm_request_context_find(request),
		fpm_request_connections, &fpm_request_busy_connection_count, 0)) {
		fpm_request_fail_worker_connection_accounting();
		zlog(ZLOG_ALERT, "refusing FastCGI request admission without a busy open connection and matching request slot");
		return 0;
	}
	return 1;
}

#if defined(ZEND_DEBUG) && defined(PHP_COROUTINE)
int fpm_request_debug_corrupt_owner_for(fcgi_request *request)
{
	fpm_request_context *context = fpm_request_context_find(request);
	uint64_t current_owner = php_coro_current_id();

	if (!context || !context->owner_coroutine_id) {
		return 0;
	}
	context->owner_coroutine_id = current_owner == UINT64_MAX ? current_owner - 1 : current_owner + 1;
	if (!context->owner_coroutine_id) {
		context->owner_coroutine_id = 1;
	}
	return !fpm_request_context_owner_matches(context, current_owner);
}

int fpm_request_debug_corrupt_tracker_idle_for(fcgi_request *request)
{
	fpm_request_context *context = fpm_request_context_find(request);
	int edge;

	if (!context || !fpm_request_connection_state_find(fpm_request_connections, request)) {
		return 0;
	}
	edge = fpm_request_connection_mark_idle(fpm_request_connections,
		&fpm_request_busy_connection_count, request);
	return edge == FPM_REQUEST_CONNECTION_BECAME_IDLE;
}

int fpm_request_debug_corrupt_slot_key_for(fcgi_request *request)
{
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_proc_s *proc;
	struct fpm_scoreboard_request_s *slot;

	if (!context) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (!proc) {
		return 0;
	}
	slot = proc->request_slots && context->slot < proc->request_slot_count ? &proc->request_slots[context->slot] : NULL;
	if (!slot || !slot->used || slot->key != context->key) {
		fpm_scoreboard_proc_release(proc);
		return 0;
	}
	slot->key++;
	fpm_scoreboard_proc_release(proc);
	return 1;
}
#endif

#ifdef ZEND_DEBUG
int fpm_request_debug_drop_context_for(fcgi_request *request)
{
	static bool injected = false;
	struct fpm_scoreboard_proc_s *proc;
	int dropped = 0;

	if (injected || !request) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 0);
	if (!proc) {
		return 0;
	}
	if (fpm_request_context_matches_reading_headers(request, proc)) {
		fpm_request_context_remove(request, proc);
		injected = true;
		dropped = 1;
	}
	fpm_scoreboard_proc_release(proc);
	return dropped;
}
#endif

int fpm_request_trace_request_for(fcgi_request *request, unsigned long long request_key)
{
#ifdef PHP_COROUTINE
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_proc_s *proc;
	struct fpm_scoreboard_request_s *slot;
	int result;

	if (!php_coro_on_sched_thread() || !context || !fpm_request_interrupt_function_active
		|| !context->owner_coroutine_id || context->key != request_key || !context->executing) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 1);
	if (!proc) {
		return 0;
	}
	slot = fpm_request_context_slot(request, proc);
	result = slot && slot->request_stage == FPM_REQUEST_EXECUTING;
	fpm_scoreboard_proc_release(proc);
	if (!result) {
		return 0;
	}
	return fpm_request_trace_mark_pending(context, request_key);
#else
	(void) request;
	(void) request_key;
	return 0;
#endif
}

#ifdef PHP_COROUTINE
static int fpm_request_trace_pending_publish_slot(struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	unsigned int i, matches = 0;
	struct fpm_scoreboard_request_s *selected = NULL;

	if (!proc || !key || !proc->request_slots) {
		return 0;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key) {
			matches++;
			selected = slot;
		}
	}
	if (matches != 1 || !selected || selected->request_stage != FPM_REQUEST_EXECUTING
		|| (selected->trace_pending && selected->trace_pending_key != key)) {
		return 0;
	}
	selected->trace_pending_key = key;
	selected->trace_pending = 1;
	return 1;
}

static int fpm_request_trace_pending_clear_slot(struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	unsigned int i;
	if (!proc || !key || !proc->request_slots) {
		return 0;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key && slot->trace_pending_key == key) {
			slot->trace_pending = 0;
			slot->trace_pending_key = 0;
			return 1;
		}
	}
	return 0;
}

static int fpm_request_trace_pending_slot_matches(const struct fpm_scoreboard_request_s *slot, unsigned long long key)
{
	return slot && key && slot->used && slot->key == key
		&& slot->request_stage == FPM_REQUEST_EXECUTING
		&& slot->trace_pending && slot->trace_pending_key == key;
}

static int fpm_request_trace_pending_slot_take(struct fpm_scoreboard_request_s *slot, unsigned long long key)
{
	if (!fpm_request_trace_pending_slot_matches(slot, key)) {
		return 0;
	}
	slot->trace_pending = 0;
	slot->trace_pending_key = 0;
	return 1;
}

static int fpm_request_terminate_pending_publish_slot(struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	unsigned int i, matches = 0;
	struct fpm_scoreboard_request_s *selected = NULL;

	if (!proc || !key || !proc->request_slots) {
		return 0;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key) {
			matches++;
			selected = slot;
		}
	}
	if (matches != 1 || !selected || selected->request_stage != FPM_REQUEST_EXECUTING
		|| (selected->terminate_pending && selected->terminate_pending_key != key)) {
		return 0;
	}
	selected->terminate_pending_key = key;
	selected->terminate_pending = 1;
	return 1;
}

static int fpm_request_terminate_pending_slot_matches(const struct fpm_scoreboard_request_s *slot, unsigned long long key)
{
	return slot && key && slot->used && slot->key == key
		&& slot->request_stage == FPM_REQUEST_EXECUTING
		&& slot->terminate_pending && slot->terminate_pending_key == key;
}

static int fpm_request_terminate_pending_slot_take(struct fpm_scoreboard_request_s *slot, unsigned long long key)
{
	if (!fpm_request_terminate_pending_slot_matches(slot, key)) {
		return 0;
	}
	slot->terminate_pending = 0;
	slot->terminate_pending_key = 0;
	return 1;
}

static int fpm_request_terminate_pending_slot_clear(struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	unsigned int i;

	if (!proc || !key || !proc->request_slots) {
		return 0;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key && slot->terminate_pending_key == key) {
			slot->terminate_pending = 0;
			slot->terminate_pending_key = 0;
			return 1;
		}
	}
	return 0;
}

static int fpm_request_terminate_mark_pending(fpm_request_context *context, unsigned long long key)
{
	if (!context || !key || context->key != key || !context->executing || !context->vm_interrupt
		|| (context->terminate_pending_key && context->terminate_pending_key != key)) {
		return 0;
	}
	context->terminate_pending_key = key;
	zend_atomic_bool_store_ex(context->vm_interrupt, true);
	return 1;
}

static unsigned int fpm_request_pending_mailbox_peek_slot(
	const struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	const struct fpm_scoreboard_request_s *selected = NULL;
	unsigned int matches = 0;
	unsigned int i;

	if (!proc || !key || !proc->request_slots) {
		return 0;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		const struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key) {
			selected = slot;
			matches++;
		}
	}
	if (matches != 1 || !selected || selected->request_stage != FPM_REQUEST_EXECUTING) {
		return 0;
	}

	return (selected->trace_pending && selected->trace_pending_key == key ? FPM_REQUEST_MAILBOX_TRACE : 0)
		| (selected->terminate_pending && selected->terminate_pending_key == key ? FPM_REQUEST_MAILBOX_TERMINATE : 0);
}
#endif

#if defined(PHP_COROUTINE) && ZEND_DEBUG
unsigned int fpm_request_trace_pending_selftest(void)
{
	struct fpm_scoreboard_proc_s proc = {0};
	struct fpm_scoreboard_proc_s peek_proc = {0};
	struct fpm_scoreboard_request_s proc_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_scoreboard_request_s peek_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_scoreboard_request_s *slot;
	unsigned int result = 0, peek_before;

	fpm_request_proc_use_slots(&proc, proc_slots, FPM_REQUEST_SELFTEST_SLOTS);
	fpm_request_proc_use_slots(&peek_proc, peek_slots, FPM_REQUEST_SELFTEST_SLOTS);
	slot = &proc.request_slots[0];

	slot->used = 1;
	slot->key = 41;
	slot->request_stage = FPM_REQUEST_EXECUTING;
	if (fpm_request_trace_pending_publish_slot(&proc, 41)
		&& fpm_request_trace_pending_slot_matches(slot, 41)
		&& fpm_request_trace_pending_publish_slot(&proc, 41)) {
		result |= 1u << 0;
	}
	if (!fpm_request_trace_pending_publish_slot(&proc, 42)
		&& slot->trace_pending && slot->trace_pending_key == 41) {
		result |= 1u << 1;
	}
	if (!fpm_request_trace_pending_slot_take(slot, 42)
		&& slot->trace_pending && slot->trace_pending_key == 41) {
		result |= 1u << 8;
	}
	fpm_request_trace_pending_clear_slot(&proc, 42);
	if (slot->trace_pending && slot->trace_pending_key == 41) {
		result |= 1u << 2;
	}
	proc.request_slots[1].used = 1;
	proc.request_slots[1].key = 42;
	proc.request_slots[1].request_stage = FPM_REQUEST_EXECUTING;
	if (fpm_request_trace_pending_publish_slot(&proc, 41)
		&& fpm_request_trace_pending_slot_matches(slot, 41)) {
		result |= 1u << 3;
	}
	if (fpm_request_trace_pending_publish_slot(&proc, 42)
		&& fpm_request_trace_pending_slot_matches(&proc.request_slots[1], 42)) {
		result |= 1u << 17;
	}
	if (!fpm_request_trace_pending_slot_take(&proc.request_slots[1], 41)
		&& fpm_request_trace_pending_slot_matches(slot, 41)
		&& fpm_request_trace_pending_slot_matches(&proc.request_slots[1], 42)) {
		result |= 1u << 18;
	}
	if (fpm_request_trace_pending_clear_slot(&proc, 41)
		&& !fpm_request_trace_pending_slot_matches(slot, 41)
		&& fpm_request_trace_pending_slot_matches(&proc.request_slots[1], 42)) {
		result |= 1u << 19;
	}
	if (!fpm_request_trace_pending_slot_take(&proc.request_slots[1], 41)
		&& fpm_request_trace_pending_slot_take(&proc.request_slots[1], 42)) {
		result |= 1u << 20;
	}
	if (fpm_request_trace_pending_publish_slot(&proc, 42)
		&& fpm_request_trace_pending_slot_matches(&proc.request_slots[1], 42)) {
		result |= 1u << 21;
	}
	fpm_request_trace_pending_clear_slot(&proc, 42);
	proc.request_slots[1].key = 41;
	if (!fpm_request_trace_pending_publish_slot(&proc, 41)) {
		result |= 1u << 27;
	}
	proc.request_slots[1].key = 42;
	proc.request_slots[1].used = 0;
	slot->trace_pending_key = 41;
	slot->trace_pending = 1;
	slot->request_stage = FPM_REQUEST_FINISHED;
	if (!fpm_request_trace_pending_publish_slot(&proc, 41)
		&& !fpm_request_trace_pending_slot_take(slot, 41)
		&& slot->trace_pending && slot->trace_pending_key == 41) {
		result |= 1u << 4;
	}
	slot->request_stage = FPM_REQUEST_EXECUTING;
	if (fpm_request_trace_pending_slot_take(slot, 41)
		&& !slot->trace_pending && slot->trace_pending_key == 0) {
		result |= 1u << 5;
	}
	slot->key = 42;
	if (fpm_request_trace_pending_publish_slot(&proc, 42)
		&& fpm_request_trace_pending_slot_matches(slot, 42)) {
		fpm_request_trace_pending_clear_slot(&proc, 41);
		if (fpm_request_trace_pending_slot_matches(slot, 42)) {
			result |= 1u << 6;
		}
	}
	if (fpm_request_trace_pending_clear_slot(&proc, 42)
		&& !fpm_request_trace_pending_slot_matches(slot, 42)
		&& !slot->trace_pending && slot->trace_pending_key == 0) {
		result |= 1u << 7;
	}
	if (fpm_request_terminate_pending_publish_slot(&proc, 42)
		&& fpm_request_terminate_pending_slot_matches(slot, 42)
		&& fpm_request_terminate_pending_publish_slot(&proc, 42)) {
		result |= 1u << 9;
	}
	if (!fpm_request_terminate_pending_publish_slot(&proc, 43)
		&& slot->terminate_pending && slot->terminate_pending_key == 42) {
		result |= 1u << 10;
	}
	if (!fpm_request_terminate_pending_slot_take(slot, 43)
		&& slot->terminate_pending && slot->terminate_pending_key == 42) {
		result |= 1u << 11;
	}
	slot->request_stage = FPM_REQUEST_FINISHED;
	if (!fpm_request_terminate_pending_slot_take(slot, 42)
		&& slot->terminate_pending && slot->terminate_pending_key == 42) {
		result |= 1u << 12;
	}
	slot->request_stage = FPM_REQUEST_EXECUTING;
	if (fpm_request_terminate_pending_slot_take(slot, 42)
		&& !slot->terminate_pending && slot->terminate_pending_key == 0) {
		result |= 1u << 13;
	}
	slot->key = 43;
	if (fpm_request_terminate_pending_publish_slot(&proc, 43)
		&& fpm_request_terminate_pending_slot_matches(slot, 43)
		&& !fpm_request_terminate_pending_slot_clear(&proc, 42)
		&& fpm_request_terminate_pending_slot_matches(slot, 43)) {
		result |= 1u << 14;
	}
	if (fpm_request_terminate_pending_slot_clear(&proc, 43)
		&& !fpm_request_terminate_pending_slot_matches(slot, 43)
		&& !slot->terminate_pending && slot->terminate_pending_key == 0) {
		result |= 1u << 15;
	}
	proc.request_slots[1].used = 1;
	proc.request_slots[1].key = 44;
	proc.request_slots[1].request_stage = FPM_REQUEST_EXECUTING;
	if (fpm_request_terminate_pending_publish_slot(&proc, 43)
		&& fpm_request_terminate_pending_slot_matches(slot, 43)) {
		result |= 1u << 16;
	}
	if (fpm_request_terminate_pending_publish_slot(&proc, 44)
		&& fpm_request_terminate_pending_slot_matches(&proc.request_slots[1], 44)) {
		result |= 1u << 22;
	}
	if (!fpm_request_terminate_pending_slot_take(&proc.request_slots[1], 43)
		&& fpm_request_terminate_pending_slot_matches(slot, 43)
		&& fpm_request_terminate_pending_slot_matches(&proc.request_slots[1], 44)) {
		result |= 1u << 23;
	}
	if (fpm_request_terminate_pending_slot_clear(&proc, 43)
		&& !fpm_request_terminate_pending_slot_matches(slot, 43)
		&& fpm_request_terminate_pending_slot_matches(&proc.request_slots[1], 44)) {
		result |= 1u << 24;
	}
	if (!fpm_request_terminate_pending_slot_take(&proc.request_slots[1], 43)
		&& fpm_request_terminate_pending_slot_take(&proc.request_slots[1], 44)) {
		result |= 1u << 25;
	}
	if (fpm_request_terminate_pending_publish_slot(&proc, 44)
		&& fpm_request_terminate_pending_slot_matches(&proc.request_slots[1], 44)) {
		result |= 1u << 26;
	}
	proc.request_slots[1].key = 43;
	if (!fpm_request_terminate_pending_publish_slot(&proc, 43)) {
		result |= 1u << 28;
	}
	proc.request_slots[1].key = 44;

	peek_proc.request_slots[0].used = 1;
	peek_proc.request_slots[0].key = 61;
	peek_proc.request_slots[0].request_stage = FPM_REQUEST_EXECUTING;
	peek_proc.request_slots[0].trace_pending = 1;
	peek_proc.request_slots[0].trace_pending_key = 61;
	peek_proc.request_slots[1].used = 1;
	peek_proc.request_slots[1].key = 62;
	peek_proc.request_slots[1].request_stage = FPM_REQUEST_EXECUTING;
	peek_proc.request_slots[1].trace_pending = 1;
	peek_proc.request_slots[1].trace_pending_key = 62;
	peek_proc.request_slots[1].terminate_pending = 1;
	peek_proc.request_slots[1].terminate_pending_key = 62;
	peek_before = fpm_request_pending_mailbox_peek_slot(&peek_proc, 61);
	if (peek_before == FPM_REQUEST_MAILBOX_TRACE
		&& fpm_request_pending_mailbox_peek_slot(&peek_proc, 62)
			== (FPM_REQUEST_MAILBOX_TRACE | FPM_REQUEST_MAILBOX_TERMINATE)
		&& fpm_request_pending_mailbox_peek_slot(&peek_proc, 63) == 0
		&& peek_proc.request_slots[0].trace_pending
		&& peek_proc.request_slots[0].trace_pending_key == 61
		&& peek_proc.request_slots[1].trace_pending
		&& peek_proc.request_slots[1].trace_pending_key == 62
		&& peek_proc.request_slots[1].terminate_pending
		&& peek_proc.request_slots[1].terminate_pending_key == 62) {
		result |= 1u << 29;
	}
	peek_proc.request_slots[1].request_stage = FPM_REQUEST_FINISHED;
	if (fpm_request_pending_mailbox_peek_slot(&peek_proc, 62) == 0) {
		result |= 1u << 30;
	}
	peek_proc.request_slots[1].request_stage = FPM_REQUEST_EXECUTING;
	peek_proc.request_slots[1].key = 61;
	if (fpm_request_pending_mailbox_peek_slot(&peek_proc, 61) == 0) {
		result |= 1u << 31;
	}
	return result;
}
#endif

unsigned int fpm_request_pending_mailbox_peek_for(fcgi_request *request, unsigned long long request_key)
{
#ifdef PHP_COROUTINE
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_proc_s *proc;
	struct fpm_scoreboard_request_s *slot;
	unsigned int pending;

	if (!php_coro_on_sched_thread() || !context || !request_key || context->key != request_key
		|| !context->executing) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 1);
	if (!proc) {
		return 0;
	}
	slot = fpm_request_context_slot(request, proc);
	pending = slot ? fpm_request_pending_mailbox_peek_slot(proc, request_key) : 0;
	fpm_scoreboard_proc_release(proc);
	return pending;
#else
	(void) request;
	(void) request_key;
	return 0;
#endif
}

int fpm_request_trace_pending_publish_for_child(struct fpm_child_s *child, unsigned long long key)
{
#ifdef PHP_COROUTINE
	struct fpm_scoreboard_proc_s *proc;
	int published;

	if (!child || !key) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(child->wp->scoreboard, child->scoreboard_i, 1);
	if (!proc) {
		return 0;
	}
	published = fpm_request_trace_pending_publish_slot(proc, key);
	fpm_scoreboard_proc_release(proc);
	return published;
#else
	(void) child;
	(void) key;
	return 0;
#endif
}

void fpm_request_trace_pending_clear_for_child(struct fpm_child_s *child, unsigned long long key)
{
#ifdef PHP_COROUTINE
	struct fpm_scoreboard_proc_s *proc;

	if (!child || !key) {
		return;
	}
	proc = fpm_scoreboard_proc_acquire(child->wp->scoreboard, child->scoreboard_i, 1);
	if (!proc) {
		return;
	}
	fpm_request_trace_pending_clear_slot(proc, key);
	fpm_scoreboard_proc_release(proc);
#else
	(void) child;
	(void) key;
#endif
}

int fpm_request_trace_pending_take_for(fcgi_request *request, unsigned long long request_key)
{
#ifdef PHP_COROUTINE
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_proc_s *proc;
	struct fpm_scoreboard_request_s *slot;
	int valid;

	if (!php_coro_on_sched_thread() || !context || !request_key || context->key != request_key
		|| !context->executing) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 1);
	if (!proc) {
		return 0;
	}
	slot = fpm_request_context_slot(request, proc);
	valid = fpm_request_trace_pending_slot_matches(slot, request_key)
		&& fpm_request_trace_mark_pending(context, request_key);
	if (valid) {
		valid = fpm_request_trace_pending_slot_take(slot, request_key);
	}
	fpm_scoreboard_proc_release(proc);
	return valid;
#else
	(void) request;
	(void) request_key;
	return 0;
#endif
}

int fpm_request_terminate_pending_publish_for_child(struct fpm_child_s *child, unsigned long long key)
{
#ifdef PHP_COROUTINE
	struct fpm_scoreboard_proc_s *proc;
	int published;

	if (!child || !key) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(child->wp->scoreboard, child->scoreboard_i, 1);
	if (!proc) {
		return 0;
	}
	published = fpm_request_terminate_pending_publish_slot(proc, key);
	fpm_scoreboard_proc_release(proc);
	return published;
#else
	(void) child;
	(void) key;
	return 0;
#endif
}

void fpm_request_terminate_pending_clear_for_child(struct fpm_child_s *child, unsigned long long key)
{
#ifdef PHP_COROUTINE
	struct fpm_scoreboard_proc_s *proc;

	if (!child || !key) {
		return;
	}
	proc = fpm_scoreboard_proc_acquire(child->wp->scoreboard, child->scoreboard_i, 1);
	if (!proc) {
		return;
	}
	fpm_request_terminate_pending_slot_clear(proc, key);
	fpm_scoreboard_proc_release(proc);
#else
	(void) child;
	(void) key;
#endif
}

int fpm_request_terminate_pending_take_for(fcgi_request *request, unsigned long long request_key)
{
#ifdef PHP_COROUTINE
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_proc_s *proc;
	struct fpm_scoreboard_request_s *slot;
	int valid;

	if (!php_coro_on_sched_thread() || !context || !request_key || context->key != request_key
		|| !context->executing) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 1);
	if (!proc) {
		return 0;
	}
	slot = fpm_request_context_slot(request, proc);
	valid = fpm_request_terminate_pending_slot_matches(slot, request_key)
		&& fpm_request_terminate_mark_pending(context, request_key);
	if (valid) {
		valid = fpm_request_terminate_pending_slot_take(slot, request_key);
	}
	fpm_scoreboard_proc_release(proc);
	return valid;
#else
	(void) request;
	(void) request_key;
	return 0;
#endif
}

int fpm_request_terminate_interrupt_pending_for(fcgi_request *request)
{
#ifdef PHP_COROUTINE
	fpm_request_context *context = fpm_request_context_find(request);
	return php_coro_on_sched_thread() && context && context->key && context->executing
		&& context->owner_coroutine_id == php_coro_current_id()
		&& context->terminate_pending_key == context->key;
#else
	(void) request;
	return 0;
#endif
}

int fpm_request_terminate_was_triggered_for(fcgi_request *request)
{
#ifdef PHP_COROUTINE
	fpm_request_context *context = fpm_request_context_find(request);
	return context && context->key && context->terminate_triggered_key == context->key;
#else
	(void) request;
	return 0;
#endif
}

int fpm_request_capture_trace_snapshot_for(fcgi_request *request)
{
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_proc_s *proc;
	struct fpm_scoreboard_request_s *slot;
	fpm_request_trace_snapshot snapshot;
	int result, published = 0;
	unsigned long long request_key;

	if (!context || !context->key || !fpm_scoreboard_get()) {
		return 0;
	}
#ifdef PHP_COROUTINE
	if (!context->owner_coroutine_id
		|| !fpm_request_trace_owner_matches(context->owner_coroutine_id, php_coro_current_id())) {
		return 0;
	}
#endif
	request_key = context->key;
	result = fpm_request_capture_trace_snapshot(&snapshot, request_key);
	if (result <= 0) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 1);
	if (!proc) {
		return 0;
	}
	slot = fpm_request_context_slot(request, proc);
	if (slot && slot->request_stage == FPM_REQUEST_EXECUTING
		&& fpm_request_trace_slot_key_matches(proc, request_key)) {
		published = fpm_request_trace_snapshot_publish_proc(proc, request_key, &snapshot);
	}
	fpm_scoreboard_proc_release(proc);
	return published ? result : 0;
}

#if defined(PHP_COROUTINE) && ZEND_DEBUG
unsigned int fpm_request_connection_state_selftest(void)
{
	fpm_request_connection_state states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state close_error_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state idle_error_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state low_count_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state high_count_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state empty_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state orphan_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state duplicate_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state closed_idle_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state legacy_busy_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state legacy_idle_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	char request_a_identity, request_b_identity;
	fcgi_request *request_a = (fcgi_request *) &request_a_identity;
	fcgi_request *request_b = (fcgi_request *) &request_b_identity;
	unsigned int busy_count = 0, close_error_count = 0, idle_error_count = 0;
	unsigned int low_count = 0, high_count = 0, empty_count = 1, orphan_metadata_checks = 0, orphan_index;
	unsigned int legacy_busy_count = 0, legacy_idle_count = 0;
	unsigned int result = 0;
	int edge;
	bool saved_accounting_failed = fpm_request_connection_accounting_failed;
	fpm_request_connection_state *state;

	edge = fpm_request_connection_mark_busy(states, &busy_count, request_a);
	if (edge == FPM_REQUEST_CONNECTION_BECAME_BUSY && busy_count == 1
		&& fpm_request_connection_mark_busy(states, &busy_count, request_b) == FPM_REQUEST_CONNECTION_NO_CHANGE
		&& busy_count == 2) {
		result |= 1u << 0;
	}
	edge = fpm_request_connection_mark_idle(states, &busy_count, request_a);
	if (edge == FPM_REQUEST_CONNECTION_NO_CHANGE && busy_count == 1
		&& fpm_request_connection_mark_idle(states, &busy_count, request_a) == FPM_REQUEST_CONNECTION_NO_CHANGE
		&& busy_count == 1
		&& fpm_request_connection_mark_idle(states, &busy_count, request_b) == FPM_REQUEST_CONNECTION_BECAME_IDLE
		&& busy_count == 0) {
		result |= 1u << 1;
	}
	if (fpm_request_connection_mark_busy(states, &busy_count, request_a) == FPM_REQUEST_CONNECTION_BECAME_BUSY
		&& fpm_request_connection_close(states, &busy_count, request_a, 1) == FPM_REQUEST_CONNECTION_NO_CHANGE
		&& busy_count == 1
		&& fpm_request_connection_mark_busy(states, &busy_count, request_a) == FPM_REQUEST_CONNECTION_STATE_ERROR
		&& busy_count == 1) {
		result |= 1u << 2;
	}
	if (fpm_request_connection_complete_closed(states, &busy_count, request_a)
		== FPM_REQUEST_CONNECTION_BECAME_IDLE && busy_count == 0
		&& !fpm_request_connection_state_find(states, request_a)) {
		result |= 1u << 3;
	}
	if (fpm_request_connection_mark_busy(states, &busy_count, request_a)
		== FPM_REQUEST_CONNECTION_BECAME_BUSY && busy_count == 1
		&& fpm_request_connection_close(states, &busy_count, request_a, 0)
		== FPM_REQUEST_CONNECTION_BECAME_IDLE && busy_count == 0
		&& !fpm_request_connection_state_find(states, request_a)) {
		result |= 1u << 4;
	}
	if (fpm_request_connection_mark_busy(close_error_states, &close_error_count, request_a)
		== FPM_REQUEST_CONNECTION_BECAME_BUSY && close_error_count == 1) {
		close_error_count = 0;
		edge = fpm_request_connection_close(close_error_states, &close_error_count, request_a, 0);
		state = fpm_request_connection_state_find(close_error_states, request_a);
		if (edge == FPM_REQUEST_CONNECTION_STATE_ERROR && close_error_count == 0
			&& state && state->busy && state->accounting_invalid
			&& fpm_request_connection_complete_closed(close_error_states, &close_error_count, request_a)
				== FPM_REQUEST_CONNECTION_STATE_ERROR
			&& fpm_request_connection_state_find(close_error_states, request_a) == state
			&& state->busy && !state->closed) {
			result |= 1u << 5;
		}
	}
	if (fpm_request_connection_mark_busy(idle_error_states, &idle_error_count, request_b)
		== FPM_REQUEST_CONNECTION_BECAME_BUSY
		&& fpm_request_connection_mark_idle(idle_error_states, &idle_error_count, request_b)
		== FPM_REQUEST_CONNECTION_BECAME_IDLE && idle_error_count == 0) {
		state = fpm_request_connection_state_find(idle_error_states, request_b);
		if (state) {
			state->busy = true;
			idle_error_count = 0;
			edge = fpm_request_connection_mark_idle(idle_error_states, &idle_error_count, request_b);
			if (edge == FPM_REQUEST_CONNECTION_STATE_ERROR && state->accounting_invalid
				&& state->busy && idle_error_count == 0
				&& fpm_request_connection_mark_idle(idle_error_states, &idle_error_count, request_b)
					== FPM_REQUEST_CONNECTION_STATE_ERROR
				&& fpm_request_connection_mark_busy(idle_error_states, &idle_error_count, request_b)
					== FPM_REQUEST_CONNECTION_STATE_ERROR
				&& fpm_request_connection_close(idle_error_states, &idle_error_count, request_b, 0)
					== FPM_REQUEST_CONNECTION_STATE_ERROR
				&& fpm_request_connection_complete_closed(idle_error_states, &idle_error_count, request_b)
					== FPM_REQUEST_CONNECTION_STATE_ERROR
				&& state->busy && state->accounting_invalid && !state->closed
				&& idle_error_count == 0) {
				result |= 1u << 6;
			}
		}
	}

	if (fpm_request_connection_mark_busy(low_count_states, &low_count, request_a)
		== FPM_REQUEST_CONNECTION_BECAME_BUSY
		&& fpm_request_connection_mark_busy(low_count_states, &low_count, request_b)
		== FPM_REQUEST_CONNECTION_NO_CHANGE && low_count == 2) {
		low_count = 1;
		edge = fpm_request_connection_mark_idle(low_count_states, &low_count, request_a);
		if (edge == FPM_REQUEST_CONNECTION_STATE_ERROR && low_count == 1
			&& low_count_states[0].busy && low_count_states[0].accounting_invalid
			&& low_count_states[1].busy && low_count_states[1].accounting_invalid
			&& fpm_request_connection_close(low_count_states, &low_count, request_b, 0)
				== FPM_REQUEST_CONNECTION_STATE_ERROR
			&& low_count == 1 && low_count_states[0].busy && low_count_states[1].busy) {
			result |= 1u << 7;
		}
	}

	if (fpm_request_connection_mark_busy(high_count_states, &high_count, request_a)
		== FPM_REQUEST_CONNECTION_BECAME_BUSY && high_count == 1) {
		high_count = 2;
		edge = fpm_request_connection_close(high_count_states, &high_count, request_a, 0);
		if (edge == FPM_REQUEST_CONNECTION_STATE_ERROR && high_count == 2
			&& high_count_states[0].busy && high_count_states[0].accounting_invalid
			&& fpm_request_connection_mark_idle(high_count_states, &high_count, request_a)
				== FPM_REQUEST_CONNECTION_STATE_ERROR
			&& high_count == 2 && high_count_states[0].busy) {
			result |= 1u << 8;
		}
	}

	if (fpm_request_connection_mark_busy(empty_states, &empty_count, request_a)
		== FPM_REQUEST_CONNECTION_STATE_ERROR && empty_count == 1
		&& !empty_states[0].request && !empty_states[1].request && !empty_states[2].request) {
		result |= 1u << 9;
	}

	for (orphan_index = 0; orphan_index < FPM_REQUEST_CONNECTION_STATE_COUNT; orphan_index++) {
		memset(orphan_states, 0, sizeof(orphan_states));
		if (orphan_index == 0) {
			orphan_states[orphan_index].busy = true;
		} else if (orphan_index == 1) {
			orphan_states[orphan_index].closed = true;
		} else {
			orphan_states[orphan_index].accounting_invalid = true;
		}
		busy_count = 0;
		edge = fpm_request_connection_mark_busy(orphan_states, &busy_count, request_a);
		if (edge == FPM_REQUEST_CONNECTION_STATE_ERROR && busy_count == 0
			&& !orphan_states[0].request && !orphan_states[1].request && !orphan_states[2].request
			&& ((orphan_index == 0 && orphan_states[orphan_index].busy)
				|| (orphan_index == 1 && orphan_states[orphan_index].closed)
				|| (orphan_index == 2 && orphan_states[orphan_index].accounting_invalid))) {
			orphan_metadata_checks++;
		}
	}
	if (orphan_metadata_checks == FPM_REQUEST_CONNECTION_STATE_COUNT) {
		result |= 1u << 11;
	}

	duplicate_states[0].request = request_a;
	duplicate_states[0].busy = true;
	duplicate_states[1].request = request_a;
	busy_count = 1;
	if (fpm_request_connection_mark_busy(duplicate_states, &busy_count, request_a)
		== FPM_REQUEST_CONNECTION_STATE_ERROR && busy_count == 1
		&& duplicate_states[0].accounting_invalid && duplicate_states[1].accounting_invalid
		&& duplicate_states[0].busy && !duplicate_states[1].busy
		&& fpm_request_connection_mark_idle(duplicate_states, &busy_count, request_a)
			== FPM_REQUEST_CONNECTION_STATE_ERROR
		&& busy_count == 1) {
		result |= 1u << 12;
	}

	closed_idle_states[0].request = request_a;
	closed_idle_states[0].closed = true;
	busy_count = 0;
	if (fpm_request_connection_close(closed_idle_states, &busy_count, request_a, 0)
		== FPM_REQUEST_CONNECTION_STATE_ERROR
		&& closed_idle_states[0].request == request_a && closed_idle_states[0].closed
		&& closed_idle_states[0].accounting_invalid && busy_count == 0
		&& fpm_request_connection_complete_closed(closed_idle_states, &busy_count, request_a)
			== FPM_REQUEST_CONNECTION_STATE_ERROR
		&& closed_idle_states[0].request == request_a && closed_idle_states[0].closed
		&& closed_idle_states[0].accounting_invalid && busy_count == 0) {
		result |= 1u << 13;
	}

	legacy_busy_states[0].request = request_a;
	legacy_busy_states[0].busy = true;
	legacy_busy_count = 1;
	if (!fpm_request_legacy_connection_transition_is_safe(legacy_busy_states, &legacy_busy_count)
		&& legacy_busy_states[0].request == request_a && legacy_busy_states[0].busy
		&& !legacy_busy_states[0].accounting_invalid && legacy_busy_count == 1) {
		result |= 1u << 14;
	}
	legacy_idle_states[0].request = request_a;
	if (fpm_request_legacy_connection_transition_is_safe(legacy_idle_states, &legacy_idle_count)
		&& legacy_idle_states[0].request == request_a && !legacy_idle_states[0].busy
		&& legacy_idle_count == 0) {
		result |= 1u << 15;
	}
	if (!fpm_request_legacy_connection_accepted_is_allowed(NULL)
		&& fpm_request_legacy_connection_accepted_is_allowed(request_a)) {
		result |= 1u << 16;
	}
	fpm_request_latch_connection_accounting_failure();
	if (fpm_request_connection_accounting_has_failed()) {
		result |= 1u << 10;
	}
	fpm_request_connection_accounting_failed = saved_accounting_failed;
	return result;
}

unsigned int fpm_request_context_owner_selftest(void)
{
	fpm_request_context context = {0};

	context.owner_coroutine_id = 41;
	return fpm_request_context_owner_matches(&context, 41)
		&& !fpm_request_context_owner_matches(&context, 42)
		&& !fpm_request_context_owner_matches(&context, 0)
		&& !fpm_request_context_owner_matches(NULL, 41);
}

unsigned int fpm_request_trace_context_selftest(void)
{
	struct fpm_scoreboard_proc_s proc = {0};
	struct fpm_scoreboard_request_s proc_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	char request_identity, other_request_identity, third_request_identity;
	fcgi_request *request = (fcgi_request *) &request_identity;
	fcgi_request *other_request = (fcgi_request *) &other_request_identity;
	fcgi_request *third_request = (fcgi_request *) &third_request_identity;
	fpm_request_context *context = NULL, *other_context = NULL, *duplicate_context = NULL;
	fpm_request_trace_snapshot proc_snapshots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	fpm_request_trace_snapshot source = {0}, copy = {0};
	fpm_request_trace_remote_context remote_first = {0}, remote_second = {0};
	fpm_request_connection_state context_busy_open_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state context_idle_open_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state context_closed_busy_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state context_missing_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	struct timeval response_close_time = {100, 0}, duplicate_response_close_time = {150, 0};
	struct timeval shutdown_start_time = {175, 0}, duplicate_shutdown_start_time = {180, 0}, wrong_shutdown_start_time = {170, 0};
	struct timeval shutdown_time = {200, 0}, duplicate_shutdown_time = {250, 0};
	struct timeval saved_shutdown_tv, saved_shutdown_duration;
	unsigned long long saved_next_key = fpm_request_next_key;
	unsigned long long first_key, second_key, saved_slot_key;
	unsigned long long test_key_counter, test_key;
	unsigned int i, context_index, request_slot_index, other_slot_index;
	unsigned int context_busy_count = 1, context_idle_count = 0, context_closed_busy_count = 1, context_missing_count = 0;
	int context_connection_phases_match = 0;
	unsigned int result = 0;

	if (!fpm_request_contexts_ensure(FPM_REQUEST_SELFTEST_SLOTS)) {
		return 0;
	}
	context_index = fpm_request_context_capacity;
	fpm_request_proc_use_slots(&proc, proc_slots, FPM_REQUEST_SELFTEST_SLOTS);
	for (i = 0; i < fpm_request_context_capacity; i++) {
		if (fpm_request_contexts[i].request) {
			return 0;
		}
		if (context_index == fpm_request_context_capacity) {
			context_index = i;
		}
	}
	if (context_index == fpm_request_context_capacity) {
		return 0;
	}
	test_key_counter = 0;
	test_key = ULLONG_MAX;
	if (fpm_request_allocate_generation_key(&test_key_counter, &test_key)
		&& test_key_counter == 1 && test_key == 1) {
		result |= 1u << 24;
	}
	test_key_counter = ULLONG_MAX - 1;
	test_key = 0;
	if (fpm_request_allocate_generation_key(&test_key_counter, &test_key)
		&& test_key_counter == ULLONG_MAX && test_key == ULLONG_MAX) {
		test_key = 123;
		if (!fpm_request_allocate_generation_key(&test_key_counter, &test_key)
			&& test_key_counter == ULLONG_MAX && test_key == 123) {
			result |= 1u << 25;
		}
	}
	fpm_request_next_key = ULLONG_MAX;
	if (!fpm_request_context_register(request, &proc)
		&& !fpm_request_context_find(request)
		&& !proc.request_slots[0].used && !proc.request_slots[1].used
		&& fpm_request_next_key == ULLONG_MAX) {
		result |= 1u << 26;
	}
	fpm_request_next_key = saved_next_key;
	proc.trace_snapshot = proc_snapshots;
	proc.trace_snapshot_stride = sizeof(proc_snapshots[0]);
	context = fpm_request_context_register(request, &proc);
	if (!context) {
		goto done;
	}
	first_key = context->key;
	context_busy_open_states[0].request = request;
	context_busy_open_states[0].busy = true;
	context_idle_open_states[0].request = request;
	context_closed_busy_states[0].request = request;
	context_closed_busy_states[0].busy = true;
	context_closed_busy_states[0].closed = true;
	context_connection_phases_match = fpm_request_context_connection_matches(context,
		context_busy_open_states, &context_busy_count, 0)
		&& fpm_request_context_connection_matches(context, context_busy_open_states, &context_busy_count, 1)
		&& !fpm_request_context_connection_matches(context, context_idle_open_states, &context_idle_count, 1)
		&& !fpm_request_context_connection_matches(context, context_closed_busy_states, &context_closed_busy_count, 0)
		&& fpm_request_context_connection_matches(context, context_closed_busy_states, &context_closed_busy_count, 1)
		&& !fpm_request_context_connection_matches(context, context_missing_states, &context_missing_count, 1);
	{
		fpm_request_connection_state completion_error_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
		struct fpm_scoreboard_request_s *request_slot = &proc.request_slots[context->slot];
		struct fpm_scoreboard_request_s saved_request_slot = *request_slot;
		fpm_request_trace_snapshot saved_snapshot = proc_snapshots[context->slot];
		unsigned int completion_busy_count = 0;
		int completion_edge;

		request_slot->request_stage = FPM_REQUEST_END;
		request_slot->shutdown_started = 1;
		request_slot->shutdown_started_at = shutdown_start_time;
		request_slot->trace_snapshot_valid = 1;
		request_slot->trace_snapshot_key = first_key;
		proc_snapshots[context->slot].request_key = first_key;
		proc_snapshots[context->slot].frame_count = 1;
		strlcpy(proc_snapshots[context->slot].frames[0].function,
			"preserved-on-accounting-error", sizeof(proc_snapshots[context->slot].frames[0].function));
		completion_error_states[0].request = request;
		completion_error_states[0].busy = true;
		completion_error_states[0].closed = true;
		completion_edge = fpm_request_complete_connection_then_remove_context(completion_error_states,
			&completion_busy_count, request, &proc);
		if (completion_edge == FPM_REQUEST_CONNECTION_STATE_ERROR && completion_busy_count == 0
			&& fpm_request_context_find(request) == context && context->key == first_key
			&& !context->shutdown_complete
			&& request_slot->used && request_slot->key == first_key
			&& request_slot->request_stage == FPM_REQUEST_END && request_slot->shutdown_started
			&& request_slot->shutdown_started_at.tv_sec == shutdown_start_time.tv_sec
			&& request_slot->tv.tv_sec == saved_request_slot.tv.tv_sec
			&& request_slot->tv.tv_usec == saved_request_slot.tv.tv_usec
			&& request_slot->duration.tv_sec == saved_request_slot.duration.tv_sec
			&& request_slot->duration.tv_usec == saved_request_slot.duration.tv_usec
			&& request_slot->trace_snapshot_valid && request_slot->trace_snapshot_key == first_key
			&& proc_snapshots[context->slot].request_key == first_key
			&& !strcmp(proc_snapshots[context->slot].frames[0].function, "preserved-on-accounting-error")
			&& completion_error_states[0].request == request
			&& completion_error_states[0].busy && completion_error_states[0].closed
			&& completion_error_states[0].accounting_invalid) {
			result |= 1u << 30;
		}
		*request_slot = saved_request_slot;
		proc_snapshots[context->slot] = saved_snapshot;
	}
	{
		fpm_request_connection_state close_error_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
		struct fpm_scoreboard_request_s *request_slot = &proc.request_slots[context->slot];
		struct fpm_scoreboard_request_s saved_request_slot = *request_slot;
		fpm_request_trace_snapshot saved_snapshot = proc_snapshots[context->slot];
		struct timeval saved_proc_tv = proc.tv;
		unsigned int close_error_busy_count = 0;
		int close_edge;

		request_slot->request_stage = FPM_REQUEST_END;
		request_slot->shutdown_started = 1;
		request_slot->shutdown_started_at = shutdown_start_time;
		request_slot->trace_snapshot_valid = 1;
		request_slot->trace_snapshot_key = first_key;
		proc_snapshots[context->slot].request_key = first_key;
		proc_snapshots[context->slot].frame_count = 1;
		strlcpy(proc_snapshots[context->slot].frames[0].function,
			"preserved-on-close-error", sizeof(proc_snapshots[context->slot].frames[0].function));
		proc.tv.tv_sec = 333;
		proc.tv.tv_usec = 444;
		close_error_states[0].request = request;
		close_error_states[0].busy = true;
		close_error_states[0].closed = true;
		close_edge = fpm_request_close_connection_before_context_cleanup(close_error_states,
			&close_error_busy_count, request, &proc, &shutdown_time);
		if (close_edge == FPM_REQUEST_CONNECTION_STATE_ERROR && close_error_busy_count == 0
			&& fpm_request_context_find(request) == context && context->key == first_key
			&& !context->shutdown_complete
			&& request_slot->used && request_slot->key == first_key
			&& request_slot->request_stage == FPM_REQUEST_END && request_slot->shutdown_started
			&& request_slot->shutdown_started_at.tv_sec == shutdown_start_time.tv_sec
			&& request_slot->tv.tv_sec == saved_request_slot.tv.tv_sec
			&& request_slot->tv.tv_usec == saved_request_slot.tv.tv_usec
			&& request_slot->duration.tv_sec == saved_request_slot.duration.tv_sec
			&& request_slot->duration.tv_usec == saved_request_slot.duration.tv_usec
			&& request_slot->trace_snapshot_valid && request_slot->trace_snapshot_key == first_key
			&& proc_snapshots[context->slot].request_key == first_key
			&& !strcmp(proc_snapshots[context->slot].frames[0].function, "preserved-on-close-error")
			&& proc.tv.tv_sec == 333 && proc.tv.tv_usec == 444
			&& close_error_states[0].request == request
			&& close_error_states[0].busy && close_error_states[0].closed
			&& close_error_states[0].accounting_invalid) {
			result |= 1u << 31;
		}
		*request_slot = saved_request_slot;
		proc_snapshots[context->slot] = saved_snapshot;
		proc.tv = saved_proc_tv;
	}
	{
		fpm_request_connection_state missing_tracker_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
		fpm_request_connection_state slot_mismatch_states[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
		struct fpm_scoreboard_request_s *request_slot = &proc.request_slots[context->slot];
		struct fpm_scoreboard_request_s saved_request_slot = *request_slot;
		fpm_request_trace_snapshot saved_snapshot = proc_snapshots[context->slot];
		struct timeval saved_proc_tv = proc.tv;
		unsigned int missing_tracker_count = 0, slot_mismatch_count = 1;
		unsigned long long saved_key = context->key;
		int completion_edge, close_edge, slot_mismatch_completion_edge, slot_mismatch_close_edge;

		request_slot->request_stage = FPM_REQUEST_END;
		request_slot->shutdown_started = 1;
		request_slot->shutdown_started_at = shutdown_start_time;
		request_slot->trace_snapshot_valid = 1;
		request_slot->trace_snapshot_key = saved_key;
		proc_snapshots[context->slot].request_key = saved_key;
		proc_snapshots[context->slot].frame_count = 1;
		strlcpy(proc_snapshots[context->slot].frames[0].function,
			"preserved-on-generation-mismatch", sizeof(proc_snapshots[context->slot].frames[0].function));
		proc.tv.tv_sec = 555;
		proc.tv.tv_usec = 666;

		completion_edge = fpm_request_complete_connection_then_remove_context(missing_tracker_states,
			&missing_tracker_count, request, &proc);
		close_edge = fpm_request_close_connection_before_context_cleanup(missing_tracker_states,
			&missing_tracker_count, request, &proc, &shutdown_time);

		slot_mismatch_states[0].request = request;
		slot_mismatch_states[0].busy = true;
		context->key++;
		slot_mismatch_completion_edge = fpm_request_complete_connection_then_remove_context(slot_mismatch_states,
			&slot_mismatch_count, request, &proc);
		slot_mismatch_close_edge = fpm_request_close_connection_before_context_cleanup(slot_mismatch_states,
			&slot_mismatch_count, request, &proc, &shutdown_time);
		context->key = saved_key;

		if (context_connection_phases_match
			&& completion_edge == FPM_REQUEST_CONNECTION_STATE_ERROR && close_edge == FPM_REQUEST_CONNECTION_STATE_ERROR
			&& missing_tracker_count == 0
			&& slot_mismatch_completion_edge == FPM_REQUEST_CONNECTION_STATE_ERROR
			&& slot_mismatch_close_edge == FPM_REQUEST_CONNECTION_STATE_ERROR && slot_mismatch_count == 1
			&& fpm_request_context_find(request) == context && context->key == saved_key
			&& request_slot->used && request_slot->key == saved_key
			&& request_slot->request_stage == FPM_REQUEST_END && request_slot->shutdown_started
			&& request_slot->shutdown_started_at.tv_sec == shutdown_start_time.tv_sec
			&& request_slot->tv.tv_sec == saved_request_slot.tv.tv_sec
			&& request_slot->tv.tv_usec == saved_request_slot.tv.tv_usec
			&& request_slot->duration.tv_sec == saved_request_slot.duration.tv_sec
			&& request_slot->duration.tv_usec == saved_request_slot.duration.tv_usec
			&& request_slot->trace_snapshot_valid && request_slot->trace_snapshot_key == saved_key
			&& proc_snapshots[context->slot].request_key == saved_key
			&& !strcmp(proc_snapshots[context->slot].frames[0].function, "preserved-on-generation-mismatch")
			&& proc.tv.tv_sec == 555 && proc.tv.tv_usec == 666) {
			result |= 1u << 8;
		}
		*request_slot = saved_request_slot;
		proc_snapshots[context->slot] = saved_snapshot;
		proc.tv = saved_proc_tv;
	}
	if (fpm_request_context_matches_reading_headers(request, &proc)) {
		result |= 1u << 13;
	}
	proc.request_slots[context->slot].request_stage = FPM_REQUEST_EXECUTING;
	if (!fpm_request_context_matches_reading_headers(request, &proc)
		&& !fpm_request_context_matches_reading_headers(third_request, &proc)) {
		result |= 1u << 14;
	}
	proc.request_slots[context->slot].request_stage = FPM_REQUEST_READING_HEADERS;
	saved_slot_key = proc.request_slots[context->slot].key;
	proc.request_slots[context->slot].key++;
	if (!fpm_request_context_matches_reading_headers(request, &proc)) {
		result |= 1u << 15;
	}
	proc.request_slots[context->slot].key = saved_slot_key;
	proc.request_slots[context->slot].request_stage = FPM_REQUEST_EXECUTING;
	if (fpm_request_response_close_mark_ending(context, &proc.request_slots[context->slot], &response_close_time)
		&& proc.request_slots[context->slot].request_stage == FPM_REQUEST_END
		&& proc.request_slots[context->slot].tv.tv_sec == response_close_time.tv_sec
		&& fpm_request_response_close_is_deferred(context, &proc.request_slots[context->slot])) {
		result |= 1u << 18;
	}
	{
		struct timeval response_close_tv = proc.request_slots[context->slot].tv;
		if (!fpm_request_response_close_mark_ending(context, &proc.request_slots[context->slot], &duplicate_response_close_time)
			&& proc.request_slots[context->slot].request_stage == FPM_REQUEST_END
			&& proc.request_slots[context->slot].tv.tv_sec == response_close_tv.tv_sec
			&& proc.request_slots[context->slot].tv.tv_usec == response_close_tv.tv_usec) {
			result |= 1u << 23;
		}
	}
	if (fpm_request_response_close_is_deferred(context, &proc.request_slots[context->slot])) {
		result |= 1u << 19;
	}
	{
		struct fpm_scoreboard_request_s *shutdown_slot = &proc.request_slots[context->slot];
		struct timeval unchanged_tv = shutdown_slot->tv;
		struct timeval unchanged_duration = shutdown_slot->duration;
		if (!shutdown_slot->shutdown_started
			&& !fpm_request_slot_mark_shutdown_complete(context, shutdown_slot, &shutdown_time)
			&& !context->shutdown_complete && !shutdown_slot->shutdown_started
			&& shutdown_slot->request_stage == FPM_REQUEST_END
			&& shutdown_slot->tv.tv_sec == unchanged_tv.tv_sec
			&& shutdown_slot->tv.tv_usec == unchanged_tv.tv_usec
			&& shutdown_slot->duration.tv_sec == unchanged_duration.tv_sec
			&& shutdown_slot->duration.tv_usec == unchanged_duration.tv_usec) {
			result |= 1u << 28;
		}
	}
	{
		struct fpm_scoreboard_request_s *shutdown_slot = &proc.request_slots[context->slot];
		unsigned long long saved_key = context->key;
		context->key++;
		if (!fpm_request_slot_mark_shutdown_started(context, shutdown_slot, &wrong_shutdown_start_time)
			&& !shutdown_slot->shutdown_started) {
			context->key = saved_key;
			if (fpm_request_slot_mark_shutdown_started(context, shutdown_slot, &shutdown_start_time)
				&& shutdown_slot->shutdown_started
				&& shutdown_slot->shutdown_started_at.tv_sec == shutdown_start_time.tv_sec
				&& fpm_request_slot_mark_shutdown_started(context, shutdown_slot, &duplicate_shutdown_start_time)
				&& shutdown_slot->shutdown_started_at.tv_sec == shutdown_start_time.tv_sec) {
				result |= 1u << 27;
			}
		} else {
			context->key = saved_key;
		}
	}
	{
		struct fpm_scoreboard_request_s *shutdown_slot = &proc.request_slots[context->slot];
		struct timeval unchanged_tv = shutdown_slot->tv;
		struct timeval unchanged_duration = shutdown_slot->duration;
		shutdown_slot->request_stage = FPM_REQUEST_EXECUTING;
		if (!fpm_request_slot_mark_shutdown_complete(context, shutdown_slot, &shutdown_time)
			&& !context->shutdown_complete && shutdown_slot->shutdown_started
			&& shutdown_slot->request_stage == FPM_REQUEST_EXECUTING
			&& shutdown_slot->tv.tv_sec == unchanged_tv.tv_sec
			&& shutdown_slot->tv.tv_usec == unchanged_tv.tv_usec
			&& shutdown_slot->duration.tv_sec == unchanged_duration.tv_sec
			&& shutdown_slot->duration.tv_usec == unchanged_duration.tv_usec) {
			result |= 1u << 29;
		}
		shutdown_slot->request_stage = FPM_REQUEST_END;
	}
	if (fpm_request_slot_mark_shutdown_complete(context, &proc.request_slots[context->slot], &shutdown_time)
		&& context->shutdown_complete && proc.request_slots[context->slot].shutdown_started
		&& proc.request_slots[context->slot].shutdown_started_at.tv_sec == shutdown_start_time.tv_sec
		&& proc.request_slots[context->slot].request_stage == FPM_REQUEST_FINISHED
		&& proc.request_slots[context->slot].duration.tv_sec == shutdown_time.tv_sec
		&& !fpm_request_response_close_is_deferred(context, &proc.request_slots[context->slot])) {
		result |= 1u << 20;
	}
	saved_shutdown_tv = proc.request_slots[context->slot].tv;
	saved_shutdown_duration = proc.request_slots[context->slot].duration;
	if (context->shutdown_complete
		&& !fpm_request_slot_mark_shutdown_complete(context, &proc.request_slots[context->slot], &duplicate_shutdown_time)
		&& proc.request_slots[context->slot].request_stage == FPM_REQUEST_FINISHED
		&& proc.request_slots[context->slot].tv.tv_sec == saved_shutdown_tv.tv_sec
		&& proc.request_slots[context->slot].tv.tv_usec == saved_shutdown_tv.tv_usec
		&& proc.request_slots[context->slot].duration.tv_sec == saved_shutdown_duration.tv_sec
		&& proc.request_slots[context->slot].duration.tv_usec == saved_shutdown_duration.tv_usec) {
		result |= 1u << 22;
	}
	context->shutdown_complete = false;
	proc.request_slots[context->slot].request_stage = FPM_REQUEST_EXECUTING;
	other_context = fpm_request_context_register(other_request, &proc);
	if (other_context) {
		int independent = other_context != context && other_context->key != first_key
			&& other_context->slot != context->slot
			&& fpm_request_context_find(request) == context
			&& fpm_request_context_find(other_request) == other_context
			&& proc.request_slots[context->slot].used
			&& proc.request_slots[other_context->slot].used
			&& !fpm_request_context_register(third_request, &proc)
			&& !fpm_request_context_find(third_request)
			&& fpm_request_context_find(request) == context
			&& fpm_request_context_find(other_request) == other_context;
		struct fpm_scoreboard_request_s *first_slot = &proc.request_slots[context->slot];
		struct fpm_scoreboard_request_s *second_slot = &proc.request_slots[other_context->slot];
		unsigned long long second_remote_key = other_context->key;
		int remote_isolated, memory_peak_isolated;

		other_slot_index = other_context->slot;
		second_slot->request_stage = FPM_REQUEST_EXECUTING;
#if defined(PHP_COROUTINE) && !defined(ZTS)
		memory_peak_isolated = !fpm_request_slot_store_memory_peak(first_slot, context->key, 1111)
			&& !fpm_request_slot_store_memory_peak(second_slot, other_context->key, 2222)
			&& !first_slot->memory_peak_valid && !second_slot->memory_peak_valid;
#else
		memory_peak_isolated = fpm_request_slot_store_memory_peak(first_slot, context->key, 1111)
			&& fpm_request_slot_store_memory_peak(second_slot, other_context->key, 2222)
			&& !fpm_request_slot_store_memory_peak(first_slot, other_context->key, 3333)
			&& first_slot->memory_peak_valid && first_slot->memory_peak == 1111
			&& second_slot->memory_peak_valid && second_slot->memory_peak == 2222;
#endif
		first_slot->trace_remote_context_key = context->key;
		first_slot->trace_remote_current_execute_data = 0x1111;
		first_slot->trace_remote_path_translated = 0x2222;
		second_slot->trace_remote_context_key = other_context->key;
		second_slot->trace_remote_current_execute_data = 0x3333;
		second_slot->trace_remote_path_translated = 0x4444;
		remote_isolated = fpm_request_trace_remote_context_copy_proc(&proc, context->key, &remote_first)
			&& remote_first.current_execute_data == 0x1111 && remote_first.path_translated == 0x2222
			&& fpm_request_trace_remote_context_copy_proc(&proc, other_context->key, &remote_second)
			&& remote_second.current_execute_data == 0x3333 && remote_second.path_translated == 0x4444;

		memset(&source, 0, sizeof(source));
		source.request_key = first_key;
		source.frame_count = 1;
		strlcpy(source.frames[0].function, "snapshot-slot-first", sizeof(source.frames[0].function));
		int snapshots_isolated = fpm_request_trace_snapshot_publish_proc(&proc, first_key, &source);
		memset(&source, 0, sizeof(source));
		source.request_key = other_context->key;
		source.frame_count = 1;
		strlcpy(source.frames[0].function, "snapshot-slot-second", sizeof(source.frames[0].function));
		snapshots_isolated = snapshots_isolated
			&& fpm_request_trace_snapshot_publish_proc(&proc, other_context->key, &source)
			&& fpm_request_trace_snapshot_copy_proc(&proc, first_key, &copy)
			&& !strcmp(copy.frames[0].function, "snapshot-slot-first");
		second_remote_key = other_context->key;
		int second_snapshot_isolated = snapshots_isolated
			&& fpm_request_trace_snapshot_copy_proc(&proc, second_remote_key, &copy)
			&& !strcmp(copy.frames[0].function, "snapshot-slot-second");
		fpm_scoreboard_trace_snapshot_clear_for_key(&proc, second_remote_key);
		if (snapshots_isolated && second_snapshot_isolated
			&& fpm_request_trace_snapshot_copy_proc(&proc, first_key, &copy)
			&& !strcmp(copy.frames[0].function, "snapshot-slot-first")
			&& !fpm_request_trace_snapshot_copy_proc(&proc, second_remote_key, &copy)
			&& !second_slot->trace_snapshot_valid && !second_slot->trace_snapshot_key) {
			result |= 1u << 12;
		}
		fpm_request_context_remove(other_request, &proc);
		other_context = NULL;
#if defined(PHP_COROUTINE) && !defined(ZTS)
		if (memory_peak_isolated && !first_slot->memory_peak_valid && first_slot->memory_peak == 0
			&& !second_slot->memory_peak_valid && second_slot->memory_peak == 0) {
			result |= 1u << 16;
		}
#else
		if (memory_peak_isolated && first_slot->memory_peak_valid && first_slot->memory_peak == 1111
			&& !second_slot->memory_peak_valid && second_slot->memory_peak == 0) {
			result |= 1u << 16;
		}
#endif
		if (independent && fpm_request_context_find(request) == context
			&& !fpm_request_context_find(other_request)
			&& proc.request_slots[context->slot].used
			&& !proc.request_slots[other_slot_index].used) {
			result |= 1u << 6;
		}
		if (remote_isolated
			&& fpm_request_trace_remote_context_copy_proc(&proc, context->key, &remote_first)
			&& remote_first.current_execute_data == 0x1111 && remote_first.path_translated == 0x2222
			&& !fpm_request_trace_remote_context_copy_proc(&proc, second_remote_key, &remote_second)
			&& !second_slot->trace_remote_context_key
			&& !second_slot->trace_remote_current_execute_data
			&& !second_slot->trace_remote_path_translated) {
			result |= 1u << 11;
		}
	}
	source.request_key = first_key;
	source.frame_count = 1;
	strlcpy(source.frames[0].function, "first-generation", sizeof(source.frames[0].function));
	if (fpm_request_trace_snapshot_publish_proc(&proc, first_key, &source)
		&& fpm_request_trace_snapshot_copy_context(context, &proc, first_key, &copy)
		&& !strcmp(copy.frames[0].function, "first-generation")) {
		result |= (1u << 0) | (1u << 9);
	}
	proc.request_slots[context->slot].request_stage = FPM_REQUEST_READING_HEADERS;
	duplicate_context = fpm_request_context_register(request, &proc);
	if (!duplicate_context && fpm_request_context_find(request) == context
		&& context->admission_invalid && context->key == first_key
		&& proc.request_slots[context->slot].used
		&& proc.request_slots[context->slot].key == first_key
		&& proc.request_slots[context->slot].trace_snapshot_valid
		&& proc.request_slots[context->slot].trace_snapshot_key == first_key
		&& !fpm_request_context_matches_reading_headers(request, &proc)) {
		result |= 1u << 21;
	}
	fpm_request_context_remove(request, &proc);
	context = NULL;
	context = fpm_request_context_register(request, &proc);
	if (!context) {
		goto done;
	}
	second_key = context->key;
	request_slot_index = context->slot;
	if (!proc.request_slots[request_slot_index].memory_peak_valid
		&& proc.request_slots[request_slot_index].memory_peak == 0) {
		result |= 1u << 17;
	}
	proc.request_slots[request_slot_index].request_stage = FPM_REQUEST_EXECUTING;
	if (second_key != first_key && !proc.request_slots[request_slot_index].trace_snapshot_valid
		&& proc.request_slots[request_slot_index].trace_snapshot_key == 0
		&& !fpm_request_trace_snapshot_copy_context(context, &proc, first_key, &copy)
		&& !fpm_request_trace_snapshot_copy_proc(&proc, first_key, &copy)) {
		result |= 1u << 1;
	}
	if (!fpm_request_trace_snapshot_copy_context(context, &proc, second_key, &copy)) {
		result |= 1u << 2;
	}

	memset(&source, 0, sizeof(source));
	source.request_key = second_key;
	source.frame_count = 1;
	strlcpy(source.frames[0].function, "second-generation", sizeof(source.frames[0].function));
	if (fpm_request_trace_snapshot_publish_proc(&proc, second_key, &source)
		&& fpm_request_trace_snapshot_copy_context(context, &proc, second_key, &copy)
		&& !strcmp(copy.frames[0].function, "second-generation")) {
		result |= 1u << 3;
	}
	if (fpm_request_trace_snapshot_copy_proc(&proc, second_key, &copy)
		&& !strcmp(copy.frames[0].function, "second-generation")
		&& !fpm_request_trace_snapshot_copy_proc(&proc, first_key, &copy)) {
		result |= 1u << 10;
	}
	proc.request_slots[request_slot_index].trace_pending = 1;
	proc.request_slots[request_slot_index].trace_pending_key = second_key;

	fpm_request_context_remove(request, &proc);
	if (!fpm_request_context_find(request) && !proc.request_slots[0].used && !proc.request_slots[1].used
		&& !proc.request_slots[request_slot_index].trace_pending
		&& !proc.request_slots[request_slot_index].trace_pending_key
		&& !fpm_request_trace_snapshot_copy_proc(&proc, second_key, &copy)) {
		result |= 1u << 4;
	}
	if (!proc.request_slots[request_slot_index].used
		&& !proc.request_slots[request_slot_index].trace_pending
		&& !proc.request_slots[request_slot_index].trace_pending_key
		&& !proc.request_slots[request_slot_index].trace_snapshot_valid
		&& proc.request_slots[request_slot_index].trace_snapshot_key == 0) {
		result |= 1u << 5;
	}
	context = fpm_request_context_register(other_request, &proc);
	if (context && context->key != second_key && context->slot < proc.request_slot_count
		&& proc.request_slots[context->slot].used) {
		unsigned int other_slot = context->slot;
		fpm_request_context_remove(other_request, &proc);
		if (!fpm_request_context_find(other_request) && !proc.request_slots[other_slot].used) {
			result |= 1u << 7;
		}
	}

done:
	if (fpm_request_context_find(third_request)) {
		fpm_request_context_remove(third_request, &proc);
	}
	if (fpm_request_context_find(other_request)) {
		fpm_request_context_remove(other_request, &proc);
	}
	if (fpm_request_context_find(request)) {
		fpm_request_context_remove(request, &proc);
	}
	memset(&fpm_request_contexts[context_index], 0, sizeof(fpm_request_contexts[context_index]));
	fpm_request_next_key = saved_next_key;
	return result;
}

int fpm_request_monitor_deferred_close_selftest(void)
{
	char request_identity;
	fcgi_request *request = (fcgi_request *) &request_identity;
	fpm_request_context context = {0};
	fpm_request_connection_state busy_open[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state idle_open[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state closed_busy[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	fpm_request_connection_state missing[FPM_REQUEST_CONNECTION_STATE_COUNT] = {{0}};
	unsigned int busy_count = 1, idle_count = 0, closed_busy_count = 1, missing_count = 0;

	context.request = request;
	busy_open[0].request = request;
	busy_open[0].busy = true;
	idle_open[0].request = request;
	closed_busy[0].request = request;
	closed_busy[0].busy = true;
	closed_busy[0].closed = true;

	return fpm_request_defer_connection_close_for_monitor(&context, busy_open, &busy_count, request)
		&& busy_count == 1 && busy_open[0].request == request
		&& busy_open[0].busy && busy_open[0].closed && !busy_open[0].accounting_invalid
		&& fpm_request_defer_connection_close_for_monitor(&context, busy_open, &busy_count, request)
		&& busy_count == 1
		&& !fpm_request_defer_connection_close_for_monitor(&context, idle_open, &idle_count, request)
		&& idle_count == 0 && idle_open[0].request == request
		&& !idle_open[0].busy && !idle_open[0].closed && !idle_open[0].accounting_invalid
		&& fpm_request_defer_connection_close_for_monitor(&context, closed_busy, &closed_busy_count, request)
		&& closed_busy_count == 1 && closed_busy[0].request == request
		&& closed_busy[0].busy && closed_busy[0].closed && !closed_busy[0].accounting_invalid
		&& !fpm_request_defer_connection_close_for_monitor(&context, missing, &missing_count, request)
		&& missing_count == 0 && !missing[0].request;
}
#endif

#if defined(PHP_COROUTINE) && ZEND_DEBUG
int fpm_request_trace_interrupt_selftest(fpm_request_trace_snapshot *snapshot, unsigned long long request_key)
{
	char request_identity;
	char code[512];
	fcgi_request *request = (fcgi_request *) &request_identity;
	fpm_request_context *context = NULL;
	unsigned int i;
	int result = 0;

	if (!snapshot || !request_key || !fpm_request_interrupt_function_active || !php_coro_current_id()
		|| !fpm_request_contexts_ensure(FPM_REQUEST_SELFTEST_SLOTS)) {
		return 0;
	}
	for (i = 0; i < fpm_request_context_capacity; i++) {
		if (fpm_request_contexts[i].request == request) {
			return 0;
		}
		if (!context && !fpm_request_contexts[i].request) {
			context = &fpm_request_contexts[i];
		}
	}
	if (!context) {
		return 0;
	}
	context->request = request;
	context->key = request_key;
	context->owner_coroutine_id = php_coro_current_id();
	context->vm_interrupt = &EG(vm_interrupt);
	context->executing = true;
	snprintf(code, sizeof(code),
		"function __fpm_trace_interrupt_%llu() { $n = 0; for ($i = 0; $i < 4; $i++) { $n += $i; } return $n; } __fpm_trace_interrupt_%llu();",
		request_key, request_key);
	if (fpm_request_trace_mark_pending(context, request_key)
		&& zend_eval_string(code, NULL, "fpm_trace_interrupt_selftest") == SUCCESS
		&& context->trace_interrupt_count == 1
		&& context->trace_pending_key == 0
		&& context->trace_test_snapshot_valid
		&& fpm_request_trace_snapshot_copy_keyed(&context->trace_test_snapshot, request_key, snapshot)
		&& snapshot->frame_count > 0) {
		result = 1;
	}
	memset(context, 0, sizeof(*context));
	return result;
}
#endif

int fpm_request_trace_snapshot_copy_keyed(const fpm_request_trace_snapshot *source, unsigned long long request_key, fpm_request_trace_snapshot *snapshot)
{
	if (!source || !snapshot || !request_key || source->request_key != request_key
		|| source->frame_count > FPM_REQUEST_TRACE_MAX_FRAMES) {
		return 0;
	}
	memcpy(snapshot, source, sizeof(*snapshot));
	return 1;
}

int fpm_request_copy_trace_snapshot_for(fcgi_request *request, unsigned long long request_key, fpm_request_trace_snapshot *snapshot)
{
	fpm_request_context *context = fpm_request_context_find(request);
	struct fpm_scoreboard_proc_s *proc;
	int copied;

	if (!context || !request_key || context->key != request_key || !snapshot) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(NULL, -1, 1);
	if (!proc) {
		return 0;
	}
	copied = fpm_request_trace_snapshot_copy_context(context, proc, request_key, snapshot);
	fpm_scoreboard_proc_release(proc);
	return copied;
}

int fpm_request_trace_slot_key_matches(const struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	unsigned int i, matches = 0;

	if (!proc || !key || !proc->request_slots) {
		return 0;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		const struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key && slot->request_stage == FPM_REQUEST_EXECUTING) {
			matches++;
		}
	}
	return matches == 1;
}

int fpm_request_trace_slot_matches(const struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	unsigned int i, used = 0;
	int matches = 0;

	if (!proc || !key || !proc->request_slots) {
		return 0;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		const struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (!slot->used) {
			continue;
		}
		used++;
		if (slot->key == key && slot->request_stage == FPM_REQUEST_EXECUTING) {
			matches++;
		}
	}
	return used == 1 && matches == 1;
}

int fpm_request_capture_trace_snapshot(fpm_request_trace_snapshot *snapshot, unsigned long long request_key)
{
	zend_execute_data *execute_data;

	if (!snapshot || !request_key) {
		return -1;
	}
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->request_key = request_key;
	execute_data = EG(current_execute_data);
	while (execute_data && snapshot->frame_count < FPM_REQUEST_TRACE_MAX_FRAMES) {
		fpm_request_trace_frame *frame = &snapshot->frames[snapshot->frame_count++];
		zend_function *func = execute_data->func;

		if (func) {
			if (func->common.function_name) {
				strlcpy(frame->function, ZSTR_VAL(func->common.function_name), sizeof(frame->function));
			} else {
				strlcpy(frame->function, "{main}", sizeof(frame->function));
			}
			if (func->common.scope && func->common.scope->name) {
				strlcpy(frame->class_name, ZSTR_VAL(func->common.scope->name), sizeof(frame->class_name));
			}
			if (ZEND_USER_CODE(func->type) && func->op_array.filename) {
				strlcpy(frame->filename, ZSTR_VAL(func->op_array.filename), sizeof(frame->filename));
			}
			if (execute_data->opline) {
				frame->line = execute_data->opline->lineno;
			}
		} else {
			strlcpy(frame->function, "{unknown}", sizeof(frame->function));
		}
		execute_data = execute_data->prev_execute_data;
	}
	if (execute_data) {
		snapshot->truncated = 1;
	}
	return snapshot->frame_count ? 1 : 0;
}

int fpm_request_trace_key_is_current(struct fpm_child_s *child, unsigned long long key)
{
	struct fpm_scoreboard_proc_s *proc;
	int matches;

	if (!child || !key) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(child->wp->scoreboard, child->scoreboard_i, 1);
	if (!proc) {
		return 0;
	}
	matches = fpm_request_trace_slot_matches(proc, key);
	fpm_scoreboard_proc_release(proc);
	return matches;
}

int fpm_request_trace_key_is_current_for_child(struct fpm_child_s *child, unsigned long long key)
{
	struct fpm_scoreboard_proc_s *proc;
	int matches;

	if (!child || !key) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(child->wp->scoreboard, child->scoreboard_i, 1);
	if (!proc) {
		return 0;
	}
	matches = fpm_request_trace_slot_key_matches(proc, key);
	fpm_scoreboard_proc_release(proc);
	return matches;
}

int fpm_request_copy_trace_snapshot_for_child(struct fpm_child_s *child, unsigned long long key, fpm_request_trace_snapshot *snapshot)
{
	struct fpm_scoreboard_proc_s *proc;
	int copied = 0;

	if (!child || !key || !snapshot) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(child->wp->scoreboard, child->scoreboard_i, 1);
	if (!proc) {
		return 0;
	}
	if (fpm_request_trace_slot_key_matches(proc, key)) {
		copied = fpm_request_trace_snapshot_copy_proc(proc, key, snapshot);
	}
	fpm_scoreboard_proc_release(proc);
	return copied;
}

int fpm_request_copy_trace_remote_context_for_child(struct fpm_child_s *child, unsigned long long key, fpm_request_trace_remote_context *remote_context)
{
	struct fpm_scoreboard_proc_s *proc;
	int copied = 0;

	if (!child || !key || !remote_context) {
		return 0;
	}
	proc = fpm_scoreboard_proc_acquire(child->wp->scoreboard, child->scoreboard_i, 1);
	if (!proc) {
		return 0;
	}
	copied = fpm_request_trace_remote_context_copy_proc(proc, key, remote_context);
	fpm_scoreboard_proc_release(proc);
	return copied;
}

typedef enum {
	FPM_TIMEOUT_SLOT_NONE,
	FPM_TIMEOUT_SLOT_UNIQUE,
	FPM_TIMEOUT_SLOT_AMBIGUOUS
} fpm_timeout_slot_selection;

typedef struct {
	unsigned int slot_index;
	unsigned long long key;
	enum fpm_request_stage_e request_stage;
	struct timeval accepted;
	char request_uri[512];
	char request_method[16];
	char script_filename[512];
	char query_string[2048];
} fpm_request_timeout_candidate;

#ifdef PHP_COROUTINE
static bool fpm_request_timeout_timeval_valid(const struct timeval *tv);

static bool fpm_child_terminate_state_table_valid(const struct fpm_child_s *child)
{
	unsigned int i, j;

	if (!child) {
		return false;
	}
	for (i = 0; child->terminate_states && i < child->request_slot_count; i++) {
		const struct fpm_child_terminate_state_s *state = &child->terminate_states[i];
		if (!state->key) {
			if (state->pending_since.tv_sec || state->pending_since.tv_usec) {
				return false;
			}
			continue;
		}
		if (!fpm_request_timeout_timeval_valid(&state->pending_since)) {
			return false;
		}
		for (j = 0; j < i; j++) {
			if (child->terminate_states[j].key == state->key) {
				return false;
			}
		}
	}
	return true;
}

static struct fpm_child_terminate_state_s *fpm_child_terminate_state_find(
	struct fpm_child_s *child, unsigned long long key)
{
	unsigned int i;

	if (!child || !key || !fpm_child_terminate_state_table_valid(child)) {
		return NULL;
	}
	for (i = 0; child->terminate_states && i < child->request_slot_count; i++) {
		if (child->terminate_states[i].key == key) {
			return &child->terminate_states[i];
		}
	}
	return NULL;
}

static struct fpm_child_terminate_state_s *fpm_child_terminate_state_begin(
	struct fpm_child_s *child, unsigned long long key, const struct timeval *now)
{
	unsigned int i;
	struct fpm_child_terminate_state_s *state;

	if (!child || !key || !fpm_request_timeout_timeval_valid(now)
		|| !fpm_child_terminate_state_table_valid(child)) {
		return NULL;
	}
	state = fpm_child_terminate_state_find(child, key);
	if (state) {
		return state;
	}
	for (i = 0; child->terminate_states && i < child->request_slot_count; i++) {
		state = &child->terminate_states[i];
		if (!state->key) {
			state->key = key;
			state->pending_since = *now;
			return state;
		}
	}
	return NULL;
}

static bool fpm_child_terminate_state_clear(struct fpm_child_s *child, unsigned long long key)
{
	struct fpm_child_terminate_state_s *state = fpm_child_terminate_state_find(child, key);
	if (!state) {
		return false;
	}
	memset(state, 0, sizeof(*state));
	return true;
}

static unsigned int fpm_child_terminate_state_prune(
	struct fpm_child_s *child, const struct fpm_scoreboard_proc_s *proc,
	unsigned long long *stale_keys)
{
	unsigned int i, j, stale_count = 0;

	if (!child || !stale_keys || !child->terminate_states) {
		return 0;
	}
	for (i = 0; i < child->request_slot_count; i++) {
		unsigned long long key = child->terminate_states[i].key;
		bool active = false;
		if (!key) {
			continue;
		}
		for (j = 0; proc && proc->request_slots && j < proc->request_slot_count; j++) {
			if (proc->request_slots[j].used && proc->request_slots[j].key == key) {
				active = true;
				break;
			}
		}
		if (!active) {
			stale_keys[stale_count++] = key;
			memset(&child->terminate_states[i], 0, sizeof(child->terminate_states[i]));
		}
	}
	return stale_count;
}

#if HAVE_FPM_TRACE || ZEND_DEBUG
static bool fpm_child_slowlog_state_table_valid(const struct fpm_child_s *child)
{
	unsigned int i, j;

	if (!child) {
		return false;
	}
	for (i = 0; child->slowlog_states && i < child->request_slot_count; i++) {
		const struct fpm_child_slowlog_state_s *state = &child->slowlog_states[i];
		if (!state->key) {
			if (state->logged || state->trace_pending || state->safe_point_logged
				|| state->trace_pending_since.tv_sec || state->trace_pending_since.tv_usec) {
				return false;
			}
			continue;
		}
		if ((state->trace_pending && (!state->logged || state->safe_point_logged
				|| !fpm_request_timeout_timeval_valid(&state->trace_pending_since)))
			|| (!state->trace_pending
				&& (state->trace_pending_since.tv_sec || state->trace_pending_since.tv_usec))
			|| (state->safe_point_logged && !state->logged)) {
			return false;
		}
		for (j = 0; j < i; j++) {
			if (child->slowlog_states[j].key == state->key) {
				return false;
			}
		}
	}
	return true;
}

static struct fpm_child_slowlog_state_s *fpm_child_slowlog_state_find(
	struct fpm_child_s *child, unsigned long long key)
{
	unsigned int i;

	if (!child || !key || !fpm_child_slowlog_state_table_valid(child)) {
		return NULL;
	}
	for (i = 0; child->slowlog_states && i < child->request_slot_count; i++) {
		if (child->slowlog_states[i].key == key) {
			return &child->slowlog_states[i];
		}
	}
	return NULL;
}

static struct fpm_child_slowlog_state_s *fpm_child_slowlog_state_begin(
	struct fpm_child_s *child, unsigned long long key)
{
	unsigned int i;
	struct fpm_child_slowlog_state_s *state;

	if (!child || !key || !child->slowlog_states || !child->request_slot_count) {
		return NULL;
	}
	state = fpm_child_slowlog_state_find(child, key);
	if (state) {
		return state;
	}
	for (i = 0; i < child->request_slot_count; i++) {
		state = &child->slowlog_states[i];
		if (!state->key) {
			memset(state, 0, sizeof(*state));
			state->key = key;
			return state;
		}
	}
	return NULL;
}

static bool fpm_child_slowlog_trace_pending_begin(
	struct fpm_child_slowlog_state_s *state, const struct timeval *now)
{
	if (!state || !state->key || !fpm_request_timeout_timeval_valid(now) || state->safe_point_logged) {
		return false;
	}
	if (state->trace_pending) {
		return state->logged && fpm_request_timeout_timeval_valid(&state->trace_pending_since);
	}
	if (state->trace_pending_since.tv_sec || state->trace_pending_since.tv_usec) {
		return false;
	}
	state->trace_pending = true;
	state->trace_pending_since = *now;
	return true;
}

static bool fpm_child_slowlog_trace_complete(struct fpm_child_slowlog_state_s *state)
{
	if (!state || !state->key || !state->trace_pending || state->safe_point_logged) {
		return false;
	}
	state->trace_pending = false;
	state->safe_point_logged = true;
	state->trace_pending_since.tv_sec = 0;
	state->trace_pending_since.tv_usec = 0;
	return true;
}

static bool fpm_child_slowlog_trace_pending_clear(struct fpm_child_slowlog_state_s *state)
{
	if (!state || !state->key || !state->trace_pending) {
		return false;
	}
	state->trace_pending = false;
	state->trace_pending_since.tv_sec = 0;
	state->trace_pending_since.tv_usec = 0;
	return true;
}

static unsigned int fpm_child_slowlog_state_prune(
	struct fpm_child_s *child, const struct fpm_scoreboard_proc_s *proc,
	unsigned long long *stale_keys)
{
	unsigned int i, j, stale_count = 0;

	if (!child || !stale_keys || !child->slowlog_states) {
		return 0;
	}
	for (i = 0; i < child->request_slot_count; i++) {
		unsigned long long key = child->slowlog_states[i].key;
		bool active = false;
		if (!key) {
			continue;
		}
		for (j = 0; proc && proc->request_slots && j < proc->request_slot_count; j++) {
			if (proc->request_slots[j].used && proc->request_slots[j].key == key) {
				active = true;
				break;
			}
		}
		if (!active) {
			stale_keys[stale_count++] = key;
			memset(&child->slowlog_states[i], 0, sizeof(child->slowlog_states[i]));
		}
	}
	return stale_count;
}
#endif

typedef enum {
	FPM_TIMEOUT_STATE_GATE_ALLOWED,
	FPM_TIMEOUT_STATE_GATE_AMBIGUOUS,
	FPM_TIMEOUT_STATE_GATE_CORRUPT
} fpm_timeout_state_gate_result;

static fpm_timeout_state_gate_result fpm_request_timeout_state_gate(
	const struct fpm_child_s *child, int slot_status)
{
	if (!fpm_child_terminate_state_table_valid(child)
#if HAVE_FPM_TRACE || ZEND_DEBUG
		|| !fpm_child_slowlog_state_table_valid(child)
#endif
		) {
		return FPM_TIMEOUT_STATE_GATE_CORRUPT;
	}
	if (slot_status != FPM_TIMEOUT_SLOT_NONE && slot_status != FPM_TIMEOUT_SLOT_UNIQUE) {
		return FPM_TIMEOUT_STATE_GATE_AMBIGUOUS;
	}
	return FPM_TIMEOUT_STATE_GATE_ALLOWED;
}
#endif

static bool fpm_request_timeout_candidate_copy(
	const struct fpm_scoreboard_proc_s *proc, unsigned int slot_index, fpm_request_timeout_candidate *candidate)
{
	const struct fpm_scoreboard_request_s *slot;

	if (!proc || !candidate || !proc->request_slots || slot_index >= proc->request_slot_count) {
		return false;
	}
	slot = &proc->request_slots[slot_index];
	if (!slot->used || !slot->key) {
		return false;
	}

	candidate->slot_index = slot_index;
	candidate->key = slot->key;
	candidate->request_stage = slot->request_stage;
	candidate->accepted = slot->accepted;
	strlcpy(candidate->request_uri, slot->request_uri, sizeof(candidate->request_uri));
	strlcpy(candidate->request_method, slot->request_method, sizeof(candidate->request_method));
	strlcpy(candidate->script_filename, slot->script_filename, sizeof(candidate->script_filename));
	strlcpy(candidate->query_string, slot->query_string, sizeof(candidate->query_string));
	return true;
}

static bool fpm_request_timeout_timeval_valid(const struct timeval *tv)
{
	return tv && tv->tv_sec >= 0 && tv->tv_usec >= 0 && tv->tv_usec < 1000000;
}

static bool fpm_request_timeout_timeval_not_after(const struct timeval *value, const struct timeval *now)
{
	return value->tv_sec < now->tv_sec
		|| (value->tv_sec == now->tv_sec && value->tv_usec <= now->tv_usec);
}

static bool fpm_request_timeout_stage_valid(enum fpm_request_stage_e stage)
{
	return stage >= FPM_REQUEST_CREATING && stage <= FPM_REQUEST_FINISHED;
}

static bool fpm_request_timeout_candidate_elapsed(
	const fpm_request_timeout_candidate *candidate, const struct timeval *now, int track_finished, struct timeval *elapsed)
{
	if (!candidate || !elapsed || !fpm_request_timeout_timeval_valid(now)
		|| !fpm_request_timeout_timeval_valid(&candidate->accepted)
		|| !fpm_request_timeout_timeval_not_after(&candidate->accepted, now)
		|| !fpm_request_timeout_stage_valid(candidate->request_stage)
		|| candidate->request_stage <= FPM_REQUEST_ACCEPTING
		|| (candidate->request_stage >= FPM_REQUEST_END && !track_finished)) {
		return false;
	}
	timersub(now, &candidate->accepted, elapsed);
	return true;
}

typedef struct {
	struct timeval elapsed;
	bool slowlog_due;
	bool terminate_due;
	bool cooperative_terminate;
} fpm_request_timeout_decision;

static bool fpm_request_timeout_candidate_plan(
	const fpm_request_timeout_candidate *candidate, const struct timeval *now, int track_finished,
	int slowlog_timeout, int terminate_timeout, bool cooperative_enabled, bool candidate_key_unique,
	fpm_request_timeout_decision *decision)
{
	if (!decision) {
		return false;
	}
	memset(decision, 0, sizeof(*decision));
	if (!fpm_request_timeout_candidate_elapsed(candidate, now, track_finished, &decision->elapsed)) {
		return false;
	}
	decision->slowlog_due = slowlog_timeout
		&& candidate->request_stage == FPM_REQUEST_EXECUTING
		&& decision->elapsed.tv_sec >= slowlog_timeout;
	decision->terminate_due = terminate_timeout
		&& decision->elapsed.tv_sec >= terminate_timeout;
	decision->cooperative_terminate = decision->terminate_due
		&& cooperative_enabled && candidate->key && candidate_key_unique
		&& candidate->request_stage == FPM_REQUEST_EXECUTING;
	return true;
}

typedef struct {
	unsigned int slot_index;
	unsigned long long key;
	enum fpm_request_stage_e request_stage;
	bool eligible;
	fpm_request_timeout_decision decision;
} fpm_request_timeout_slot_plan;

static bool fpm_request_timeout_slots_plan(
	const struct fpm_scoreboard_proc_s *proc, const struct timeval *now, int track_finished,
	int slowlog_timeout, int terminate_timeout, bool cooperative_enabled,
	fpm_request_timeout_slot_plan *plans, unsigned int *plan_count)
{
	fpm_request_timeout_slot_plan *planned;
	unsigned int i, j, slot_count, count = 0;

	if (!plan_count) {
		return false;
	}
	*plan_count = 0;
	if (!proc || !plans || !fpm_request_timeout_timeval_valid(now)) {
		return false;
	}
	slot_count = proc->request_slots ? proc->request_slot_count : 0;
	for (i = 0; i < slot_count; i++) {
		const struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (!slot->used) {
			continue;
		}
		if (!slot->key || !fpm_request_timeout_stage_valid(slot->request_stage)
			|| !fpm_request_timeout_timeval_valid(&slot->accepted)
			|| !fpm_request_timeout_timeval_not_after(&slot->accepted, now)) {
			return false;
		}
		for (j = 0; j < i; j++) {
			if (proc->request_slots[j].used && proc->request_slots[j].key == slot->key) {
				return false;
			}
		}
	}
	planned = slot_count ? calloc(slot_count, sizeof(*planned)) : NULL;
	if (slot_count && !planned) {
		return false;
	}
	for (i = 0; i < slot_count; i++) {
		fpm_request_timeout_candidate candidate;
		const struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (!slot->used) {
			continue;
		}
		if (!fpm_request_timeout_candidate_copy(proc, i, &candidate)) {
			free(planned);
			return false;
		}
		planned[count].slot_index = candidate.slot_index;
		planned[count].key = candidate.key;
		planned[count].request_stage = candidate.request_stage;
		planned[count].eligible = fpm_request_timeout_candidate_plan(&candidate, now, track_finished,
			slowlog_timeout, terminate_timeout, cooperative_enabled, true, &planned[count].decision);
		count++;
	}
	if (count) {
		memcpy(plans, planned, count * sizeof(plans[0]));
	}
	free(planned);
	*plan_count = count;
	return true;
}

static fpm_timeout_slot_selection fpm_request_find_timeout_slot(
	const struct fpm_scoreboard_proc_s *proc, unsigned int *slot_index)
{
	unsigned int i, used = 0, selected_index = FPM_REQUEST_SLOT_NONE;

	if (slot_index) {
		*slot_index = FPM_REQUEST_SLOT_NONE;
	}
	if (!proc) {
		return FPM_TIMEOUT_SLOT_NONE;
	}
	for (i = 0; proc->request_slots && i < proc->request_slot_count; i++) {
		if (proc->request_slots[i].used) {
			used++;
			selected_index = i;
		}
	}
	if (used == 0) {
		return FPM_TIMEOUT_SLOT_NONE;
	}
	if (used > 1) {
		return FPM_TIMEOUT_SLOT_AMBIGUOUS;
	}
	if (slot_index) {
		*slot_index = selected_index;
	}
	return FPM_TIMEOUT_SLOT_UNIQUE;
}

#if !defined(PHP_COROUTINE) || ZEND_DEBUG
/* Used by the selftests, which the coroutine release build does not compile. */
static bool fpm_request_timeout_slot_allows_child_state_update(int slot_status)
{
	return slot_status == 0 || slot_status == 1;
}
#endif

static bool fpm_request_timeout_plan_diagnostic_claim(struct fpm_child_s *child)
{
	if (!child || child->ambiguous_timeout_plan_logged) {
		return false;
	}
	child->ambiguous_timeout_plan_logged = true;
	return true;
}

static int fpm_request_select_timeout_slot(struct fpm_scoreboard_proc_s *proc, unsigned long long *key, bool log_multiple)
{
	unsigned int selected_index;
	fpm_timeout_slot_selection selection;
	fpm_request_timeout_candidate candidate;
	static bool multiple_slots_warned = false;

	*key = 0;
	selection = fpm_request_find_timeout_slot(proc, &selected_index);
	if (selection == FPM_TIMEOUT_SLOT_NONE) {
		return 0;
	}
	if (selection == FPM_TIMEOUT_SLOT_AMBIGUOUS) {
		if (log_multiple && !multiple_slots_warned) {
			zlog(ZLOG_ALERT, "multiple active request scoreboard slots found for child %d; slowlog and worker-level timeout handling remain fail-closed", (int) proc->pid);
			multiple_slots_warned = true;
		}
		return -1;
	}

	if (!fpm_request_timeout_candidate_copy(proc, selected_index, &candidate)) {
		return -1;
	}
	*key = candidate.key;
	proc->request_stage = candidate.request_stage;
	proc->accepted = candidate.accepted;
	strlcpy(proc->request_uri, candidate.request_uri, sizeof(proc->request_uri));
	strlcpy(proc->request_method, candidate.request_method, sizeof(proc->request_method));
	strlcpy(proc->script_filename, candidate.script_filename, sizeof(proc->script_filename));
	strlcpy(proc->query_string, candidate.query_string, sizeof(proc->query_string));
	return 1;
}

#if defined(PHP_COROUTINE) && ZEND_DEBUG
unsigned int fpm_request_timeout_slot_selftest(void)
{
	struct fpm_scoreboard_proc_s proc = {0};
	struct fpm_scoreboard_request_s proc_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_scoreboard_request_s swapped_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_scoreboard_request_s invalid_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_child_s gate_child = {0}, gate_child_before;
	struct fpm_child_terminate_state_s gate_terminate_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_child_slowlog_state_s gate_slowlog_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_child_s diagnostic_child_a = {0}, diagnostic_child_b = {0};
	struct fpm_child_terminate_state_s diagnostic_a_terminate_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_child_slowlog_state_s diagnostic_a_slowlog_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_child_terminate_state_s diagnostic_b_terminate_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_child_slowlog_state_s diagnostic_b_slowlog_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	fpm_request_timeout_candidate candidate;
	fpm_request_timeout_decision decision;
	fpm_request_timeout_slot_plan plans[FPM_REQUEST_SELFTEST_SLOTS];
	fpm_request_timeout_slot_plan swapped_plans[FPM_REQUEST_SELFTEST_SLOTS];
	fpm_request_timeout_slot_plan plan_sentinel[FPM_REQUEST_SELFTEST_SLOTS];
	struct fpm_scoreboard_proc_s proc_before, proc_swapped, proc_invalid;
	struct fpm_scoreboard_request_s swap_slot;
	struct timeval now, elapsed;
	unsigned long long key = 99;
	unsigned int slot_index, result = 0, plan_count, swapped_count;

	fpm_request_proc_use_slots(&proc, proc_slots, FPM_REQUEST_SELFTEST_SLOTS);
	fpm_request_child_use_local_states(&gate_child, gate_terminate_states, gate_slowlog_states, FPM_REQUEST_SELFTEST_SLOTS);
	fpm_request_child_use_local_states(&diagnostic_child_a, diagnostic_a_terminate_states, diagnostic_a_slowlog_states, FPM_REQUEST_SELFTEST_SLOTS);
	fpm_request_child_use_local_states(&diagnostic_child_b, diagnostic_b_terminate_states, diagnostic_b_slowlog_states, FPM_REQUEST_SELFTEST_SLOTS);

	proc.request_stage = FPM_REQUEST_INFO;
	strlcpy(proc.request_uri, "unchanged", sizeof(proc.request_uri));
	slot_index = 99;
	if (fpm_request_find_timeout_slot(NULL, &slot_index) == FPM_TIMEOUT_SLOT_NONE
		&& slot_index == FPM_REQUEST_SLOT_NONE
		&& fpm_request_find_timeout_slot(&proc, &slot_index) == FPM_TIMEOUT_SLOT_NONE
		&& slot_index == FPM_REQUEST_SLOT_NONE
		&& fpm_request_select_timeout_slot(&proc, &key, false) == 0
		&& key == 0 && proc.request_stage == FPM_REQUEST_INFO
		&& !strcmp(proc.request_uri, "unchanged")) {
		result |= 1u << 0;
	}

	proc.request_slots[0].used = 1;
	proc.request_slots[0].key = 41;
	proc.request_slots[0].request_stage = FPM_REQUEST_EXECUTING;
	proc.request_slots[0].accepted.tv_sec = 123;
	proc.request_slots[0].accepted.tv_usec = 456;
	strlcpy(proc.request_slots[0].request_uri, "/selected.php?one", sizeof(proc.request_slots[0].request_uri));
	strlcpy(proc.request_slots[0].request_method, "GET", sizeof(proc.request_slots[0].request_method));
	strlcpy(proc.request_slots[0].script_filename, "/srv/selected.php", sizeof(proc.request_slots[0].script_filename));
	strlcpy(proc.request_slots[0].query_string, "one", sizeof(proc.request_slots[0].query_string));
	memset(&candidate, 0, sizeof(candidate));
	if (fpm_request_timeout_candidate_copy(&proc, 0, &candidate)
		&& candidate.slot_index == 0 && candidate.key == 41
		&& candidate.request_stage == FPM_REQUEST_EXECUTING
		&& candidate.accepted.tv_sec == 123 && candidate.accepted.tv_usec == 456
		&& !strcmp(candidate.request_uri, "/selected.php?one")
		&& !strcmp(candidate.request_method, "GET")
		&& !strcmp(candidate.script_filename, "/srv/selected.php")
		&& !strcmp(candidate.query_string, "one")
		&& proc.request_stage == FPM_REQUEST_INFO && !strcmp(proc.request_uri, "unchanged")) {
		result |= 1u << 7;
	}
	if (!fpm_request_timeout_candidate_copy(&proc, FPM_REQUEST_SELFTEST_SLOTS, &candidate)
		&& !fpm_request_timeout_candidate_copy(&proc, 1, &candidate)) {
		result |= 1u << 9;
	}
	proc.request_slots[0].key = 0;
	if (!fpm_request_timeout_candidate_copy(&proc, 0, &candidate)) {
		result |= 1u << 10;
	}
	proc.request_slots[0].key = 41;
	slot_index = 99;
	if (fpm_request_find_timeout_slot(&proc, &slot_index) == FPM_TIMEOUT_SLOT_UNIQUE
		&& slot_index == 0) {
		result |= 1u << 4;
	}
	proc.request_slots[0].used = 0;
	proc.request_slots[1].used = 1;
	proc.request_slots[1].key = 52;
	proc.request_slots[1].request_stage = FPM_REQUEST_END;
	proc.request_slots[1].accepted.tv_sec = 789;
	proc.request_slots[1].accepted.tv_usec = 123;
	strlcpy(proc.request_slots[1].request_uri, "/second.php?two", sizeof(proc.request_slots[1].request_uri));
	strlcpy(proc.request_slots[1].request_method, "POST", sizeof(proc.request_slots[1].request_method));
	strlcpy(proc.request_slots[1].script_filename, "/srv/second.php", sizeof(proc.request_slots[1].script_filename));
	strlcpy(proc.request_slots[1].query_string, "two", sizeof(proc.request_slots[1].query_string));
	slot_index = 99;
	if (fpm_request_find_timeout_slot(&proc, &slot_index) == FPM_TIMEOUT_SLOT_UNIQUE
		&& slot_index == 1) {
		result |= 1u << 5;
	}
	if (fpm_request_timeout_candidate_copy(&proc, 1, &candidate)
		&& candidate.slot_index == 1 && candidate.key == 52
		&& candidate.request_stage == FPM_REQUEST_END
		&& candidate.accepted.tv_sec == 789 && candidate.accepted.tv_usec == 123
		&& !strcmp(candidate.request_uri, "/second.php?two")
		&& !strcmp(candidate.request_method, "POST")
		&& !strcmp(candidate.script_filename, "/srv/second.php")
		&& !strcmp(candidate.query_string, "two")) {
		result |= 1u << 8;
	}
	now.tv_sec = 800;
	now.tv_usec = 123;
	if (!fpm_request_timeout_candidate_elapsed(&candidate, &now, 0, &elapsed)
		&& fpm_request_timeout_candidate_elapsed(&candidate, &now, 1, &elapsed)
		&& elapsed.tv_sec == 11 && elapsed.tv_usec == 0) {
		result |= 1u << 11;
	}
	proc.request_slots[1].used = 0;
	proc.request_slots[0].used = 1;
	key = 0;
	if (fpm_request_select_timeout_slot(&proc, &key, false) == 1
		&& key == 41 && proc.request_stage == FPM_REQUEST_EXECUTING
		&& proc.accepted.tv_sec == 123 && proc.accepted.tv_usec == 456
		&& !strcmp(proc.request_uri, "/selected.php?one")
		&& !strcmp(proc.request_method, "GET")
		&& !strcmp(proc.script_filename, "/srv/selected.php")
		&& !strcmp(proc.query_string, "one")) {
		result |= 1u << 1;
	}
	now.tv_sec = 150;
	now.tv_usec = 789;
	if (fpm_request_timeout_candidate_copy(&proc, 0, &candidate)
		&& fpm_request_timeout_candidate_elapsed(&candidate, &now, 0, &elapsed)
		&& elapsed.tv_sec == 27 && elapsed.tv_usec == 333) {
		result |= 1u << 12;
	}
	candidate.request_stage = FPM_REQUEST_ACCEPTING;
	if (!fpm_request_timeout_candidate_elapsed(&candidate, &now, 1, &elapsed)) {
		result |= 1u << 13;
	}

	proc.request_slots[1].used = 1;
	proc.request_slots[1].key = 42;
	proc.request_slots[1].request_stage = FPM_REQUEST_FINISHED;
	proc.request_slots[1].accepted.tv_sec = 789;
	proc.request_slots[1].accepted.tv_usec = 123;
	now.tv_sec = 800;
	now.tv_usec = 123;
	proc_before = proc;
	if (fpm_request_timeout_candidate_copy(&proc, 0, &candidate)
		&& fpm_request_timeout_candidate_plan(&candidate, &now, 0, 20, 10, true, true, &decision)
		&& decision.elapsed.tv_sec == 676 && decision.elapsed.tv_usec == 999667
		&& decision.slowlog_due && decision.terminate_due && decision.cooperative_terminate) {
		result |= 1u << 15;
	}
	if (fpm_request_timeout_candidate_copy(&proc, 1, &candidate)
		&& fpm_request_timeout_candidate_plan(&candidate, &now, 1, 5, 10, true, true, &decision)
		&& decision.elapsed.tv_sec == 11 && decision.elapsed.tv_usec == 0
		&& !decision.slowlog_due && decision.terminate_due && !decision.cooperative_terminate) {
		result |= 1u << 16;
	}
	if (fpm_request_timeout_candidate_copy(&proc, 1, &candidate)
		&& !fpm_request_timeout_candidate_plan(&candidate, &now, 0, 5, 10, true, true, &decision)) {
		result |= 1u << 17;
	}
	if (fpm_request_timeout_candidate_copy(&proc, 0, &candidate)
		&& fpm_request_timeout_candidate_plan(&candidate, &now, 0, 20, 10, true, false, &decision)
		&& decision.terminate_due && !decision.cooperative_terminate
		&& !memcmp(&proc, &proc_before, sizeof(proc))) {
		result |= 1u << 18;
	}
	plan_count = 99;
	if (fpm_request_timeout_slots_plan(&proc, &now, 0, 20, 10, true, plans, &plan_count)
		&& plan_count == 2
		&& plans[0].slot_index == 0 && plans[0].key == 41 && plans[0].eligible
		&& plans[0].decision.slowlog_due && plans[0].decision.terminate_due
		&& plans[0].decision.cooperative_terminate
		&& plans[0].decision.elapsed.tv_sec == 676 && plans[0].decision.elapsed.tv_usec == 999667
		&& plans[1].slot_index == 1 && plans[1].key == 42 && !plans[1].eligible
		&& !plans[1].decision.slowlog_due && !plans[1].decision.terminate_due
		&& !memcmp(&proc, &proc_before, sizeof(proc))) {
		result |= 1u << 19;
	}
	proc_swapped = proc;
	swap_slot = proc_slots[1];
	memcpy(swapped_slots, proc_slots, sizeof(swapped_slots));
	swapped_slots[0] = swap_slot;
	swapped_slots[1] = proc_slots[0];
	proc_swapped.request_slots = swapped_slots;
	proc_before = proc_swapped;
	if (fpm_request_timeout_slots_plan(&proc_swapped, &now, 1, 20, 10, true,
		swapped_plans, &swapped_count)
		&& swapped_count == 2
		&& swapped_plans[0].key == 42 && swapped_plans[0].eligible
		&& swapped_plans[0].decision.terminate_due && !swapped_plans[0].decision.slowlog_due
		&& !swapped_plans[0].decision.cooperative_terminate
		&& swapped_plans[0].decision.elapsed.tv_sec == 11
		&& swapped_plans[0].decision.elapsed.tv_usec == 0
		&& swapped_plans[1].key == 41 && swapped_plans[1].eligible
		&& swapped_plans[1].decision.slowlog_due && swapped_plans[1].decision.terminate_due
		&& swapped_plans[1].decision.cooperative_terminate
		&& swapped_plans[1].decision.elapsed.tv_sec == plans[0].decision.elapsed.tv_sec
		&& swapped_plans[1].decision.elapsed.tv_usec == plans[0].decision.elapsed.tv_usec
		&& !memcmp(&proc_swapped, &proc_before, sizeof(proc_swapped))) {
		result |= 1u << 20;
	}
	proc_invalid = proc;
	memcpy(invalid_slots, proc_slots, sizeof(invalid_slots));
	proc_invalid.request_slots = invalid_slots;
	proc_invalid.request_slots[1].key = proc_invalid.request_slots[0].key;
	plan_count = 99;
	if (!fpm_request_timeout_slots_plan(&proc_invalid, &now, 0, 20, 10, true, plans, &plan_count)
		&& plan_count == 0 && !memcmp(&proc_invalid.request_slots[0], &proc.request_slots[0],
			sizeof(proc.request_slots[0]))) {
		result |= 1u << 21;
	}
	proc_invalid = proc;
	memcpy(invalid_slots, proc_slots, sizeof(invalid_slots));
	proc_invalid.request_slots = invalid_slots;
	proc_invalid.request_slots[1].key = 0;
	plan_count = 99;
	if (!fpm_request_timeout_slots_plan(&proc_invalid, &now, 0, 20, 10, true, plans, &plan_count)
		&& plan_count == 0) {
		result |= 1u << 22;
	}
	if (fpm_request_timeout_slots_plan(&proc, &now, 1, 20, 10, true, plans, &plan_count)
		&& plan_count == 2 && plans[0].eligible && plans[1].eligible
		&& !plans[1].decision.cooperative_terminate && plans[1].decision.terminate_due) {
		result |= 1u << 23;
	}
	memset(&proc_invalid, 0, sizeof(proc_invalid));
	if (fpm_request_timeout_slots_plan(&proc_invalid, &now, 0, 0, 0, false, plans, &plan_count)
		&& plan_count == 0) {
		result |= 1u << 24;
	}
	memset(plans, 0xa5, sizeof(plans));
	memcpy(plan_sentinel, plans, sizeof(plans));
	proc_invalid = proc;
	memcpy(invalid_slots, proc_slots, sizeof(invalid_slots));
	proc_invalid.request_slots = invalid_slots;
	proc_invalid.request_slots[0].request_stage = (enum fpm_request_stage_e) 99;
	plan_count = 99;
	if (!fpm_request_timeout_slots_plan(&proc_invalid, &now, 0, 20, 10, true, plans, &plan_count)
		&& plan_count == 0 && !memcmp(plans, plan_sentinel, sizeof(plans))) {
		result |= 1u << 25;
	}
	proc_invalid = proc;
	memcpy(invalid_slots, proc_slots, sizeof(invalid_slots));
	proc_invalid.request_slots = invalid_slots;
	proc_invalid.request_slots[1].accepted.tv_usec = 1000000;
	plan_count = 99;
	if (!fpm_request_timeout_slots_plan(&proc_invalid, &now, 0, 20, 10, true, plans, &plan_count)
		&& plan_count == 0 && !memcmp(plans, plan_sentinel, sizeof(plans))) {
		result |= 1u << 26;
	}
	proc_invalid = proc;
	memcpy(invalid_slots, proc_slots, sizeof(invalid_slots));
	proc_invalid.request_slots = invalid_slots;
	proc_invalid.request_slots[1].accepted.tv_sec = -1;
	plan_count = 99;
	if (!fpm_request_timeout_slots_plan(&proc_invalid, &now, 0, 20, 10, true, plans, &plan_count)
		&& plan_count == 0 && !memcmp(plans, plan_sentinel, sizeof(plans))) {
		result |= 1u << 27;
	}
	proc_invalid = proc;
	memcpy(invalid_slots, proc_slots, sizeof(invalid_slots));
	proc_invalid.request_slots = invalid_slots;
	proc_invalid.request_slots[1].accepted.tv_sec = now.tv_sec + 1;
	plan_count = 99;
	if (!fpm_request_timeout_slots_plan(&proc_invalid, &now, 0, 20, 10, true, plans, &plan_count)
		&& plan_count == 0 && !memcmp(plans, plan_sentinel, sizeof(plans))) {
		result |= 1u << 28;
	}
	{
		struct timeval invalid_now = now;
		invalid_now.tv_usec = 1000000;
		plan_count = 99;
		if (!fpm_request_timeout_slots_plan(&proc, &invalid_now, 0, 20, 10, true, plans, &plan_count)
			&& plan_count == 0 && !memcmp(plans, plan_sentinel, sizeof(plans))) {
			result |= 1u << 29;
		}
	}
	{
		struct timeval invalid_now = now;
		invalid_now.tv_sec = -1;
		plan_count = 99;
		if (!fpm_request_timeout_slots_plan(&proc, &invalid_now, 0, 20, 10, true, plans, &plan_count)
			&& plan_count == 0 && !memcmp(plans, plan_sentinel, sizeof(plans))) {
			result |= 1u << 30;
		}
	}
	if (fpm_request_timeout_plan_diagnostic_claim(&diagnostic_child_a)
		&& !fpm_request_timeout_plan_diagnostic_claim(&diagnostic_child_a)
		&& fpm_request_timeout_plan_diagnostic_claim(&diagnostic_child_b)
		&& diagnostic_child_a.ambiguous_timeout_plan_logged
		&& diagnostic_child_b.ambiguous_timeout_plan_logged) {
		result |= 1u << 31;
	}
	slot_index = 99;
	if (fpm_request_find_timeout_slot(&proc, &slot_index) == FPM_TIMEOUT_SLOT_AMBIGUOUS
		&& slot_index == FPM_REQUEST_SLOT_NONE) {
		result |= 1u << 6;
	}
	proc.request_stage = FPM_REQUEST_INFO;
	strlcpy(proc.request_uri, "unchanged", sizeof(proc.request_uri));
	key = 99;
	if (fpm_request_select_timeout_slot(&proc, &key, false) < 0
		&& key == 0 && proc.request_stage == FPM_REQUEST_INFO
		&& !strcmp(proc.request_uri, "unchanged")) {
		result |= 1u << 2;
	}

	proc.request_slots[1].request_stage = FPM_REQUEST_EXECUTING;
	key = 99;
	if (fpm_request_select_timeout_slot(&proc, &key, false) < 0 && key == 0) {
		result |= 1u << 3;
	}
	gate_child.terminate_states[0].key = 701;
	gate_child.terminate_states[0].pending_since.tv_sec = 1;
	gate_child.slowlog_states[0].key = 701;
	gate_child.slowlog_states[0].logged = true;
	gate_child_before = gate_child;
	if (fpm_request_timeout_slot_allows_child_state_update(FPM_TIMEOUT_SLOT_NONE)
		&& fpm_request_timeout_slot_allows_child_state_update(FPM_TIMEOUT_SLOT_UNIQUE)
		&& !fpm_request_timeout_slot_allows_child_state_update(FPM_TIMEOUT_SLOT_AMBIGUOUS)
		&& fpm_request_timeout_state_gate(&gate_child, FPM_TIMEOUT_SLOT_AMBIGUOUS)
			== FPM_TIMEOUT_STATE_GATE_AMBIGUOUS
		&& !memcmp(&gate_child, &gate_child_before, sizeof(gate_child))) {
		gate_child.terminate_states[1] = gate_child.terminate_states[0];
		if (fpm_request_timeout_state_gate(&gate_child, FPM_TIMEOUT_SLOT_AMBIGUOUS)
			== FPM_TIMEOUT_STATE_GATE_CORRUPT) {
			result |= 1u << 14;
		}
	}

	return result;
}

unsigned int fpm_request_slowlog_state_selftest(void)
{
	struct fpm_child_s child = {0};
	struct fpm_child_terminate_state_s terminate_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_child_slowlog_state_s slowlog_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	fpm_request_child_use_local_states(&child, terminate_states, slowlog_states, FPM_REQUEST_SELFTEST_SLOTS);
	struct fpm_scoreboard_proc_s proc = {0};
	struct fpm_scoreboard_request_s proc_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	fpm_request_proc_use_slots(&proc, proc_slots, FPM_REQUEST_SELFTEST_SLOTS);
	unsigned long long stale_keys[FPM_REQUEST_SELFTEST_SLOTS] = {0};
	struct fpm_child_slowlog_state_s *state_a, *state_b;
	struct timeval trace_a_since = {10, 100}, trace_b_since = {11, 100}, trace_check = {12, 100};
	unsigned int stale_count, result = 0;

	state_a = fpm_child_slowlog_state_begin(&child, 101);
	if (state_a && !state_a->logged
		&& state_a == fpm_child_slowlog_state_begin(&child, 101)
		&& !state_a->logged) {
		state_a->logged = true;
		result |= 1u << 0;
	}
	state_b = fpm_child_slowlog_state_begin(&child, 202);
	if (state_b && state_b != state_a && !state_b->logged && state_a && state_a->logged) {
		result |= 1u << 1;
	}
	if (state_b) {
		state_b->logged = true;
	}
	if (fpm_child_slowlog_trace_pending_begin(state_a, &trace_a_since)
		&& fpm_child_slowlog_trace_pending_begin(state_a, &trace_b_since)
		&& state_a->trace_pending_since.tv_sec == trace_a_since.tv_sec
		&& state_a->trace_pending_since.tv_usec == trace_a_since.tv_usec
		&& fpm_child_slowlog_trace_pending_begin(state_b, &trace_b_since)
		&& state_b->trace_pending_since.tv_sec == trace_b_since.tv_sec
		&& state_b->trace_pending_since.tv_usec == trace_b_since.tv_usec
		&& fpm_request_trace_grace_expired(&trace_check, &state_a->trace_pending_since, 2)
		&& !fpm_request_trace_grace_expired(&trace_check, &state_b->trace_pending_since, 2)) {
		result |= 1u << 7;
	}
	if (fpm_child_slowlog_trace_complete(state_a)
		&& state_a->safe_point_logged && !state_a->trace_pending
		&& state_b->trace_pending && !state_b->safe_point_logged) {
		result |= 1u << 8;
	}
	if (!fpm_child_slowlog_trace_pending_begin(state_a, &trace_check)
		&& state_a->safe_point_logged && !state_a->trace_pending
		&& state_b->trace_pending && !state_b->safe_point_logged) {
		result |= 1u << 9;
	}
	if (!fpm_child_slowlog_state_begin(&child, 303)
		&& fpm_child_slowlog_state_find(&child, 101) == state_a
		&& fpm_child_slowlog_state_find(&child, 202) == state_b) {
		result |= 1u << 2;
	}
	proc.request_slots[0].used = 1;
	proc.request_slots[0].key = 202;
	stale_count = fpm_child_slowlog_state_prune(&child, &proc, stale_keys);
	if (stale_count == 1 && stale_keys[0] == 101
		&& !fpm_child_slowlog_state_find(&child, 101)
		&& fpm_child_slowlog_state_find(&child, 202) == state_b
		&& state_b->trace_pending
		&& state_b->trace_pending_since.tv_sec == trace_b_since.tv_sec
		&& state_b->trace_pending_since.tv_usec == trace_b_since.tv_usec) {
		result |= 1u << 3;
	}
	state_a = fpm_child_slowlog_state_begin(&child, 101);
	if (state_a && !state_a->logged && !state_a->safe_point_logged
		&& !state_a->trace_pending && state_a != state_b) {
		result |= 1u << 4;
	}
	if (fpm_child_slowlog_trace_pending_begin(state_a, &trace_a_since)
		&& state_a->trace_pending && !state_a->safe_point_logged
		&& state_b->trace_pending && !state_b->safe_point_logged
		&& state_b->trace_pending_since.tv_sec == trace_b_since.tv_sec
		&& state_b->trace_pending_since.tv_usec == trace_b_since.tv_usec) {
		result |= 1u << 10;
	}
	fpm_child_slowlog_trace_pending_clear(state_a);
	fpm_child_slowlog_trace_pending_clear(state_b);
	proc.request_slots[1].used = 1;
	proc.request_slots[1].key = 101;
	stale_count = fpm_child_slowlog_state_prune(&child, &proc, stale_keys);
	if (stale_count == 0
		&& fpm_child_slowlog_state_find(&child, 101) == state_a
		&& fpm_child_slowlog_state_find(&child, 202) == state_b) {
		result |= 1u << 5;
	}
	proc.request_slots[0].used = 0;
	proc.request_slots[1].used = 0;
	stale_count = fpm_child_slowlog_state_prune(&child, &proc, stale_keys);
	if (stale_count == 2
		&& !fpm_child_slowlog_state_find(&child, 101)
		&& !fpm_child_slowlog_state_find(&child, 202)) {
		result |= 1u << 6;
	}
	if (fpm_child_slowlog_state_table_valid(&child)) {
		result |= 1u << 11;
	}
	state_a = fpm_child_slowlog_state_begin(&child, 301);
	state_b = fpm_child_slowlog_state_begin(&child, 302);
	if (state_a && state_b && fpm_child_slowlog_state_table_valid(&child)) {
		result |= 1u << 12;
	}
	if (state_a && state_b) {
		state_b->key = state_a->key;
		if (!fpm_child_slowlog_state_table_valid(&child)) {
			result |= 1u << 13;
		}
	}
	fpm_request_child_use_local_states(&child, terminate_states, slowlog_states, FPM_REQUEST_SELFTEST_SLOTS);
	child.slowlog_states[0].logged = true;
	if (!fpm_child_slowlog_state_table_valid(&child)) {
		result |= 1u << 14;
	}
	fpm_request_child_use_local_states(&child, terminate_states, slowlog_states, FPM_REQUEST_SELFTEST_SLOTS);
	child.slowlog_states[0].key = 401;
	child.slowlog_states[0].trace_pending = true;
	child.slowlog_states[0].trace_pending_since = trace_a_since;
	if (!fpm_child_slowlog_state_table_valid(&child)) {
		result |= 1u << 15;
	}
	child.slowlog_states[0].logged = true;
	child.slowlog_states[0].safe_point_logged = true;
	if (!fpm_child_slowlog_state_table_valid(&child)) {
		result |= 1u << 16;
	}
	child.slowlog_states[0].trace_pending = false;
	child.slowlog_states[0].safe_point_logged = true;
	child.slowlog_states[0].trace_pending_since.tv_sec = 0;
	child.slowlog_states[0].trace_pending_since.tv_usec = 0;
	child.slowlog_states[0].logged = false;
	if (!fpm_child_slowlog_state_table_valid(&child)) {
		result |= 1u << 17;
	}
	child.slowlog_states[0].logged = true;
	child.slowlog_states[0].trace_pending = true;
	child.slowlog_states[0].safe_point_logged = false;
	child.slowlog_states[0].trace_pending_since.tv_usec = 1000000;
	if (!fpm_child_slowlog_state_table_valid(&child)) {
		result |= 1u << 18;
	}
	return result;
}

unsigned int fpm_request_child_terminate_state_selftest(void)
{
	struct fpm_child_s child = {0};
	struct fpm_child_terminate_state_s terminate_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	struct fpm_child_slowlog_state_s slowlog_states[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	fpm_request_child_use_local_states(&child, terminate_states, slowlog_states, FPM_REQUEST_SELFTEST_SLOTS);
	struct fpm_scoreboard_proc_s proc = {0};
	struct fpm_scoreboard_request_s proc_slots[FPM_REQUEST_SELFTEST_SLOTS] = {{0}};
	fpm_request_proc_use_slots(&proc, proc_slots, FPM_REQUEST_SELFTEST_SLOTS);
	struct timeval first = {10, 100};
	struct timeval retry = {90, 900};
	struct timeval reused = {20, 200};
	unsigned long long stale_keys[FPM_REQUEST_SELFTEST_SLOTS] = {0};
	struct fpm_child_terminate_state_s *state_a, *state_b;
	unsigned int stale_count, result = 0;

	state_a = fpm_child_terminate_state_begin(&child, 101, &first);
	if (state_a && state_a == fpm_child_terminate_state_begin(&child, 101, &retry)
		&& state_a->pending_since.tv_sec == first.tv_sec
		&& state_a->pending_since.tv_usec == first.tv_usec) {
		result |= 1u << 0;
	}
	state_b = fpm_child_terminate_state_begin(&child, 202, &retry);
	if (state_b && state_b != state_a && state_b->pending_since.tv_sec == retry.tv_sec
		&& state_b->pending_since.tv_usec == retry.tv_usec) {
		result |= 1u << 1;
	}
	{
		struct timeval check = {12, 100};
		if (state_a && state_b
			&& !fpm_request_trace_grace_expired(&check, &state_a->pending_since, 3)
			&& fpm_request_trace_grace_expired(&check, &state_a->pending_since, 2)
			&& !fpm_request_trace_grace_expired(&check, &state_b->pending_since, 0)) {
			result |= 1u << 7;
		}
	}
	if (!fpm_child_terminate_state_begin(&child, 303, &reused)
		&& fpm_child_terminate_state_find(&child, 101) == state_a
		&& fpm_child_terminate_state_find(&child, 202) == state_b) {
		result |= 1u << 2;
	}
	if (fpm_child_terminate_state_clear(&child, 101)
		&& !fpm_child_terminate_state_find(&child, 101)
		&& fpm_child_terminate_state_find(&child, 202) == state_b) {
		result |= 1u << 3;
	}
	state_a = fpm_child_terminate_state_begin(&child, 101, &reused);
	if (state_a && state_a->pending_since.tv_sec == reused.tv_sec
		&& state_a->pending_since.tv_usec == reused.tv_usec) {
		result |= 1u << 4;
	}

	proc.request_slots[0].used = 1;
	proc.request_slots[0].key = 202;
	stale_count = fpm_child_terminate_state_prune(&child, &proc, stale_keys);
	if (stale_count == 1 && stale_keys[0] == 101
		&& !fpm_child_terminate_state_find(&child, 101)
		&& fpm_child_terminate_state_find(&child, 202) == state_b) {
		result |= 1u << 5;
	}
	proc.request_slots[0].used = 0;
	stale_count = fpm_child_terminate_state_prune(&child, &proc, stale_keys);
	if (stale_count == 1 && stale_keys[0] == 202
		&& !fpm_child_terminate_state_find(&child, 202)
		&& !fpm_child_terminate_state_find(&child, 101)) {
		result |= 1u << 6;
	}
	if (fpm_child_terminate_state_table_valid(&child)) {
		result |= 1u << 8;
	}
	state_a = fpm_child_terminate_state_begin(&child, 301, &first);
	state_b = fpm_child_terminate_state_begin(&child, 302, &retry);
	if (state_a && state_b && fpm_child_terminate_state_table_valid(&child)) {
		result |= 1u << 9;
	}
	if (state_a && state_b) {
		state_b->key = state_a->key;
		if (!fpm_child_terminate_state_table_valid(&child)) {
			result |= 1u << 10;
		}
	}
	memset(child.terminate_states, 0, sizeof(*child.terminate_states) * FPM_REQUEST_SELFTEST_SLOTS);
	child.terminate_states[0].pending_since.tv_usec = 1;
	if (!fpm_child_terminate_state_table_valid(&child)) {
		result |= 1u << 11;
	}
	memset(child.terminate_states, 0, sizeof(*child.terminate_states) * FPM_REQUEST_SELFTEST_SLOTS);
	child.terminate_states[0].key = 301;
	child.terminate_states[0].pending_since.tv_usec = 1000000;
	if (!fpm_child_terminate_state_table_valid(&child)) {
		result |= 1u << 12;
	}
	child.terminate_states[0].pending_since.tv_sec = -1;
	child.terminate_states[0].pending_since.tv_usec = 0;
	if (!fpm_child_terminate_state_table_valid(&child)) {
		result |= 1u << 13;
	}
	return result;
}
#endif

#if HAVE_FPM_TRACE && defined(PHP_COROUTINE)
/* Slowlog for a worker whose snapshot holds several live requests. The safe-point mailbox is keyed, so each
 * slow request is traced on its own. The child-wide ptrace fallback cannot be attributed to one request and
 * is left to the regular path, which runs again once a single request remains. */
static void fpm_request_ambiguous_slowlog(struct fpm_child_s *child,
	const fpm_request_timeout_candidate *candidate, const struct timeval *now, const struct timeval *elapsed)
{
	struct fpm_child_slowlog_state_s *slowlog_state;
	fpm_request_trace_snapshot snapshot;
	char purified_script_filename[sizeof(candidate->script_filename)];

	slowlog_state = fpm_child_slowlog_state_begin(child, candidate->key);
	if (!slowlog_state) {
		return;
	}
	if (slowlog_state->trace_pending && !slowlog_state->safe_point_logged) {
		if (fpm_request_copy_trace_snapshot_for_child(child, candidate->key, &snapshot)
			&& fpm_php_trace_snapshot(child, &snapshot)) {
			fpm_request_trace_pending_clear_for_child(child, candidate->key);
			fpm_child_slowlog_trace_complete(slowlog_state);
		}
		return;
	}
	if (slowlog_state->logged) {
		return;
	}
	if (fpm_request_trace_pending_publish_for_child(child, candidate->key)
		&& fpm_child_slowlog_trace_pending_begin(slowlog_state, now)) {
		slowlog_state->logged = true;
		str_purify_filename(purified_script_filename, (char *) candidate->script_filename, sizeof(purified_script_filename));
		zlog(ZLOG_WARNING, "[pool %s] child %d, script '%s' (request: \"%s %s%s%s\") executing too slow (%d.%06d sec), requesting worker safe-point snapshot key %llu",
			child->wp->config->name, (int) child->pid, purified_script_filename, candidate->request_method, candidate->request_uri,
			(candidate->query_string[0] ? "?" : ""), candidate->query_string,
			(int) elapsed->tv_sec, (int) elapsed->tv_usec, candidate->key);
	} else {
		fpm_request_trace_pending_clear_for_child(child, candidate->key);
	}
}
#endif

#ifdef PHP_COROUTINE
/* Used when more than one request slot is live in a worker: the request cannot be identified through the
 * legacy proc fields, so the timeout is routed by request key only. The worker-level (non-cooperative)
 * terminate stays suppressed for such snapshots, since it could not spare the sibling requests; only the
 * keyed cooperative mailbox and its per-key grace fallback are issued. */
static void fpm_request_ambiguous_cooperative_terminate(struct fpm_child_s *child,
	const fpm_request_timeout_candidate *candidate, const struct timeval *now)
{
	struct fpm_child_terminate_state_s *terminate_state;
	char purified_script_filename[sizeof(candidate->script_filename)];
	int grace_seconds = child->wp->config->request_terminate_timeout_grace;

	terminate_state = fpm_child_terminate_state_find(child, candidate->key);
	if (terminate_state) {
		if (!fpm_request_trace_grace_expired(now, &terminate_state->pending_since, grace_seconds)) {
			return;
		}
		fpm_request_terminate_pending_clear_for_child(child, candidate->key);
		fpm_child_terminate_state_clear(child, candidate->key);
		fpm_pctl_kill(child->pid, FPM_PCTL_TERM);
		zlog(ZLOG_WARNING, "[pool %s] child %d request key %llu did not reach a cooperative timeout safe point within %ds; terminating worker",
			child->wp->config->name, (int) child->pid, candidate->key, grace_seconds);
		return;
	}

	terminate_state = fpm_child_terminate_state_begin(child, candidate->key, now);
	if (terminate_state && fpm_request_terminate_pending_publish_for_child(child, candidate->key)) {
		str_purify_filename(purified_script_filename, (char *) candidate->script_filename, sizeof(purified_script_filename));
		zlog(ZLOG_WARNING, "[pool %s] child %d, script '%s' (request: \"%s %s%s%s\") execution timed out, requesting cooperative termination for request key %llu",
			child->wp->config->name, (int) child->pid, purified_script_filename, candidate->request_method, candidate->request_uri,
			(candidate->query_string[0] ? "?" : ""), candidate->query_string, candidate->key);
		return;
	}
	fpm_child_terminate_state_clear(child, candidate->key);
	fpm_pctl_kill(child->pid, FPM_PCTL_TERM);
	zlog(ZLOG_WARNING, "[pool %s] child %d request key %llu execution timed out; cooperative termination could not be queued, terminating worker",
		child->wp->config->name, (int) child->pid, candidate->key);
}
#endif

/* Working memory of fpm_request_check_timed_out(), sized by the pool's request slot count. The common small
 * counts live inline; larger pools get one heap block. */
#define FPM_REQUEST_TIMEOUT_INLINE_SLOTS FPM_SCOREBOARD_REQUEST_SLOTS_MIN

typedef struct {
	struct fpm_scoreboard_request_s inline_slots[FPM_REQUEST_TIMEOUT_INLINE_SLOTS];
	fpm_request_timeout_slot_plan inline_plans[FPM_REQUEST_TIMEOUT_INLINE_SLOTS];
	unsigned long long inline_terminate_keys[FPM_REQUEST_TIMEOUT_INLINE_SLOTS];
	unsigned long long inline_slowlog_keys[FPM_REQUEST_TIMEOUT_INLINE_SLOTS];
	void *block;
	struct fpm_scoreboard_request_s *proc_slots;
	fpm_request_timeout_slot_plan *timeout_plans;
	unsigned long long *stale_terminate_keys;
	unsigned long long *stale_slowlog_keys;
} fpm_request_timeout_scratch;

static bool fpm_request_timeout_scratch_init(fpm_request_timeout_scratch *scratch, unsigned int slot_count)
{
	size_t slots_size, plans_size, keys_size, total;
	char *block;

	memset(scratch, 0, sizeof(*scratch));
	if (slot_count <= FPM_REQUEST_TIMEOUT_INLINE_SLOTS) {
		scratch->proc_slots = scratch->inline_slots;
		scratch->timeout_plans = scratch->inline_plans;
		scratch->stale_terminate_keys = scratch->inline_terminate_keys;
		scratch->stale_slowlog_keys = scratch->inline_slowlog_keys;
		return true;
	}
	/* slot_count is an unsigned int, so these products cannot overflow size_t on any supported platform. */
	slots_size = sizeof(struct fpm_scoreboard_request_s) * slot_count;
	plans_size = sizeof(fpm_request_timeout_slot_plan) * slot_count;
	keys_size = sizeof(unsigned long long) * slot_count;
	total = slots_size + plans_size + 2 * keys_size;
	block = malloc(total);
	if (!block) {
		return false;
	}
	scratch->block = block;
	scratch->proc_slots = (struct fpm_scoreboard_request_s *) block;
	scratch->timeout_plans = (fpm_request_timeout_slot_plan *) (block + slots_size);
	scratch->stale_terminate_keys = (unsigned long long *) (block + slots_size + plans_size);
	scratch->stale_slowlog_keys = (unsigned long long *) (block + slots_size + plans_size + keys_size);
	return true;
}

static void fpm_request_timeout_scratch_free(fpm_request_timeout_scratch *scratch)
{
	free(scratch->block);
	scratch->block = NULL;
}

void fpm_request_check_timed_out(struct fpm_child_s *child, struct timeval *now, int terminate_timeout, int slowlog_timeout, int track_finished) /* {{{ */
{
	struct fpm_scoreboard_proc_s proc, *proc_p;
	fpm_request_timeout_candidate candidate = {0};
	fpm_request_timeout_scratch scratch;
	fpm_request_timeout_slot_plan *timeout_plans;
	unsigned int timeout_plan_count, plan_index, slot_count;
	unsigned long long request_key = 0;
	bool cooperative_enabled = false;
#ifdef PHP_COROUTINE
	unsigned long long *stale_terminate_keys;
	unsigned int stale_terminate_count, i;
#if HAVE_FPM_TRACE
	unsigned long long *stale_slowlog_keys;
	unsigned int stale_slowlog_count;
	struct fpm_child_slowlog_state_s *slowlog_state;
#endif
#endif
	int slot_status;
#ifdef PHP_COROUTINE
	fpm_timeout_state_gate_result state_gate;
#endif

	proc_p = fpm_scoreboard_proc_acquire(child->wp->scoreboard, child->scoreboard_i, 1);
	if (!proc_p) {
		zlog(ZLOG_NOTICE, "failed to acquire scoreboard");
		return;
	}

	proc = *proc_p;
	slot_count = proc.request_slot_count;
	/* The request slots are no longer part of the proc header: copy them as well, while the proc is still
	 * locked, so that everything below works on one consistent snapshot. */
	if (!fpm_request_timeout_scratch_init(&scratch, slot_count)) {
		fpm_scoreboard_proc_release(proc_p);
		zlog(ZLOG_WARNING, "[pool %s] child %d: unable to allocate timeout scratch for %u request slots; skipping this check",
			child->wp->config->name, (int) child->pid, slot_count);
		return;
	}
	if (slot_count) {
		memcpy(scratch.proc_slots, proc_p->request_slots, sizeof(*scratch.proc_slots) * slot_count);
	}
	proc.request_slots = scratch.proc_slots;
	timeout_plans = scratch.timeout_plans;
#ifdef PHP_COROUTINE
	stale_terminate_keys = scratch.stale_terminate_keys;
#if HAVE_FPM_TRACE
	stale_slowlog_keys = scratch.stale_slowlog_keys;
#endif
#endif
	fpm_scoreboard_proc_release(proc_p);
#ifdef PHP_COROUTINE
	cooperative_enabled = child->wp->config->request_terminate_timeout_cooperative;
#endif

	slot_status = fpm_request_select_timeout_slot(&proc, &request_key, true);
#ifdef PHP_COROUTINE
	state_gate = fpm_request_timeout_state_gate(child, slot_status);
	if (state_gate == FPM_TIMEOUT_STATE_GATE_CORRUPT) {
		zlog(ZLOG_ALERT, "[pool %s] child %d has corrupt per-generation timeout state; terminating worker",
			child->wp->config->name, (int) child->pid);
		fpm_pctl_kill(child->pid, FPM_PCTL_TERM);
		goto done;
	}
	if (state_gate == FPM_TIMEOUT_STATE_GATE_AMBIGUOUS) {
#else
	if (!fpm_request_timeout_slot_allows_child_state_update(slot_status)) {
#endif
	{
#ifdef PHP_COROUTINE
		bool planned = fpm_request_timeout_slots_plan(&proc, now, track_finished, slowlog_timeout,
			terminate_timeout, cooperative_enabled, timeout_plans, &timeout_plan_count);

		if (slot_status < 0 && fpm_request_timeout_plan_diagnostic_claim(child)) {
			if (planned) {
				for (plan_index = 0; plan_index < timeout_plan_count; plan_index++) {
					const fpm_request_timeout_slot_plan *plan = &timeout_plans[plan_index];
					zlog(ZLOG_DEBUG, "[pool %s] child %d ambiguous timeout snapshot slot %u key %llu stage %d eligible=%d elapsed=%d.%06d slowlog_due=%d terminate_due=%d cooperative_candidate=%d; worker-level terminate suppressed",
						child->wp->config->name, (int) child->pid, plan->slot_index, plan->key,
						(int) plan->request_stage, plan->eligible,
						(int) plan->decision.elapsed.tv_sec, (int) plan->decision.elapsed.tv_usec,
						plan->decision.slowlog_due, plan->decision.terminate_due,
						plan->decision.cooperative_terminate);
				}
			} else {
				zlog(ZLOG_DEBUG, "[pool %s] child %d ambiguous timeout snapshot could not be planned due to invalid or duplicate request generations; actions suppressed",
					child->wp->config->name, (int) child->pid);
			}
		}
		/* Requests are addressed by key: each slow request gets its own safe-point slowlog and, when the pool
		 * opts into cooperative terminate, each overdue request its own cancel. An unplannable (duplicate or
		 * invalid key) snapshot stays fail-closed and issues nothing. */
		if (planned) {
			stale_terminate_count = fpm_child_terminate_state_prune(child, &proc, stale_terminate_keys);
			for (i = 0; i < stale_terminate_count; i++) {
				fpm_request_terminate_pending_clear_for_child(child, stale_terminate_keys[i]);
			}
#if HAVE_FPM_TRACE
			stale_slowlog_count = fpm_child_slowlog_state_prune(child, &proc, stale_slowlog_keys);
			for (i = 0; i < stale_slowlog_count; i++) {
				fpm_request_trace_pending_clear_for_child(child, stale_slowlog_keys[i]);
			}
#endif
			for (plan_index = 0; plan_index < timeout_plan_count; plan_index++) {
				const fpm_request_timeout_slot_plan *plan = &timeout_plans[plan_index];
				fpm_request_timeout_candidate candidate;

				if (!plan->eligible
					|| !fpm_request_timeout_candidate_copy(&proc, plan->slot_index, &candidate)) {
					continue;
				}
#if HAVE_FPM_TRACE
				if (plan->decision.slowlog_due) {
					fpm_request_ambiguous_slowlog(child, &candidate, now, &plan->decision.elapsed);
				}
#endif
				if (cooperative_enabled && plan->decision.terminate_due && plan->decision.cooperative_terminate) {
					fpm_request_ambiguous_cooperative_terminate(child, &candidate, now);
				}
			}
		}
#else
		if (slot_status < 0 && fpm_request_timeout_plan_diagnostic_claim(child)) {
			if (fpm_request_timeout_slots_plan(&proc, now, track_finished, slowlog_timeout,
				terminate_timeout, cooperative_enabled, timeout_plans, &timeout_plan_count)) {
				for (plan_index = 0; plan_index < timeout_plan_count; plan_index++) {
					const fpm_request_timeout_slot_plan *plan = &timeout_plans[plan_index];
					zlog(ZLOG_DEBUG, "[pool %s] child %d ambiguous timeout snapshot slot %u key %llu stage %d eligible=%d elapsed=%d.%06d slowlog_due=%d terminate_due=%d cooperative_candidate=%d; actions suppressed",
						child->wp->config->name, (int) child->pid, plan->slot_index, plan->key,
						(int) plan->request_stage, plan->eligible,
						(int) plan->decision.elapsed.tv_sec, (int) plan->decision.elapsed.tv_usec,
						plan->decision.slowlog_due, plan->decision.terminate_due,
						plan->decision.cooperative_terminate);
				}
			} else {
				zlog(ZLOG_DEBUG, "[pool %s] child %d ambiguous timeout snapshot could not be planned due to invalid or duplicate request generations; actions suppressed",
					child->wp->config->name, (int) child->pid);
			}
		}
#endif
		goto done;
	}
	}
#ifdef PHP_COROUTINE
	stale_terminate_count = fpm_child_terminate_state_prune(child, &proc, stale_terminate_keys);
	for (i = 0; i < stale_terminate_count; i++) {
		fpm_request_terminate_pending_clear_for_child(child, stale_terminate_keys[i]);
	}
#if HAVE_FPM_TRACE
	stale_slowlog_count = fpm_child_slowlog_state_prune(child, &proc, stale_slowlog_keys);
	for (i = 0; i < stale_slowlog_count; i++) {
		fpm_request_trace_pending_clear_for_child(child, stale_slowlog_keys[i]);
	}
	slowlog_state = fpm_child_slowlog_state_begin(child, request_key);
#endif
#endif
	candidate.key = request_key;
	candidate.request_stage = proc.request_stage;
	candidate.accepted = proc.accepted;
#if HAVE_FPM_TRACE
#ifndef PHP_COROUTINE
	if (child->slow_logged_key != request_key
		|| child->slow_logged.tv_sec != proc.accepted.tv_sec
		|| child->slow_logged.tv_usec != proc.accepted.tv_usec) {
		child->slow_logged.tv_sec = 0;
		child->slow_logged.tv_usec = 0;
		child->slow_logged_key = request_key;
		child->trace_logged_key = 0;
		child->trace_pending_since.tv_sec = 0;
		child->trace_pending_since.tv_usec = 0;
	}
#endif
	if (child->trace_request_key && child->trace_request_key != request_key && !child->tracer) {
		child->trace_request_key = 0;
#ifndef PHP_COROUTINE
		child->trace_pending_since.tv_sec = 0;
		child->trace_pending_since.tv_usec = 0;
#endif
	}
#endif
	{
		char purified_script_filename[sizeof(proc.script_filename)];
		struct timeval tv;
		fpm_request_timeout_decision decision;

		if (!fpm_request_timeout_candidate_plan(&candidate, now, track_finished,
			slowlog_timeout, terminate_timeout, cooperative_enabled,
			slot_status == FPM_TIMEOUT_SLOT_UNIQUE, &decision)) {
			goto done;
		}
		tv = decision.elapsed;

#if HAVE_FPM_TRACE && defined(PHP_COROUTINE)
		if (slowlog_state && slowlog_state->trace_pending && !slowlog_state->safe_point_logged
			&& proc.request_stage == FPM_REQUEST_EXECUTING && !child->tracer) {
			fpm_request_trace_snapshot snapshot;
			if (fpm_request_copy_trace_snapshot_for_child(child, request_key, &snapshot)
				&& fpm_php_trace_snapshot(child, &snapshot)) {
				fpm_request_trace_pending_clear_for_child(child, request_key);
				fpm_child_slowlog_trace_complete(slowlog_state);
			} else if (fpm_request_trace_grace_expired(now, &slowlog_state->trace_pending_since,
				child->wp->config->request_slowlog_trace_grace)) {
				fpm_request_trace_pending_clear_for_child(child, request_key);
				fpm_child_slowlog_trace_pending_clear(slowlog_state);
				child->trace_request_key = request_key;
				child->tracer = fpm_php_trace;
				if (fpm_trace_signal(child->pid) < 0) {
					child->tracer = NULL;
					child->trace_request_key = 0;
					zlog(ZLOG_WARNING, "[pool %s] child %d safe-point snapshot key %llu unavailable; ptrace fallback failed",
						child->wp->config->name, (int) child->pid, request_key);
				} else {
					zlog(ZLOG_WARNING, "[pool %s] child %d safe-point snapshot key %llu not ready after grace; falling back to ptrace",
						child->wp->config->name, (int) child->pid, request_key);
				}
			}
		}
#endif

#if HAVE_FPM_TRACE
#ifdef PHP_COROUTINE
		if (slowlog_state && !slowlog_state->logged && decision.slowlog_due) {
#else
		if (child->slow_logged.tv_sec == 0 && decision.slowlog_due) {
#endif
			str_purify_filename(purified_script_filename, proc.script_filename, sizeof(proc.script_filename));
#if defined(PHP_COROUTINE)
			if (fpm_request_trace_pending_publish_for_child(child, request_key)) {
				if (fpm_child_slowlog_trace_pending_begin(slowlog_state, now)) {
					slowlog_state->logged = true;
					zlog(ZLOG_WARNING, "[pool %s] child %d, script '%s' (request: \"%s %s%s%s\") executing too slow (%d.%06d sec), requesting worker safe-point snapshot key %llu",
						child->wp->config->name, (int) child->pid, purified_script_filename, proc.request_method, proc.request_uri,
						(proc.query_string[0] ? "?" : ""), proc.query_string,
						(int) tv.tv_sec, (int) tv.tv_usec, request_key);
				} else {
					fpm_request_trace_pending_clear_for_child(child, request_key);
				}
			}
#else
			child->slow_logged = proc.accepted;
			child->slow_logged_key = request_key;
			child->trace_request_key = request_key;
			child->tracer = fpm_php_trace;
			if (fpm_trace_signal(child->pid) < 0) {
				child->tracer = NULL;
				child->trace_request_key = 0;
				zlog(ZLOG_WARNING, "[pool %s] child %d slowlog trace request key %llu could not be started",
					child->wp->config->name, (int) child->pid, request_key);
			} else {
				zlog(ZLOG_WARNING, "[pool %s] child %d, script '%s' (request: \"%s %s%s%s\") executing too slow (%d.%06d sec), logging key %llu",
					child->wp->config->name, (int) child->pid, purified_script_filename, proc.request_method, proc.request_uri,
					(proc.query_string[0] ? "?" : ""), proc.query_string,
					(int) tv.tv_sec, (int) tv.tv_usec, request_key);
			}
#endif
		}
		else
#endif
		if (decision.terminate_due) {
			str_purify_filename(purified_script_filename, proc.script_filename, sizeof(proc.script_filename));
#if defined(PHP_COROUTINE)
			if (decision.cooperative_terminate) {
				struct fpm_child_terminate_state_s *terminate_state = fpm_child_terminate_state_find(child, request_key);
				if (!terminate_state) {
					terminate_state = fpm_child_terminate_state_begin(child, request_key, now);
					if (terminate_state && fpm_request_terminate_pending_publish_for_child(child, request_key)) {
						zlog(ZLOG_WARNING, "[pool %s] child %d, script '%s' (request: \"%s %s%s%s\") execution timed out (%d.%06d sec), requesting cooperative termination for request key %llu",
							child->wp->config->name, (int) child->pid, purified_script_filename, proc.request_method, proc.request_uri,
							(proc.query_string[0] ? "?" : ""), proc.query_string,
							(int) tv.tv_sec, (int) tv.tv_usec, request_key);
					} else {
						fpm_child_terminate_state_clear(child, request_key);
						fpm_pctl_kill(child->pid, FPM_PCTL_TERM);
						zlog(ZLOG_WARNING, "[pool %s] child %d request key %llu execution timed out; cooperative termination could not be queued, terminating worker",
							child->wp->config->name, (int) child->pid, request_key);
					}
				} else if (fpm_request_trace_grace_expired(now, &terminate_state->pending_since,
					child->wp->config->request_terminate_timeout_grace)) {
					fpm_request_terminate_pending_clear_for_child(child, request_key);
					fpm_child_terminate_state_clear(child, request_key);
					fpm_pctl_kill(child->pid, FPM_PCTL_TERM);
					zlog(ZLOG_WARNING, "[pool %s] child %d request key %llu did not reach a cooperative timeout safe point within %ds; terminating worker",
						child->wp->config->name, (int) child->pid, request_key,
						child->wp->config->request_terminate_timeout_grace);
				}
			} else
#endif
			{
				fpm_pctl_kill(child->pid, FPM_PCTL_TERM);
				zlog(ZLOG_WARNING, "[pool %s] child %d, script '%s' (request: \"%s %s%s%s\") execution timed out (%d.%06d sec), terminating",
					child->wp->config->name, (int) child->pid, purified_script_filename, proc.request_method, proc.request_uri,
					(proc.query_string[0] ? "?" : ""), proc.query_string,
					(int) tv.tv_sec, (int) tv.tv_usec);
			}
		}
	}
done:
	fpm_request_timeout_scratch_free(&scratch);
}
/* }}} */

int fpm_request_is_idle(struct fpm_child_s *child) /* {{{ */
{
	struct fpm_scoreboard_proc_s *proc;

	/* no need in atomicity here */
	proc = fpm_scoreboard_proc_get_from_child(child);
	if (!proc) {
		return 0;
	}

	return proc->request_stage == FPM_REQUEST_ACCEPTING;
}
/* }}} */

int fpm_request_last_activity(struct fpm_child_s *child, struct timeval *tv) /* {{{ */
{
	struct fpm_scoreboard_proc_s *proc;

	if (!tv) return -1;

	proc = fpm_scoreboard_proc_get_from_child(child);
	if (!proc) {
		return -1;
	}

	*tv = proc->tv;

	return 1;
}
/* }}} */
