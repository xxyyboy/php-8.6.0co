	/* (c) 2009 Jerome Loyet */

#include "php.h"
#include "zend_long.h"
#include "SAPI.h"
#include <stdio.h>

#include "fpm_config.h"
#include "fpm_scoreboard.h"
#include "fpm_status.h"
#include "fpm_clock.h"
#include "zlog.h"
#include "fpm_atomic.h"
#include "fpm_conf.h"
#include "fpm_php.h"
#include "ext/standard/html.h"
#include "ext/json/php_json.h"

static char *fpm_status_uri = NULL;
static char *fpm_status_ping_uri = NULL;
static char *fpm_status_ping_response = NULL;

static int fpm_status_request_details_ambiguous(const struct fpm_scoreboard_proc_s *proc)
{
	unsigned int i, used = 0;

	if (!proc) {
		return 0;
	}
	for (i = 0; proc->request_slots && i < proc->request_slot_count; i++) {
		if (proc->request_slots[i].used && ++used > 1) {
			return 1;
		}
	}
	return 0;
}

#define FPM_STATUS_UNKNOWN_STAGE_INDEX (FPM_REQUEST_FINISHED + 1)
#define FPM_STATUS_STAGE_COUNT (FPM_REQUEST_FINISHED + 2)

static void fpm_status_request_slot_times(const struct fpm_scoreboard_request_s *slot,
	const struct timeval *now, struct timeval *age, struct timeval *duration)
{
	struct timeval calculated_age;

	if (!slot || !now || (!age && !duration)) {
		return;
	}
	timersub(now, &slot->accepted, &calculated_age);
	if (calculated_age.tv_sec < 0 || (calculated_age.tv_sec == 0 && calculated_age.tv_usec < 0)) {
		calculated_age.tv_sec = calculated_age.tv_usec = 0;
	}
	if (age) {
		*age = calculated_age;
	}
	if (duration) {
		if (slot->request_stage == FPM_REQUEST_FINISHED) {
			*duration = slot->duration;
		} else {
			*duration = calculated_age;
		}
		if (duration->tv_sec < 0 || (duration->tv_sec == 0 && duration->tv_usec < 0)) {
			duration->tv_sec = duration->tv_usec = 0;
		}
	}
}

static int fpm_status_reduce_request_slots(const struct fpm_scoreboard_proc_s *proc,
	const struct timeval *now, unsigned int stage_counts[FPM_STATUS_STAGE_COUNT],
	unsigned int *occupied_slots, unsigned int *in_flight_slots,
	struct timeval *oldest_age, struct timeval *longest_duration)
{
	unsigned int i;

	if (!proc || !now || !stage_counts || !occupied_slots || !in_flight_slots
		|| !oldest_age || !longest_duration) {
		return 0;
	}
	memset(stage_counts, 0, sizeof(*stage_counts) * FPM_STATUS_STAGE_COUNT);
	*occupied_slots = 0;
	*in_flight_slots = 0;
	oldest_age->tv_sec = oldest_age->tv_usec = 0;
	longest_duration->tv_sec = longest_duration->tv_usec = 0;

	for (i = 0; proc->request_slots && i < proc->request_slot_count; i++) {
		const struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		struct timeval age, duration;
		unsigned int stage;

		if (!slot->used) {
			continue;
		}
		(*occupied_slots)++;
		if (slot->request_stage >= FPM_REQUEST_CREATING && slot->request_stage <= FPM_REQUEST_FINISHED) {
			stage = (unsigned int) slot->request_stage;
		} else {
			stage = FPM_STATUS_UNKNOWN_STAGE_INDEX;
		}
		stage_counts[stage]++;

		fpm_status_request_slot_times(slot, now, &age, &duration);
		if (*occupied_slots == 1 || timercmp(&age, oldest_age, >)) {
			*oldest_age = age;
		}
		if (slot->request_stage != FPM_REQUEST_FINISHED) {
			(*in_flight_slots)++;
		}
		if (timercmp(&duration, longest_duration, >)) {
			*longest_duration = duration;
		}
	}
	return 1;
}

static int fpm_status_request_shutdown_details(const struct fpm_scoreboard_request_s *slot,
	const struct timeval *now, unsigned long *duration_microseconds)
{
	struct timeval end, duration;

	if (!slot || !now || !duration_microseconds || !slot->shutdown_started) {
		return 0;
	}
	end = slot->request_stage == FPM_REQUEST_FINISHED ? slot->tv : *now;
	timersub(&end, &slot->shutdown_started_at, &duration);
	if (duration.tv_sec < 0 || (duration.tv_sec == 0 && duration.tv_usec < 0)) {
		duration.tv_sec = duration.tv_usec = 0;
	}
	*duration_microseconds = (unsigned long) duration.tv_sec * 1000000UL + (unsigned long) duration.tv_usec;
	return 1;
}

static const char *fpm_status_memory_peak_value(const struct fpm_scoreboard_request_s *slot,
	char *buffer, size_t buffer_size)
{
	if (!slot || !slot->memory_peak_valid || !buffer || !buffer_size
		|| snprintf(buffer, buffer_size, "%zu", slot->memory_peak) >= buffer_size) {
		return "null";
	}
	return buffer;
}

static const char *fpm_status_request_cpu_value(const struct fpm_scoreboard_request_s *slot,
	const struct timeval *duration, double tick_rate, char *buffer, size_t buffer_size)
{
#ifdef HAVE_TIMES
	double wall_seconds, cpu_ticks, cpu_percent;
	int written;

	if (!slot || !slot->request_cpu_valid || !duration || !buffer || !buffer_size) {
		return "null";
	}
	wall_seconds = (double) duration->tv_sec + (double) duration->tv_usec / 1000000.0;
	cpu_ticks = (double) slot->request_cpu.tms_utime + (double) slot->request_cpu.tms_stime
		+ (double) slot->request_cpu.tms_cutime + (double) slot->request_cpu.tms_cstime;
	if (wall_seconds <= 0.0 || tick_rate <= 0.0 || cpu_ticks < 0.0) {
		return "null";
	}
	cpu_percent = cpu_ticks / tick_rate / wall_seconds * 100.0;
	written = snprintf(buffer, buffer_size, "%.2f", cpu_percent);
	if (written < 0 || (size_t) written >= buffer_size) {
		return "null";
	}
	return buffer;
#else
	(void) slot;
	(void) duration;
	(void) tick_rate;
	(void) buffer;
	(void) buffer_size;
	return "null";
#endif
}

static double fpm_status_request_cpu_tick_rate(void)
{
#ifdef HAVE_TIMES
	return fpm_scoreboard_get_tick();
#else
	return 0.0;
#endif
}

static char *fpm_status_annotate_ambiguous_request_details(char *buffer, const struct fpm_scoreboard_proc_s *proc)
{
	char *annotated_buffer;
	size_t buffer_length;

	if (!buffer || !fpm_status_request_details_ambiguous(proc)) {
		return buffer;
	}
	buffer_length = strlen(buffer);
	if (!buffer_length || buffer[buffer_length - 1] != '}') {
		return buffer;
	}
	buffer[buffer_length - 1] = '\0';
	spprintf(&annotated_buffer, 0, "%s,\"request details ambiguous\":true}", buffer);
	efree(buffer);
	return annotated_buffer;
}

#if defined(PHP_COROUTINE) && ZEND_DEBUG
unsigned int fpm_status_request_details_selftest(void)
{
	struct fpm_scoreboard_proc_s proc = {0};
	struct fpm_scoreboard_proc_s reversed = {0};
	struct fpm_scoreboard_request_s proc_slots[FPM_SCOREBOARD_REQUEST_SLOTS_MIN] = {{0}};
	struct fpm_scoreboard_request_s reversed_slots[FPM_SCOREBOARD_REQUEST_SLOTS_MIN] = {{0}};
	struct timeval now = {100, 0}, oldest_age, longest_duration;
	struct timeval reversed_oldest_age, reversed_longest_duration;
	char *buffer;
	char memory_peak_buffer[3 * sizeof(size_t) + 1];
#ifdef HAVE_TIMES
	char request_cpu_buffer[48];
	const char *request_cpu_value;
#endif
	unsigned int stage_counts[FPM_STATUS_STAGE_COUNT], reversed_stage_counts[FPM_STATUS_STAGE_COUNT];
	unsigned int occupied_slots, in_flight_slots, reversed_occupied_slots, reversed_in_flight_slots;
	unsigned int result = 0;

	proc.request_slots = proc_slots;
	proc.request_slot_count = FPM_SCOREBOARD_REQUEST_SLOTS_MIN;
	reversed.request_slots = reversed_slots;
	reversed.request_slot_count = FPM_SCOREBOARD_REQUEST_SLOTS_MIN;
	if (!fpm_status_request_details_ambiguous(&proc)) {
		result |= 1u << 0;
	}
	proc.request_slots[0].used = 1;
	if (!fpm_status_request_details_ambiguous(&proc)) {
		result |= 1u << 1;
	}
	proc.request_slots[1].used = 1;
	if (fpm_status_request_details_ambiguous(&proc)) {
		result |= 1u << 2;
	}
	proc.request_slots[1].used = 0;
	if (!fpm_status_request_details_ambiguous(&proc)) {
		result |= 1u << 3;
	}

	buffer = estrdup("{\"pid\":1}");
	if (fpm_status_annotate_ambiguous_request_details(buffer, &proc) == buffer
		&& !strcmp(buffer, "{\"pid\":1}")) {
		result |= 1u << 4;
	}
	efree(buffer);
	proc.request_slots[1].used = 1;
	buffer = estrdup("{\"pid\":1}");
	buffer = fpm_status_annotate_ambiguous_request_details(buffer, &proc);
	if (buffer && !strcmp(buffer, "{\"pid\":1,\"request details ambiguous\":true}")) {
		result |= 1u << 5;
	}
	if (buffer) {
		efree(buffer);
	}
	if (!strcmp(fpm_status_memory_peak_value(&proc.request_slots[0], memory_peak_buffer,
		sizeof(memory_peak_buffer)), "null")) {
		result |= 1u << 6;
	}
	proc.request_slots[0].memory_peak = 123456;
	proc.request_slots[0].memory_peak_valid = 1;
	if (!strcmp(fpm_status_memory_peak_value(&proc.request_slots[0], memory_peak_buffer,
		sizeof(memory_peak_buffer)), "123456")) {
		result |= 1u << 7;
	}

	memset(&proc, 0, sizeof(proc));
	memset(proc_slots, 0, sizeof(proc_slots));
	proc.request_slots = proc_slots;
	proc.request_slot_count = FPM_SCOREBOARD_REQUEST_SLOTS_MIN;
	if (!fpm_status_reduce_request_slots(NULL, &now, stage_counts, &occupied_slots,
		&in_flight_slots, &oldest_age, &longest_duration)
		&& fpm_status_reduce_request_slots(&proc, &now, stage_counts, &occupied_slots,
			&in_flight_slots, &oldest_age, &longest_duration)
		&& occupied_slots == 0 && in_flight_slots == 0
		&& oldest_age.tv_sec == 0 && longest_duration.tv_sec == 0) {
		result |= 1u << 8;
	}
	proc.request_slots[0].used = 1;
	proc.request_slots[0].request_stage = FPM_REQUEST_EXECUTING;
	proc.request_slots[0].accepted.tv_sec = 95;
	proc.request_slots[1].used = 1;
	proc.request_slots[1].request_stage = FPM_REQUEST_FINISHED;
	proc.request_slots[1].accepted.tv_sec = 80;
	proc.request_slots[1].duration.tv_sec = 7;
	if (fpm_status_reduce_request_slots(&proc, &now, stage_counts, &occupied_slots,
		&in_flight_slots, &oldest_age, &longest_duration)
		&& occupied_slots == 2 && in_flight_slots == 1
		&& stage_counts[FPM_REQUEST_EXECUTING] == 1
		&& stage_counts[FPM_REQUEST_FINISHED] == 1
		&& stage_counts[FPM_STATUS_UNKNOWN_STAGE_INDEX] == 0
		&& oldest_age.tv_sec == 20 && oldest_age.tv_usec == 0
		&& longest_duration.tv_sec == 7 && longest_duration.tv_usec == 0) {
		result |= 1u << 9;
	}
	reversed = proc;
	memcpy(reversed_slots, proc_slots, sizeof(reversed_slots));
	reversed.request_slots = reversed_slots;
	{
		struct fpm_scoreboard_request_s slot = reversed.request_slots[0];
		reversed.request_slots[0] = reversed.request_slots[1];
		reversed.request_slots[1] = slot;
	}
	if (fpm_status_reduce_request_slots(&reversed, &now, reversed_stage_counts,
		&reversed_occupied_slots, &reversed_in_flight_slots, &reversed_oldest_age, &reversed_longest_duration)
		&& reversed_occupied_slots == occupied_slots && reversed_in_flight_slots == in_flight_slots
		&& !memcmp(stage_counts, reversed_stage_counts, sizeof(stage_counts))
		&& oldest_age.tv_sec == reversed_oldest_age.tv_sec && oldest_age.tv_usec == reversed_oldest_age.tv_usec
		&& longest_duration.tv_sec == reversed_longest_duration.tv_sec
		&& longest_duration.tv_usec == reversed_longest_duration.tv_usec) {
		result |= 1u << 10;
	}
	memset(&proc, 0, sizeof(proc));
	memset(proc_slots, 0, sizeof(proc_slots));
	proc.request_slots = proc_slots;
	proc.request_slot_count = FPM_SCOREBOARD_REQUEST_SLOTS_MIN;
	proc.request_slots[0].used = 1;
	proc.request_slots[0].request_stage = (enum fpm_request_stage_e) -1;
	proc.request_slots[0].accepted.tv_sec = 101;
	if (fpm_status_reduce_request_slots(&proc, &now, stage_counts, &occupied_slots,
		&in_flight_slots, &oldest_age, &longest_duration)
		&& occupied_slots == 1 && in_flight_slots == 1
		&& stage_counts[FPM_STATUS_UNKNOWN_STAGE_INDEX] == 1
		&& oldest_age.tv_sec == 0 && oldest_age.tv_usec == 0
		&& longest_duration.tv_sec == 0 && longest_duration.tv_usec == 0) {
		result |= 1u << 11;
	}
	proc.request_slots[0].request_stage = FPM_REQUEST_EXECUTING;
	proc.request_slots[0].accepted.tv_sec = 101;
	{
		struct timeval slot_age, slot_duration;
		fpm_status_request_slot_times(&proc.request_slots[0], &now, &slot_age, &slot_duration);
		if (slot_age.tv_sec == 0 && slot_age.tv_usec == 0
			&& slot_duration.tv_sec == 0 && slot_duration.tv_usec == 0
			&& fpm_status_reduce_request_slots(&proc, &now, stage_counts, &occupied_slots,
				&in_flight_slots, &oldest_age, &longest_duration)
			&& longest_duration.tv_sec == 0 && longest_duration.tv_usec == 0) {
			result |= 1u << 12;
		}
	}
	proc.request_slots[0].request_stage = FPM_REQUEST_FINISHED;
	proc.request_slots[0].duration.tv_sec = -1;
	{
		struct timeval slot_duration;
		fpm_status_request_slot_times(&proc.request_slots[0], &now, NULL, &slot_duration);
		if (slot_duration.tv_sec == 0 && slot_duration.tv_usec == 0
			&& fpm_status_reduce_request_slots(&proc, &now, stage_counts, &occupied_slots,
				&in_flight_slots, &oldest_age, &longest_duration)
			&& longest_duration.tv_sec == 0 && longest_duration.tv_usec == 0) {
			result |= 1u << 13;
		}
	}
#ifdef HAVE_TIMES
	proc.request_slots[0].request_cpu_valid = 0;
	if (!strcmp(fpm_status_request_cpu_value(&proc.request_slots[0], &now, 100.0,
		request_cpu_buffer, sizeof(request_cpu_buffer)), "null")) {
		result |= 1u << 14;
	}
	proc.request_slots[0].request_cpu_valid = 1;
	proc.request_slots[0].request_cpu.tms_utime = 100;
	{
		struct timeval one_second = {1, 0};
		request_cpu_value = fpm_status_request_cpu_value(&proc.request_slots[0], &one_second, 100.0,
			request_cpu_buffer, sizeof(request_cpu_buffer));
		{
			double request_cpu_percent = 0.0;
			if (request_cpu_value == request_cpu_buffer
				&& sscanf(request_cpu_value, "%lf", &request_cpu_percent) == 1
				&& request_cpu_percent > 0.0 && request_cpu_percent < 101.0) {
				result |= 1u << 15;
			}
		}
	}
#endif
	{
		unsigned long shutdown_duration_us = 1;
		struct timeval later_now = {101, 0};
		if (!fpm_status_request_shutdown_details(&proc.request_slots[0], &now, &shutdown_duration_us)
			&& shutdown_duration_us == 1) {
			result |= 1u << 16;
		}
		proc.request_slots[0].shutdown_started = 1;
		proc.request_slots[0].shutdown_started_at.tv_sec = 90;
		proc.request_slots[0].request_stage = FPM_REQUEST_END;
		if (fpm_status_request_shutdown_details(&proc.request_slots[0], &now, &shutdown_duration_us)
			&& shutdown_duration_us == 10000000UL
			&& fpm_status_request_shutdown_details(&proc.request_slots[0], &later_now, &shutdown_duration_us)
			&& shutdown_duration_us == 11000000UL) {
			result |= 1u << 17;
		}
		proc.request_slots[0].request_stage = FPM_REQUEST_FINISHED;
		proc.request_slots[0].tv.tv_sec = 102;
		if (fpm_status_request_shutdown_details(&proc.request_slots[0], &later_now, &shutdown_duration_us)
			&& shutdown_duration_us == 12000000UL) {
			result |= 1u << 18;
		}
	}
	return result;
}
#endif

int fpm_status_init_child(struct fpm_worker_pool_s *wp) /* {{{ */
{
	if (!wp || !wp->config) {
		zlog(ZLOG_ERROR, "unable to init fpm_status because conf structure is NULL");
		return -1;
	}

	if (wp->config->pm_status_path) {
		fpm_status_uri = strdup(wp->config->pm_status_path);
	}

	if (wp->config->ping_path) {
		if (!wp->config->ping_response) {
			zlog(ZLOG_ERROR, "[pool %s] ping is set (%s) but ping.response is not set.", wp->config->name, wp->config->ping_path);
			return -1;
		}
		fpm_status_ping_uri = strdup(wp->config->ping_path);
		fpm_status_ping_response = strdup(wp->config->ping_response);
	}

	return 0;
}
/* }}} */

static char *fpm_status_escape(const char *str, bool encode_html, bool encode_json, zend_string **tmp)
{
	char *escaped;

	*tmp = NULL;
	if (str[0] == '\0') {
		return NULL;
	}
	if (encode_html) {
		*tmp = php_escape_html_entities_ex((const unsigned char *) str, strlen(str), 1,
				ENT_DISALLOWED | ENT_HTML_DOC_XML1 | ENT_COMPAT, NULL, /* double_encode */ 1, /* quiet */ 0);
		return ZSTR_VAL(*tmp);
	}
	if (encode_json) {
		*tmp = php_json_encode_string(str, strlen(str), PHP_JSON_INVALID_UTF8_IGNORE);
		escaped = ZSTR_VAL(*tmp);
		/* remove quotes around the string */
		if (ZSTR_LEN(*tmp) >= 2) {
			escaped[ZSTR_LEN(*tmp) - 1] = '\0';
			++escaped;
		}
		return escaped;
	}
	return (char *) str;
}

int fpm_status_export_to_zval(zval *status)
{
	struct fpm_scoreboard_s *scoreboard_p;
	struct fpm_scoreboard_proc_s *proc_p;
	zval fpm_proc_stats, fpm_proc_stat;
	time_t now_epoch;
	struct timeval duration, now;
	double cpu;
	int i;

	scoreboard_p = fpm_scoreboard_copy(NULL, 1);
	if (!scoreboard_p) {
		return -1;
	}

	now_epoch = time(NULL);
	fpm_clock_get(&now);

	array_init(status);
	add_assoc_string(status, "pool",  scoreboard_p->pool);
	add_assoc_string(status, "process-manager", PM2STR( scoreboard_p->pm));
	add_assoc_long(status, "start-time",  scoreboard_p->start_epoch);
	add_assoc_long(status, "start-since", now_epoch -  scoreboard_p->start_epoch);
	add_assoc_long(status, "accepted-conn",  scoreboard_p->requests);
	add_assoc_long(status, "listen-queue",  scoreboard_p->lq);
	add_assoc_long(status, "max-listen-queue",  scoreboard_p->lq_max);
	add_assoc_long(status, "listen-queue-len",  scoreboard_p->lq_len);
	add_assoc_long(status, "idle-processes",  scoreboard_p->idle);
	add_assoc_long(status, "active-processes",  scoreboard_p->active);
	add_assoc_long(status, "total-processes",  scoreboard_p->idle +  scoreboard_p->active);
	add_assoc_long(status, "max-active-processes",  scoreboard_p->active_max);
	add_assoc_long(status, "max-children-reached",  scoreboard_p->max_children_reached);
	add_assoc_long(status, "slow-requests",  scoreboard_p->slow_rq);
	add_assoc_long(status, "memory-peak",  scoreboard_p->memory_peak);

	array_init(&fpm_proc_stats);
	for(i = 0; i < scoreboard_p->nprocs; i++) {
		proc_p = &scoreboard_p->procs[i];
		if (!proc_p->used) {
			continue;
		}
		/* prevent NaN */
		if (proc_p->cpu_duration.tv_sec == 0 && proc_p->cpu_duration.tv_usec == 0) {
			cpu = 0.;
		} else {
			cpu = (proc_p->last_request_cpu.tms_utime + proc_p->last_request_cpu.tms_stime + proc_p->last_request_cpu.tms_cutime +
					proc_p->last_request_cpu.tms_cstime) / fpm_scoreboard_get_tick() /
					(proc_p->cpu_duration.tv_sec + proc_p->cpu_duration.tv_usec / 1000000.) * 100.;
		}

		array_init(&fpm_proc_stat);
		add_assoc_long(&fpm_proc_stat, "pid", proc_p->pid);
		add_assoc_string(&fpm_proc_stat, "state", fpm_request_get_stage_name(proc_p->request_stage));
		add_assoc_long(&fpm_proc_stat, "start-time", proc_p->start_epoch);
		add_assoc_long(&fpm_proc_stat, "start-since", now_epoch - proc_p->start_epoch);
		add_assoc_long(&fpm_proc_stat, "requests", proc_p->requests);
		if (proc_p->request_stage == FPM_REQUEST_ACCEPTING) {
			duration = proc_p->duration;
		} else {
			timersub(&now, &proc_p->accepted, &duration);
		}
		add_assoc_long(&fpm_proc_stat, "request-duration", duration.tv_sec * 1000000UL + duration.tv_usec);
		add_assoc_string(&fpm_proc_stat, "request-method", proc_p->request_method[0] != '\0' ? proc_p->request_method : "-");
		add_assoc_string(&fpm_proc_stat, "request-uri", proc_p->request_uri);
		add_assoc_string(&fpm_proc_stat, "query-string", proc_p->query_string);
		add_assoc_long(&fpm_proc_stat, "request-length", proc_p->content_length);
		add_assoc_string(&fpm_proc_stat, "user", proc_p->auth_user[0] != '\0' ? proc_p->auth_user : "-");
		add_assoc_string(&fpm_proc_stat, "script", proc_p->script_filename[0] != '\0' ? proc_p->script_filename : "-");
		add_assoc_double(&fpm_proc_stat, "last-request-cpu", proc_p->request_stage == FPM_REQUEST_ACCEPTING ? cpu : 0.);
		add_assoc_long(&fpm_proc_stat, "last-request-memory", proc_p->request_stage == FPM_REQUEST_ACCEPTING ? proc_p->memory : 0);
		add_next_index_zval(&fpm_proc_stats, &fpm_proc_stat);
	}
	add_assoc_zval(status, "procs", &fpm_proc_stats);

	fpm_scoreboard_free_copy(scoreboard_p);

	return 0;
}
/* }}} */

int fpm_status_handle_request(void) /* {{{ */
{
	struct fpm_scoreboard_s *scoreboard_p;
	struct fpm_scoreboard_proc_s *proc;
	char *buffer, *time_format, time_buffer[64];
	time_t now_epoch;
	int full, has_start_time;
	bool encode_html, encode_json, request_details;
	char *short_syntax, *short_post;
	char *full_pre, *full_syntax, *full_post, *full_separator;

	if (!SG(request_info).request_uri) {
		return 0;
	}

	/* PING */
	if (fpm_status_ping_uri && fpm_status_ping_response && !strcmp(fpm_status_ping_uri, SG(request_info).request_uri)) {
		fpm_request_executing_for((fcgi_request *) SG(server_context));
		sapi_add_header_ex(ZEND_STRL("Content-Type: text/plain"), 1, 1);
		sapi_add_header_ex(ZEND_STRL("Expires: Thu, 01 Jan 1970 00:00:00 GMT"), 1, 1);
		sapi_add_header_ex(ZEND_STRL("Cache-Control: no-cache, no-store, must-revalidate, max-age=0"), 1, 1);
		SG(sapi_headers).http_response_code = 200;

		/* handle HEAD */
		if (SG(request_info).headers_only) {
			return 1;
		}

		PUTS(fpm_status_ping_response);
		return 1;
	}

	/* STATUS */
	if (fpm_status_uri && !strcmp(fpm_status_uri, SG(request_info).request_uri)) {
		zend_string *_GET_str;

		fpm_request_executing_for((fcgi_request *) SG(server_context));

		/* full status ? */
		_GET_str = ZSTR_INIT_LITERAL("_GET", 0);
		full = fpm_php_is_key_in_table(_GET_str, ZEND_STRL("full"));
		short_syntax = short_post = NULL;
		full_separator = full_pre = full_syntax = full_post = NULL;
		encode_html = false;
		encode_json = false;
		request_details = false;
		has_start_time = 1;

		scoreboard_p = fpm_scoreboard_get();
		if (scoreboard_p) {
			scoreboard_p = fpm_scoreboard_copy(scoreboard_p->shared ? scoreboard_p->shared : scoreboard_p, full);
		}
		if (!scoreboard_p) {
			zlog(ZLOG_ERROR, "status: unable to find or access status shared memory");
			SG(sapi_headers).http_response_code = 500;
			sapi_add_header_ex(ZEND_STRL("Content-Type: text/plain"), 1, 1);
			sapi_add_header_ex(ZEND_STRL("Expires: Thu, 01 Jan 1970 00:00:00 GMT"), 1, 1);
			sapi_add_header_ex(ZEND_STRL("Cache-Control: no-cache, no-store, must-revalidate, max-age=0"), 1, 1);
			PUTS("Internal error. Please review log file for errors.");
			zend_string_release_ex(_GET_str, 0);
			return 1;
		}

		if (scoreboard_p->idle < 0 || scoreboard_p->active < 0) {
			zlog(ZLOG_ERROR, "[pool %s] invalid status values", scoreboard_p->pool);
			SG(sapi_headers).http_response_code = 500;
			sapi_add_header_ex(ZEND_STRL("Content-Type: text/plain"), 1, 1);
			sapi_add_header_ex(ZEND_STRL("Expires: Thu, 01 Jan 1970 00:00:00 GMT"), 1, 1);
			sapi_add_header_ex(ZEND_STRL("Cache-Control: no-cache, no-store, must-revalidate, max-age=0"), 1, 1);
			PUTS("Internal error. Please review log file for errors.");
			zend_string_release_ex(_GET_str, 0);
			fpm_scoreboard_free_copy(scoreboard_p);
			return 1;
		}

		/* send common headers */
		sapi_add_header_ex(ZEND_STRL("Expires: Thu, 01 Jan 1970 00:00:00 GMT"), 1, 1);
		sapi_add_header_ex(ZEND_STRL("Cache-Control: no-cache, no-store, must-revalidate, max-age=0"), 1, 1);
		SG(sapi_headers).http_response_code = 200;

		/* handle HEAD */
		if (SG(request_info).headers_only) {
			zend_string_release_ex(_GET_str, 0);
			fpm_scoreboard_free_copy(scoreboard_p);
			return 1;
		}

		/* HTML */
		if (fpm_php_is_key_in_table(_GET_str, ZEND_STRL("html"))) {
			sapi_add_header_ex(ZEND_STRL("Content-Type: text/html"), 1, 1);
			time_format = "%d/%b/%Y:%H:%M:%S %z";
			encode_html = true;

			short_syntax =
				"<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\">\n"
				"<html xmlns=\"http://www.w3.org/1999/xhtml\" xml:lang=\"en\" lang=\"en\">\n"
				"<head><title>PHP-FPM Status Page</title></head>\n"
				"<body>\n"
				"<table>\n"
					"<tr><th>pool</th><td>%s</td></tr>\n"
					"<tr><th>process manager</th><td>%s</td></tr>\n"
					"<tr><th>start time</th><td>%s</td></tr>\n"
					"<tr><th>start since</th><td>%lu</td></tr>\n"
					"<tr><th>accepted conn</th><td>%lu</td></tr>\n"
					"<tr><th>listen queue</th><td>%d</td></tr>\n"
					"<tr><th>max listen queue</th><td>%d</td></tr>\n"
					"<tr><th>listen queue len</th><td>%u</td></tr>\n"
					"<tr><th>idle processes</th><td>%d</td></tr>\n"
					"<tr><th>active processes</th><td>%d</td></tr>\n"
					"<tr><th>total processes</th><td>%d</td></tr>\n"
					"<tr><th>max active processes</th><td>%d</td></tr>\n"
					"<tr><th>max children reached</th><td>%u</td></tr>\n"
					"<tr><th>slow requests</th><td>%lu</td></tr>\n"
					"<tr><th>memory peak</th><td>%zu</td></tr>\n"
				"</table>\n";

			if (!full) {
				short_post = "</body></html>";
			} else {
				full_pre =
					"<table border=\"1\">\n"
					"<tr>"
						"<th>pid</th>"
						"<th>state</th>"
						"<th>start time</th>"
						"<th>start since</th>"
						"<th>requests</th>"
						"<th>request duration</th>"
						"<th>request method</th>"
						"<th>request uri</th>"
						"<th>content length</th>"
						"<th>user</th>"
						"<th>script</th>"
						"<th>last request cpu</th>"
						"<th>last request memory</th>"
					"</tr>\n";

				full_syntax =
					"<tr>"
						"<td>%d</td>"
						"<td>%s</td>"
						"<td>%s</td>"
						"<td>%lu</td>"
						"<td>%lu</td>"
						"<td>%lu</td>"
						"<td>%s</td>"
						"<td>%s%s%s</td>"
						"<td>%zu</td>"
						"<td>%s</td>"
						"<td>%s</td>"
						"<td>%.2f</td>"
						"<td>%zu</td>"
					"</tr>\n";

				full_post = "</table></body></html>";
			}

		/* XML */
		} else if (fpm_php_is_key_in_table(_GET_str, ZEND_STRL("xml"))) {
			sapi_add_header_ex(ZEND_STRL("Content-Type: text/xml"), 1, 1);
			time_format = "%s";
			encode_html = true;

			short_syntax =
				"<?xml version=\"1.0\" ?>\n"
				"<status>\n"
				"<pool>%s</pool>\n"
				"<process-manager>%s</process-manager>\n"
				"<start-time>%s</start-time>\n"
				"<start-since>%lu</start-since>\n"
				"<accepted-conn>%lu</accepted-conn>\n"
				"<listen-queue>%d</listen-queue>\n"
				"<max-listen-queue>%d</max-listen-queue>\n"
				"<listen-queue-len>%u</listen-queue-len>\n"
				"<idle-processes>%d</idle-processes>\n"
				"<active-processes>%d</active-processes>\n"
				"<total-processes>%d</total-processes>\n"
				"<max-active-processes>%d</max-active-processes>\n"
				"<max-children-reached>%u</max-children-reached>\n"
				"<slow-requests>%lu</slow-requests>\n"
				"<memory-peak>%zu</memory-peak>\n";

				if (!full) {
					short_post = "</status>";
				} else {
					full_pre = "<processes>\n";
					full_syntax =
						"<process>"
							"<pid>%d</pid>"
							"<state>%s</state>"
							"<start-time>%s</start-time>"
							"<start-since>%lu</start-since>"
							"<requests>%lu</requests>"
							"<request-duration>%lu</request-duration>"
							"<request-method>%s</request-method>"
							"<request-uri>%s%s%s</request-uri>"
							"<content-length>%zu</content-length>"
							"<user>%s</user>"
							"<script>%s</script>"
							"<last-request-cpu>%.2f</last-request-cpu>"
							"<last-request-memory>%zu</last-request-memory>"
						"</process>\n"
					;
					full_post = "</processes>\n</status>";
				}

			/* JSON */
		} else if (fpm_php_is_key_in_table(_GET_str, ZEND_STRL("json"))) {
			sapi_add_header_ex(ZEND_STRL("Content-Type: application/json"), 1, 1);
			time_format = "%s";

			encode_json = true;
			request_details = full && fpm_php_is_key_in_table(_GET_str, ZEND_STRL("requests"));

			short_syntax =
				"{"
				"\"pool\":\"%s\","
				"\"process manager\":\"%s\","
				"\"start time\":%s,"
				"\"start since\":%lu,"
				"\"accepted conn\":%lu,"
				"\"listen queue\":%d,"
				"\"max listen queue\":%d,"
				"\"listen queue len\":%u,"
				"\"idle processes\":%d,"
				"\"active processes\":%d,"
				"\"total processes\":%d,"
				"\"max active processes\":%d,"
				"\"max children reached\":%u,"
				"\"slow requests\":%lu,"
				"\"memory peak\":%zu";

			if (!full) {
				short_post = "}";
			} else {
				full_separator = ",";
				full_pre = ", \"processes\":[";

				full_syntax = "{"
					"\"pid\":%d,"
					"\"state\":\"%s\","
					"\"start time\":%s,"
					"\"start since\":%lu,"
					"\"requests\":%lu,"
					"\"request duration\":%lu,"
					"\"request method\":\"%s\","
					"\"request uri\":\"%s%s%s\","
					"\"content length\":%zu,"
					"\"user\":\"%s\","
					"\"script\":\"%s\","
					"\"last request cpu\":%.2f,"
					"\"last request memory\":%zu"
					"}";

				full_post = "]}";
			}

			/* OpenMetrics */
		} else if (fpm_php_is_key_in_table(_GET_str, ZEND_STRL("openmetrics"))) {
			sapi_add_header_ex(ZEND_STRL("Content-Type: application/openmetrics-text; version=1.0.0; charset=utf-8"), 1, 1);
			time_format = "%s";

			short_syntax =
				"# HELP phpfpm_up Could pool %s using a %s PM on PHP-FPM be reached?\n"
				"# TYPE phpfpm_up gauge\n"
				"phpfpm_up 1\n"
				"# HELP phpfpm_start_since The number of seconds since FPM has started.\n"
				"# TYPE phpfpm_start_since counter\n"
				"phpfpm_start_since %lu\n"
				"# HELP phpfpm_accepted_connections The number of requests accepted by the pool.\n"
				"# TYPE phpfpm_accepted_connections counter\n"
				"phpfpm_accepted_connections %lu\n"
				"# HELP phpfpm_listen_queue The number of requests in the queue of pending connections.\n"
				"# TYPE phpfpm_listen_queue gauge\n"
				"phpfpm_listen_queue %d\n"
				"# HELP phpfpm_max_listen_queue The maximum number of requests in the queue of pending connections since FPM has started.\n"
				"# TYPE phpfpm_max_listen_queue counter\n"
				"phpfpm_max_listen_queue %d\n"
				"# TYPE phpfpm_listen_queue_length gauge\n"
				"# HELP phpfpm_listen_queue_length The size of the socket queue of pending connections.\n"
				"phpfpm_listen_queue_length %u\n"
				"# HELP phpfpm_idle_processes The number of idle processes.\n"
				"# TYPE phpfpm_idle_processes gauge\n"
				"phpfpm_idle_processes %d\n"
				"# HELP phpfpm_active_processes The number of active processes.\n"
				"# TYPE phpfpm_active_processes gauge\n"
				"phpfpm_active_processes %d\n"
				"# HELP phpfpm_total_processes The number of idle + active processes.\n"
				"# TYPE phpfpm_total_processes gauge\n"
				"phpfpm_total_processes %d\n"
				"# HELP phpfpm_max_active_processes The maximum number of active processes since FPM has started.\n"
				"# TYPE phpfpm_max_active_processes counter\n"
				"phpfpm_max_active_processes %d\n"
				"# HELP phpfpm_max_children_reached The number of times, the process limit has been reached, when pm tries to start more children (works only for pm 'dynamic' and 'ondemand').\n"
				"# TYPE phpfpm_max_children_reached counter\n"
				"phpfpm_max_children_reached %u\n"
				"# HELP phpfpm_slow_requests The number of requests that exceeded your 'request_slowlog_timeout' value.\n"
				"# TYPE phpfpm_slow_requests counter\n"
				"phpfpm_slow_requests %lu\n"
				"# HELP phpfpm_memory_peak The memory usage peak since FPM has started.\n"
				"# TYPE phpfpm_memory_peak gauge\n"
				"phpfpm_memory_peak %zu\n"
				"# EOF\n";

			has_start_time = 0;
			if (!full) {
				short_post = "";
			} else {
				full_separator = "";
				full_pre = "";
				full_syntax = "";
				full_post = "";
			}

		/* TEXT */
		} else {
			sapi_add_header_ex(ZEND_STRL("Content-Type: text/plain"), 1, 1);
			time_format = "%d/%b/%Y:%H:%M:%S %z";

			short_syntax =
				"pool:                 %s\n"
				"process manager:      %s\n"
				"start time:           %s\n"
				"start since:          %lu\n"
				"accepted conn:        %lu\n"
				"listen queue:         %d\n"
				"max listen queue:     %d\n"
				"listen queue len:     %u\n"
				"idle processes:       %d\n"
				"active processes:     %d\n"
				"total processes:      %d\n"
				"max active processes: %d\n"
				"max children reached: %u\n"
				"slow requests:        %lu\n"
				"memory peak:          %zu\n";

				if (full) {
					full_syntax =
						"\n"
						"************************\n"
						"pid:                  %d\n"
						"state:                %s\n"
						"start time:           %s\n"
						"start since:          %lu\n"
						"requests:             %lu\n"
						"request duration:     %lu\n"
						"request method:       %s\n"
						"request URI:          %s%s%s\n"
						"content length:       %zu\n"
						"user:                 %s\n"
						"script:               %s\n"
						"last request cpu:     %.2f\n"
						"last request memory:  %zu\n";
				}
		}

		now_epoch = time(NULL);
		if (has_start_time) {
			strftime(time_buffer, sizeof(time_buffer) - 1, time_format, localtime(&scoreboard_p->start_epoch));
			spprintf(&buffer, 0, short_syntax,
					scoreboard_p->pool,
					PM2STR(scoreboard_p->pm),
					time_buffer,
					(unsigned long) (now_epoch - scoreboard_p->start_epoch),
					scoreboard_p->requests,
					scoreboard_p->lq,
					scoreboard_p->lq_max,
					scoreboard_p->lq_len,
					scoreboard_p->idle,
					scoreboard_p->active,
					scoreboard_p->idle + scoreboard_p->active,
					scoreboard_p->active_max,
					scoreboard_p->max_children_reached,
					scoreboard_p->slow_rq,
					scoreboard_p->memory_peak);
		} else {
			spprintf(&buffer, 0, short_syntax,
					scoreboard_p->pool,
					PM2STR(scoreboard_p->pm),
					(unsigned long) (now_epoch - scoreboard_p->start_epoch),
					scoreboard_p->requests,
					scoreboard_p->lq,
					scoreboard_p->lq_max,
					scoreboard_p->lq_len,
					scoreboard_p->idle,
					scoreboard_p->active,
					scoreboard_p->idle + scoreboard_p->active,
					scoreboard_p->active_max,
					scoreboard_p->max_children_reached,
					scoreboard_p->slow_rq,
					scoreboard_p->memory_peak);
		}

		PUTS(buffer);
		efree(buffer);
		zend_string_release_ex(_GET_str, 0);

		if (short_post) {
			PUTS(short_post);
		}

		/* no need to test the var 'full' */
		if (full_syntax) {
			unsigned int i;
			int first;
			zend_string *tmp_request_method_string, *tmp_request_uri_string, *tmp_query_string;
			zend_string *tmp_auth_user_string, *tmp_script_filename_string;
			char *request_method_string, *request_uri_string, *query_string;
			char *auth_user_string, *script_filename_string;
			struct timeval duration, now;
			float cpu;

			fpm_clock_get(&now);

			if (full_pre) {
				PUTS(full_pre);
			}

			first = 1;
			for (i=0; i<scoreboard_p->nprocs; i++) {
				if (!scoreboard_p->procs[i].used) {
					continue;
				}
				proc = &scoreboard_p->procs[i];

				if (first) {
					first = 0;
				} else {
					if (full_separator) {
						PUTS(full_separator);
					}
				}

				request_method_string = fpm_status_escape(proc->request_method, encode_html, encode_json, &tmp_request_method_string);
				request_uri_string = fpm_status_escape(proc->request_uri, encode_html, encode_json, &tmp_request_uri_string);
				query_string = fpm_status_escape(proc->query_string, encode_html, encode_json, &tmp_query_string);
				auth_user_string = fpm_status_escape(proc->auth_user, encode_html, encode_json, &tmp_auth_user_string);
				script_filename_string = fpm_status_escape(proc->script_filename, encode_html, encode_json, &tmp_script_filename_string);

				/* prevent NaN */
				if (proc->cpu_duration.tv_sec == 0 && proc->cpu_duration.tv_usec == 0) {
					cpu = 0.;
				} else {
					cpu = (proc->last_request_cpu.tms_utime + proc->last_request_cpu.tms_stime + proc->last_request_cpu.tms_cutime + proc->last_request_cpu.tms_cstime) / fpm_scoreboard_get_tick() / (proc->cpu_duration.tv_sec + proc->cpu_duration.tv_usec / 1000000.) * 100.;
				}

				if (proc->request_stage == FPM_REQUEST_ACCEPTING) {
					duration = proc->duration;
				} else {
					timersub(&now, &proc->accepted, &duration);
				}
				strftime(time_buffer, sizeof(time_buffer) - 1, time_format, localtime(&proc->start_epoch));
				spprintf(&buffer, 0, full_syntax,
					(int) proc->pid,
					fpm_request_get_stage_name(proc->request_stage),
					time_buffer,
					(unsigned long) (now_epoch - proc->start_epoch),
					proc->requests,
					(unsigned long) (duration.tv_sec * 1000000UL + duration.tv_usec),
					request_method_string ? request_method_string : "-",
					request_uri_string ? request_uri_string : "-",
					query_string ? "?" : "",
					query_string ? query_string : "",
					proc->content_length,
					auth_user_string ? auth_user_string : "-",
					script_filename_string ? script_filename_string : "-",
					proc->request_stage == FPM_REQUEST_ACCEPTING ? cpu : 0.,
					proc->request_stage == FPM_REQUEST_ACCEPTING ? proc->memory : 0);
				if (request_details) {
					buffer = fpm_status_annotate_ambiguous_request_details(buffer, proc);
				}
				PUTS(buffer);
				efree(buffer);

				if (tmp_request_method_string) {
					zend_string_free(tmp_request_method_string);
				}
				if (tmp_request_uri_string) {
					zend_string_free(tmp_request_uri_string);
				}
				if (tmp_query_string) {
					zend_string_free(tmp_query_string);
				}
				if (tmp_auth_user_string) {
					zend_string_free(tmp_auth_user_string);
				}
				if (tmp_script_filename_string) {
					zend_string_free(tmp_script_filename_string);
				}
			}

			if (request_details) {
				int first_request = 1;
				int first_summary = 1;
				PUTS("],\"request slot summary\":{");
				for (i = 0; i < scoreboard_p->nprocs; i++) {
					unsigned int stage_counts[FPM_STATUS_STAGE_COUNT];
					unsigned int occupied_slots, in_flight_slots, stage_index;
					int first_stage = 1;
					struct timeval oldest_age, longest_duration;
					struct fpm_scoreboard_proc_s *summary_proc = &scoreboard_p->procs[i];

					if (!summary_proc->used
						|| !fpm_status_reduce_request_slots(summary_proc, &now, stage_counts,
							&occupied_slots, &in_flight_slots, &oldest_age, &longest_duration)
						|| occupied_slots == 0) {
						continue;
					}
					if (!first_summary) {
						PUTS(",");
					}
					first_summary = 0;
					spprintf(&buffer, 0,
						"\"%d\":{\"occupied slots\":%u,\"in-flight slots\":%u,\"oldest accepted age\":%lu,\"longest duration\":%lu,\"stage counts\":{",
						(int) summary_proc->pid, occupied_slots, in_flight_slots,
						(unsigned long) (oldest_age.tv_sec * 1000000UL + oldest_age.tv_usec),
						(unsigned long) (longest_duration.tv_sec * 1000000UL + longest_duration.tv_usec));
					PUTS(buffer);
					efree(buffer);
					buffer = NULL;
					for (stage_index = 0; stage_index < FPM_STATUS_STAGE_COUNT; stage_index++) {
						const char *stage_name;
						if (!stage_counts[stage_index]) {
							continue;
						}
						if (!first_stage) {
							PUTS(",");
						}
						first_stage = 0;
						stage_name = stage_index == FPM_STATUS_UNKNOWN_STAGE_INDEX
							? "Unknown" : fpm_request_get_stage_name(stage_index);
						spprintf(&buffer, 0, "\"%s\":%u", stage_name, stage_counts[stage_index]);
						PUTS(buffer);
						efree(buffer);
						buffer = NULL;
					}
					PUTS("}}");
				}
				PUTS("},\"request slots\":[");
				for (i = 0; i < scoreboard_p->nprocs; i++) {
					struct fpm_scoreboard_proc_s *request_proc = &scoreboard_p->procs[i];
					unsigned int slot_index;
					if (!request_proc->used) {
						continue;
					}
					for (slot_index = 0; request_proc->request_slots && slot_index < request_proc->request_slot_count; slot_index++) {
						struct fpm_scoreboard_request_s *request_slot = &request_proc->request_slots[slot_index];
						struct timeval request_duration;
						zend_string *tmp_uri = NULL, *tmp_query = NULL, *tmp_method = NULL, *tmp_script = NULL, *tmp_user = NULL;
						char *uri, *query, *method, *script, *user;
						char memory_peak_buffer[3 * sizeof(size_t) + 1];
						char request_cpu_buffer[48];
						char shutdown_duration_buffer[32];
						const char *memory_peak_value, *request_cpu_value;
						const char *shutdown_started_value, *shutdown_duration_value;
						unsigned long shutdown_duration_microseconds;
						if (!request_slot->used) {
						continue;
					}
					if (!first_request) {
						PUTS(",");
					}
					first_request = 0;
					fpm_status_request_slot_times(request_slot, &now, NULL, &request_duration);
					uri = fpm_status_escape(request_slot->request_uri, false, true, &tmp_uri);
					query = fpm_status_escape(request_slot->query_string, false, true, &tmp_query);
					method = fpm_status_escape(request_slot->request_method, false, true, &tmp_method);
					script = fpm_status_escape(request_slot->script_filename, false, true, &tmp_script);
					user = fpm_status_escape(request_slot->auth_user, false, true, &tmp_user);
					memory_peak_value = fpm_status_memory_peak_value(request_slot,
						memory_peak_buffer, sizeof(memory_peak_buffer));
					request_cpu_value = fpm_status_request_cpu_value(request_slot, &request_duration,
						fpm_status_request_cpu_tick_rate(), request_cpu_buffer, sizeof(request_cpu_buffer));
					if (fpm_status_request_shutdown_details(request_slot, &now, &shutdown_duration_microseconds)) {
						shutdown_started_value = "true";
						snprintf(shutdown_duration_buffer, sizeof(shutdown_duration_buffer), "%lu",
							shutdown_duration_microseconds);
						shutdown_duration_value = shutdown_duration_buffer;
					} else {
						shutdown_started_value = "false";
						shutdown_duration_value = "null";
					}
					spprintf(&buffer, 0,
						"{\"pid\":%d,\"key\":%llu,\"state\":\"%s\",\"request duration\":%lu,\"php shutdown started\":%s,\"php shutdown duration\":%s,\"request uri\":\"%s\",\"query string\":\"%s\",\"request method\":\"%s\",\"script\":\"%s\",\"user\":\"%s\",\"content length\":%zu,\"memory peak\":%s,\"request cpu\":%s,\"safe-point snapshot captured\":%s}",
						(int) request_proc->pid,
						request_slot->key,
						fpm_request_get_stage_name(request_slot->request_stage),
						(unsigned long) (request_duration.tv_sec * 1000000UL + request_duration.tv_usec),
						shutdown_started_value,
						shutdown_duration_value,
						uri ? uri : "",
						query ? query : "",
						method ? method : "",
						script ? script : "",
						user && *user ? user : "-",
						request_slot->content_length,
						memory_peak_value,
						request_cpu_value,
						request_slot->trace_snapshot_valid && request_slot->trace_snapshot_key == request_slot->key ? "true" : "false");
					PUTS(buffer);
					efree(buffer);
					if (tmp_uri) {
						zend_string_free(tmp_uri);
					}
					if (tmp_query) {
						zend_string_free(tmp_query);
					}
					if (tmp_method) {
						zend_string_free(tmp_method);
					}
					if (tmp_script) {
						zend_string_free(tmp_script);
					}
					if (tmp_user) {
						zend_string_free(tmp_user);
					}
				}
			}
			PUTS("]}");
			} else if (full_post) {
				PUTS(full_post);
			}
		}

		fpm_scoreboard_free_copy(scoreboard_p);
		return 1;
	}

	return 0;
}
/* }}} */
