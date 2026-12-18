	/* (c) 2009 Jerome Loyet */

#ifndef FPM_SCOREBOARD_H
#define FPM_SCOREBOARD_H 1

#include <sys/time.h>
#include <stdint.h>
#ifdef HAVE_TIMES
#include <sys/times.h>
#endif

#include "fpm_request.h"
#include "fpm_worker_pool.h"
#include "fpm_atomic.h"

#define FPM_SCOREBOARD_ACTION_SET 0
#define FPM_SCOREBOARD_ACTION_INC 1

#define FPM_SCOREBOARD_LOCK_HANG 0
#define FPM_SCOREBOARD_LOCK_NOHANG 1

#define FPM_SCOREBOARD_SPINLOCK_MAX_RETRIES 50000

/* Lower bound for the keyed request slots a worker gets. A pool's real slot count comes from
 * fpm_scoreboard_request_slot_count(): at least this many, and in coroutine builds at least
 * pm.max_coroutines. Selftests that build a proc on the stack use this many local slots. */
#define FPM_SCOREBOARD_REQUEST_SLOTS_MIN 2

struct fpm_scoreboard_request_s {
	int used;
	unsigned long long key;
	enum fpm_request_stage_e request_stage;
	struct timeval accepted;
	struct timeval tv;
	struct timeval duration;
	int shutdown_started;
	struct timeval shutdown_started_at;
	char request_uri[512];
	char request_method[16];
	char script_filename[512];
	char query_string[2048];
	char auth_user[32];
	size_t content_length;
	size_t memory_peak;
	int memory_peak_valid;
#ifdef HAVE_TIMES
	struct tms cpu_accepted;
	struct tms request_cpu;
	int request_cpu_eligible;
	int request_cpu_valid;
#endif
	int trace_pending;
	unsigned long long trace_pending_key;
	int trace_snapshot_valid;
	unsigned long long trace_snapshot_key;
	unsigned long long trace_remote_context_key;
	uintptr_t trace_remote_current_execute_data;
	uintptr_t trace_remote_path_translated;
	int terminate_pending;
	unsigned long long terminate_pending_key;
};

struct fpm_scoreboard_proc_s {
	union {
		atomic_t lock;
		char dummy[16];
	};
	int used;
	time_t start_epoch;
	pid_t pid;
	unsigned long requests;
	enum fpm_request_stage_e request_stage;
	struct timeval accepted;
	struct timeval duration;
	time_t accepted_epoch;
	struct timeval tv;
	char request_uri[512];
	char query_string[2048];
	char request_method[16];
	size_t content_length; /* used with POST only */
	char script_filename[512];
	char auth_user[32];
#ifdef HAVE_TIMES
	struct tms cpu_accepted;
	struct timeval cpu_duration;
	struct tms last_request_cpu;
	struct timeval last_request_cpu_duration;
#endif
	size_t memory;
	fpm_request_trace_snapshot *trace_snapshot;
	size_t trace_snapshot_stride;
	/* Keyed request slots of this worker, request_slot_count of them. They live in the pool's shared
	 * memory right after procs[] (see fpm_scoreboard_init_main()), or in a caller-owned buffer for a
	 * proc that is copied out (fpm_scoreboard_copy(), snapshots in fpm_request.c, selftests). */
	struct fpm_scoreboard_request_s *request_slots;
	unsigned int request_slot_count;
};

struct fpm_scoreboard_s {
	union {
		atomic_t lock;
		char dummy[16];
	};
	atomic_t writer_active;
	unsigned int reader_count;
	char pool[32];
	int pm;
	time_t start_epoch;
	int idle;
	int active;
	int active_max;
	unsigned long int requests;
	unsigned int max_children_reached;
	int lq;
	int lq_max;
	unsigned int lq_len;
	unsigned int nprocs;
	int free_proc;
	unsigned long int slow_rq;
	size_t memory_peak;
	struct fpm_scoreboard_s *shared;
	fpm_request_trace_snapshot *trace_snapshots;
	size_t trace_snapshot_stride;
	unsigned int request_slot_count;
	struct fpm_scoreboard_proc_s procs[] ZEND_ELEMENT_COUNT(nprocs);
};

unsigned int fpm_scoreboard_request_slot_count(struct fpm_worker_pool_s *wp);

int fpm_scoreboard_init_main(void);
int fpm_scoreboard_init_child(struct fpm_worker_pool_s *wp);

void fpm_scoreboard_update_begin(struct fpm_scoreboard_s *scoreboard);
void fpm_scoreboard_update_commit(int idle, int active, int lq, int lq_len, int requests, int max_children_reached, int slow_rq, size_t memory_max, int action, struct fpm_scoreboard_s *scoreboard);
void fpm_scoreboard_update(int idle, int active, int lq, int lq_len, int requests, int max_children_reached, int slow_rq, size_t memory_max, int action, struct fpm_scoreboard_s *scoreboard);

struct fpm_scoreboard_s *fpm_scoreboard_get(void);
struct fpm_scoreboard_proc_s *fpm_scoreboard_proc_get(struct fpm_scoreboard_s *scoreboard, int child_index);
struct fpm_scoreboard_proc_s *fpm_scoreboard_proc_get_from_child(struct fpm_child_s *child);

struct fpm_scoreboard_s *fpm_scoreboard_acquire(struct fpm_scoreboard_s *scoreboard, int nohang);
void fpm_scoreboard_release(struct fpm_scoreboard_s *scoreboard);
struct fpm_scoreboard_proc_s *fpm_scoreboard_proc_acquire(struct fpm_scoreboard_s *scoreboard, int child_index, int nohang);
void fpm_scoreboard_proc_release(struct fpm_scoreboard_proc_s *proc);

void fpm_scoreboard_free(struct fpm_worker_pool_s *wp);

void fpm_scoreboard_child_use(struct fpm_child_s *child, pid_t pid);

void fpm_scoreboard_proc_free(struct fpm_child_s *child);
int fpm_scoreboard_proc_alloc(struct fpm_child_s *child);
void fpm_scoreboard_trace_snapshot_clear(struct fpm_scoreboard_proc_s *proc);
void fpm_scoreboard_trace_snapshot_clear_for_key(struct fpm_scoreboard_proc_s *proc, unsigned long long key);
void fpm_scoreboard_trace_snapshot_child_trim(struct fpm_worker_pool_s *wp, int child_index);
void fpm_scoreboard_trace_snapshot_child_unmap(struct fpm_worker_pool_s *wp);
#ifdef ZEND_DEBUG
unsigned int fpm_scoreboard_trace_snapshot_clear_fallback_selftest(void);
#endif

struct fpm_scoreboard_s *fpm_scoreboard_copy(struct fpm_scoreboard_s *scoreboard, int copy_procs);
void fpm_scoreboard_free_copy(struct fpm_scoreboard_s *scoreboard);

#ifdef HAVE_TIMES
float fpm_scoreboard_get_tick(void);
#endif

#endif
