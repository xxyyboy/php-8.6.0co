	/* (c) 2007,2008 Andrei Nigmatulin */

#ifndef FPM_CHILDREN_H
#define FPM_CHILDREN_H 1

#include <sys/time.h>
#include <sys/types.h>

#include "fpm_worker_pool.h"
#include "fpm_events.h"
#include "fpm_scoreboard.h"
#include "zlog.h"

struct fpm_child_s;

#ifdef PHP_COROUTINE
struct fpm_child_terminate_state_s {
	unsigned long long key;
	struct timeval pending_since;
};

struct fpm_child_slowlog_state_s {
	unsigned long long key;
	bool logged;
	bool trace_pending;
	bool safe_point_logged;
	struct timeval trace_pending_since;
};
#endif

int fpm_children_create_initial(struct fpm_worker_pool_s *wp);
int fpm_children_free(struct fpm_child_s *child);
void fpm_children_bury(void);
int fpm_children_init_main(void);
int fpm_children_make(struct fpm_worker_pool_s *wp, int in_event_loop, int nb_to_spawn, int is_debug);
struct fpm_child_s *fpm_child_find(pid_t pid);

struct fpm_child_s {
	struct fpm_child_s *prev, *next;
	struct timeval started;
	struct fpm_worker_pool_s *wp;
	struct fpm_event_s ev_stdout, ev_stderr, ev_free;
	int shm_slot_i;
	int fd_stdout, fd_stderr;
	void (*tracer)(struct fpm_child_s *);
	struct timeval slow_logged;
	unsigned long long slow_logged_key;
	unsigned long long trace_request_key;
	bool ambiguous_timeout_plan_logged;
#ifndef PHP_COROUTINE
	struct timeval trace_pending_since;
	unsigned long long trace_logged_key;
#endif
#ifdef PHP_COROUTINE
	/* Per-request terminate and slowlog bookkeeping of this child, one entry per request slot of its pool
	 * (request_slot_count, see fpm_scoreboard_request_slot_count()). Allocated with the child; selftests that
	 * build a child on the stack point them at their own arrays. */
	struct fpm_child_terminate_state_s *terminate_states;
	struct fpm_child_slowlog_state_s *slowlog_states;
	unsigned int request_slot_count;
#endif
	bool idle_kill;
	bool postponed_free;
	pid_t pid;
	int scoreboard_i;
	struct zlog_stream *log_stream;
};

#endif
