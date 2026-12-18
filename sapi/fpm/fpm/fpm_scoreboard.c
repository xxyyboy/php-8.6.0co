	/* (c) 2009 Jerome Loyet */

#include "php.h"
#include "SAPI.h"
#include <stdio.h>
#include <time.h>
#include <sys/mman.h>
#include <unistd.h>

#include "fpm_config.h"
#include "fpm_children.h"
#include "fpm_scoreboard.h"
#include "fpm_shm.h"
#include "fpm_sockets.h"
#include "fpm_worker_pool.h"
#include "fpm_clock.h"
#include "zlog.h"

static struct fpm_scoreboard_s *fpm_scoreboard = NULL;
static int fpm_scoreboard_i = -1;
#ifdef HAVE_TIMES
static float fpm_scoreboard_tick;
#endif


/* Keyed request slots each worker of this pool gets. Every concurrent request occupies one, so a coroutine
 * build needs pm.max_coroutines of them; the lower bound keeps small pools (and non-coroutine builds, where
 * pm.max_coroutines has no effect) at the capacity they always had. */
unsigned int fpm_scoreboard_request_slot_count(struct fpm_worker_pool_s *wp)
{
	unsigned int count = FPM_SCOREBOARD_REQUEST_SLOTS_MIN;

#ifdef PHP_COROUTINE
	if (wp && wp->config && (unsigned int) wp->config->pm_max_coroutines > count) {
		count = (unsigned int) wp->config->pm_max_coroutines > FPM_MAX_COROUTINES
			? FPM_MAX_COROUTINES : (unsigned int) wp->config->pm_max_coroutines;
	}
#else
	(void) wp;
#endif
	return count;
}

int fpm_scoreboard_init_main(void)
{
	struct fpm_worker_pool_s *wp;

#ifdef HAVE_TIMES
#ifdef _SC_CLK_TCK
	fpm_scoreboard_tick = sysconf(_SC_CLK_TCK);
#else /* _SC_CLK_TCK */
#ifdef HZ
	fpm_scoreboard_tick = HZ;
#else /* HZ */
	fpm_scoreboard_tick = 100;
#endif /* HZ */
#endif /* _SC_CLK_TCK */
	zlog(ZLOG_DEBUG, "got clock tick '%.0f'", fpm_scoreboard_tick);
#endif /* HAVE_TIMES */


	for (wp = fpm_worker_all_pools; wp; wp = wp->next) {
		size_t scoreboard_procs_size, scoreboard_shm_size, request_slots_size;
		size_t snapshot_stride = 0, snapshot_shm_size = 0;
		unsigned int request_slot_count, i;
		struct fpm_scoreboard_request_s *request_slots;
		void *shm_mem;

		if (wp->config->pm_max_children < 1) {
			zlog(ZLOG_ERROR, "[pool %s] Unable to create scoreboard SHM because max_client is not set", wp->config->name);
			return -1;
		}

		if (wp->scoreboard) {
			zlog(ZLOG_ERROR, "[pool %s] Unable to create scoreboard SHM because it already exists", wp->config->name);
			return -1;
		}

		request_slot_count = fpm_scoreboard_request_slot_count(wp);

		if (wp->config->request_slowlog_timeout > 0) {
			long page_size = sysconf(_SC_PAGESIZE);
			size_t page_size_bytes, snapshot_rounded_size;
			if (page_size <= 0) {
				zlog(ZLOG_ERROR, "unable to determine page size for slowlog snapshot sidecar");
				return -1;
			}
			page_size_bytes = (size_t) page_size;
			if (sizeof(fpm_request_trace_snapshot) > SIZE_MAX - (page_size_bytes - 1)) {
				zlog(ZLOG_ERROR, "[pool %s] slowlog snapshot stride overflow", wp->config->name);
				return -1;
			}
			snapshot_rounded_size = sizeof(fpm_request_trace_snapshot) + page_size_bytes - 1;
			snapshot_stride = (snapshot_rounded_size / page_size_bytes) * page_size_bytes;
			if (!snapshot_stride || snapshot_stride > SIZE_MAX / request_slot_count) {
				zlog(ZLOG_ERROR, "[pool %s] slowlog per-request snapshot size overflow", wp->config->name);
				return -1;
			}
			snapshot_rounded_size = snapshot_stride * request_slot_count;
			if ((size_t) wp->config->pm_max_children > SIZE_MAX / snapshot_rounded_size) {
				zlog(ZLOG_ERROR, "[pool %s] slowlog snapshot sidecar size overflow", wp->config->name);
				return -1;
			}
			snapshot_shm_size = snapshot_rounded_size * (size_t) wp->config->pm_max_children;
		}
		if ((size_t) wp->config->pm_max_children > SIZE_MAX / sizeof(struct fpm_scoreboard_proc_s)) {
			zlog(ZLOG_ERROR, "[pool %s] scoreboard proc allocation size overflow", wp->config->name);
			return -1;
		}
		scoreboard_procs_size = sizeof(struct fpm_scoreboard_proc_s) * (size_t) wp->config->pm_max_children;
		if ((size_t) wp->config->pm_max_children > SIZE_MAX / sizeof(struct fpm_scoreboard_request_s) / request_slot_count) {
			zlog(ZLOG_ERROR, "[pool %s] scoreboard request slot allocation size overflow", wp->config->name);
			return -1;
		}
		request_slots_size = sizeof(struct fpm_scoreboard_request_s) * request_slot_count * (size_t) wp->config->pm_max_children;
		if (scoreboard_procs_size > SIZE_MAX - sizeof(struct fpm_scoreboard_s)
			|| request_slots_size > SIZE_MAX - sizeof(struct fpm_scoreboard_s) - scoreboard_procs_size) {
			zlog(ZLOG_ERROR, "[pool %s] scoreboard allocation size overflow", wp->config->name);
			return -1;
		}
		scoreboard_shm_size = sizeof(struct fpm_scoreboard_s) + scoreboard_procs_size + request_slots_size;
		shm_mem = fpm_shm_alloc(scoreboard_shm_size);

		if (!shm_mem) {
			return -1;
		}
		wp->scoreboard = shm_mem;
		wp->scoreboard->pm = wp->config->pm;
		wp->scoreboard->nprocs = wp->config->pm_max_children;
		wp->scoreboard->trace_snapshot_stride = snapshot_stride;
		wp->scoreboard->request_slot_count = request_slot_count;
		/* The request slots follow the fixed-size proc headers so that procs[i] stays plain array indexing. */
		request_slots = (struct fpm_scoreboard_request_s *) ((char *) wp->scoreboard->procs + scoreboard_procs_size);
		for (i = 0; i < wp->scoreboard->nprocs; i++) {
			wp->scoreboard->procs[i].request_slots = request_slots + (size_t) i * request_slot_count;
			wp->scoreboard->procs[i].request_slot_count = request_slot_count;
		}
		if (snapshot_shm_size > 0) {
			wp->scoreboard->trace_snapshots = fpm_shm_alloc(snapshot_shm_size);
			if (!wp->scoreboard->trace_snapshots) {
				fpm_shm_free(wp->scoreboard, scoreboard_shm_size);
				wp->scoreboard = NULL;
				return -1;
			}
		}
		wp->scoreboard->start_epoch = time(NULL);
		strlcpy(wp->scoreboard->pool, wp->config->name, sizeof(wp->scoreboard->pool));

		if (wp->shared) {
			/* shared pool is added after non shared ones so the shared scoreboard is allocated */
			wp->scoreboard->shared = wp->shared->scoreboard;
		}
	}
	return 0;
}

static inline void fpm_scoreboard_readers_decrement(struct fpm_scoreboard_s *scoreboard)
{
	fpm_spinlock(&scoreboard->lock, 1);
	if (scoreboard->reader_count > 0) {
		scoreboard->reader_count -= 1;
	}
#ifdef PHP_FPM_ZLOG_TRACE
	unsigned int current_reader_count = scoreboard->reader_count;
#endif
	fpm_unlock(scoreboard->lock);
#ifdef PHP_FPM_ZLOG_TRACE
	/* this is useful for debugging but currently needs to be hidden as external logger would always log it */
	zlog(ZLOG_DEBUG, "scoreboard: for proc %d reader decremented to value %u", getpid(), current_reader_count);
#endif
}

static struct fpm_scoreboard_s *fpm_scoreboard_get_for_update(struct fpm_scoreboard_s *scoreboard) /* {{{ */
{
	if (!scoreboard) {
		scoreboard = fpm_scoreboard;
	}
	if (!scoreboard) {
		zlog(ZLOG_WARNING, "Unable to update scoreboard: the SHM has not been found");
	}

	return scoreboard;
}
/* }}} */

void fpm_scoreboard_update_begin(struct fpm_scoreboard_s *scoreboard) /* {{{ */
{
	scoreboard = fpm_scoreboard_get_for_update(scoreboard);
	if (!scoreboard) {
		return;
	}

	int retries = 0;
	while (1) {
		fpm_spinlock(&scoreboard->lock, 1);
		if (scoreboard->reader_count == 0) {
			if (!fpm_spinlock_with_max_retries(&scoreboard->writer_active, FPM_SCOREBOARD_SPINLOCK_MAX_RETRIES)) {
				/* in this case the writer might have crashed so just warn and continue as the lock was acquired */
				zlog(ZLOG_WARNING, "scoreboard: writer %d waited too long for another writer to release lock.", getpid());
			}
#ifdef PHP_FPM_ZLOG_TRACE
			else {
				zlog(ZLOG_DEBUG, "scoreboard: writer lock acquired by writer %d", getpid());
			}
#endif
			fpm_unlock(scoreboard->lock);
			break;
		}
		fpm_unlock(scoreboard->lock);

		if (++retries > FPM_SCOREBOARD_SPINLOCK_MAX_RETRIES) {
			/* decrement reader count by 1 (assuming a killed or crashed reader) */
			fpm_scoreboard_readers_decrement(scoreboard);
			zlog(ZLOG_WARNING, "scoreboard: writer detected a potential crashed reader, decrementing reader count.");
			retries = 0;
		}

		sched_yield();
	}
}
/* }}} */

void fpm_scoreboard_update_commit(
		int idle, int active, int lq, int lq_len, int requests, int max_children_reached,
		int slow_rq, size_t memory_peak, int action, struct fpm_scoreboard_s *scoreboard) /* {{{ */
{
	scoreboard = fpm_scoreboard_get_for_update(scoreboard);
	if (!scoreboard) {
		return;
	}

	if (action == FPM_SCOREBOARD_ACTION_SET) {
		if (idle >= 0) {
			scoreboard->idle = idle;
		}
		if (active >= 0) {
			scoreboard->active = active;
		}
		if (lq >= 0) {
			scoreboard->lq = lq;
		}
		if (lq_len >= 0) {
			scoreboard->lq_len = lq_len;
		}
#if HAVE_FPM_LQ /* prevent unnecessary test */
		if (scoreboard->lq > scoreboard->lq_max) {
			scoreboard->lq_max = scoreboard->lq;
		}
#endif
		if (requests >= 0) {
			scoreboard->requests = requests;
		}

		if (max_children_reached >= 0) {
			scoreboard->max_children_reached = max_children_reached;
		}
		if (slow_rq > 0) {
			scoreboard->slow_rq = slow_rq;
		}
	} else {
		if (scoreboard->idle + idle > 0) {
			scoreboard->idle += idle;
		} else {
			scoreboard->idle = 0;
		}

		if (scoreboard->active + active > 0) {
			scoreboard->active += active;
		} else {
			scoreboard->active = 0;
		}

		if (scoreboard->requests + requests > 0) {
			scoreboard->requests += requests;
		} else {
			scoreboard->requests = 0;
		}

		if (scoreboard->max_children_reached + max_children_reached > 0) {
			scoreboard->max_children_reached += max_children_reached;
		} else {
			scoreboard->max_children_reached = 0;
		}

		if (scoreboard->slow_rq + slow_rq > 0) {
			scoreboard->slow_rq += slow_rq;
		} else {
			scoreboard->slow_rq = 0;
		}
	}

	if (scoreboard->active > scoreboard->active_max) {
		scoreboard->active_max = scoreboard->active;
	}
	if (scoreboard->memory_peak < memory_peak) {
		scoreboard->memory_peak = memory_peak;
	}

	fpm_unlock(scoreboard->writer_active);
#ifdef PHP_FPM_ZLOG_TRACE
	zlog(ZLOG_DEBUG, "scoreboard: writer lock released by writer %d", getpid());
#endif
}
/* }}} */


void fpm_scoreboard_update(
		int idle, int active, int lq, int lq_len, int requests, int max_children_reached,
		int slow_rq, size_t memory_peak, int action, struct fpm_scoreboard_s *scoreboard) /* {{{ */
{
	fpm_scoreboard_update_begin(scoreboard);
	fpm_scoreboard_update_commit(
			idle, active, lq, lq_len, requests, max_children_reached, slow_rq, memory_peak, action, scoreboard);
}
/* }}} */

struct fpm_scoreboard_s *fpm_scoreboard_get(void)
{
	return fpm_scoreboard;
}

static inline struct fpm_scoreboard_proc_s *fpm_scoreboard_proc_get_ex(
		struct fpm_scoreboard_s *scoreboard, int child_index, unsigned int nprocs) /* {{{*/
{
	if (!scoreboard) {
		return NULL;
	}

	if (child_index < 0 || (unsigned int)child_index >= nprocs) {
		return NULL;
	}

	return &scoreboard->procs[child_index];
}
/* }}} */

struct fpm_scoreboard_proc_s *fpm_scoreboard_proc_get(
		struct fpm_scoreboard_s *scoreboard, int child_index) /* {{{*/
{
	if (!scoreboard) {
		scoreboard = fpm_scoreboard;
	}

	if (child_index < 0) {
		child_index = fpm_scoreboard_i;
	}

	return fpm_scoreboard_proc_get_ex(scoreboard, child_index, scoreboard->nprocs);
}
/* }}} */

struct fpm_scoreboard_proc_s *fpm_scoreboard_proc_get_from_child(struct fpm_child_s *child) /* {{{*/
{
	struct fpm_worker_pool_s *wp = child->wp;
	unsigned int nprocs = wp->config->pm_max_children;
	struct fpm_scoreboard_s *scoreboard = wp->scoreboard;
	int child_index = child->scoreboard_i;

	return fpm_scoreboard_proc_get_ex(scoreboard, child_index, nprocs);
}
/* }}} */


struct fpm_scoreboard_s *fpm_scoreboard_acquire(struct fpm_scoreboard_s *scoreboard, int nohang) /* {{{ */
{
	struct fpm_scoreboard_s *s = scoreboard ? scoreboard : fpm_scoreboard;
	if (!s) {
		return NULL;
	}

	int retries = 0;
	while (1) {
		/* increment reader if no writer active */
		fpm_spinlock(&s->lock, 1);
		if (!s->writer_active) {
			s->reader_count += 1;
#ifdef PHP_FPM_ZLOG_TRACE
			unsigned int current_reader_count = s->reader_count;
#endif
			fpm_unlock(s->lock);
#ifdef PHP_FPM_ZLOG_TRACE
			zlog(ZLOG_DEBUG, "scoreboard: for proc %d reader incremented to value %u", getpid(), current_reader_count);
#endif
			break;
		}
		fpm_unlock(s->lock);

		sched_yield();

        if (++retries > FPM_SCOREBOARD_SPINLOCK_MAX_RETRIES) {
            zlog(ZLOG_WARNING, "scoreboard: reader waited too long for writer to release lock.");
			fpm_scoreboard_readers_decrement(s);
			return NULL;
        }
	}

	return s;
}
/* }}} */

void fpm_scoreboard_release(struct fpm_scoreboard_s *scoreboard) {
	if (!scoreboard) {
		return;
	}

	fpm_scoreboard_readers_decrement(scoreboard);
}

struct fpm_scoreboard_s *fpm_scoreboard_copy(struct fpm_scoreboard_s *scoreboard, int copy_procs)
{
	struct fpm_scoreboard_s *scoreboard_copy;
	struct fpm_scoreboard_proc_s *scoreboard_proc_p;
	struct fpm_scoreboard_request_s *request_slots_copy;
	size_t scoreboard_size, scoreboard_nprocs_size, request_slots_size;
	unsigned int request_slot_count;
	int i;
	void *mem;

	if (!scoreboard) {
		scoreboard = fpm_scoreboard_get();
	}

	/* The slot count is fixed when the scoreboard is created, so it can be read before taking the lock. */
	request_slot_count = scoreboard ? scoreboard->request_slot_count : 0;

	if (copy_procs) {
		scoreboard_size = sizeof(struct fpm_scoreboard_s);
		scoreboard_nprocs_size = sizeof(struct fpm_scoreboard_proc_s) * scoreboard->nprocs;
		request_slots_size = sizeof(struct fpm_scoreboard_request_s) * request_slot_count * scoreboard->nprocs;

		mem = malloc(scoreboard_size + scoreboard_nprocs_size + request_slots_size);
	} else {
		mem = malloc(sizeof(struct fpm_scoreboard_s));
	}

	if (!mem) {
		zlog(ZLOG_ERROR, "scoreboard: failed to allocate memory for copy");
		return NULL;
	}

	scoreboard_copy = mem;

	scoreboard = fpm_scoreboard_acquire(scoreboard, FPM_SCOREBOARD_LOCK_NOHANG);
	if (!scoreboard) {
		free(mem);
		zlog(ZLOG_ERROR, "scoreboard: failed to lock (already locked)");
		return NULL;
	}

	*scoreboard_copy = *scoreboard;

	if (copy_procs) {
		mem += scoreboard_size;

		/* The copy must not keep pointing at the live shared slots: readers of the copy would see them change. */
		request_slots_copy = (struct fpm_scoreboard_request_s *) ((char *) mem + scoreboard_nprocs_size);
		for (i = 0; i < scoreboard->nprocs; i++, mem += sizeof(struct fpm_scoreboard_proc_s)) {
			scoreboard_proc_p = fpm_scoreboard_proc_acquire(scoreboard, i, FPM_SCOREBOARD_LOCK_HANG);
			scoreboard_copy->procs[i] = *scoreboard_proc_p;
			fpm_scoreboard_proc_release(scoreboard_proc_p);
			memcpy(request_slots_copy + (size_t) i * request_slot_count,
				scoreboard_proc_p->request_slots,
				sizeof(struct fpm_scoreboard_request_s) * request_slot_count);
			scoreboard_copy->procs[i].request_slots = request_slots_copy + (size_t) i * request_slot_count;
		}
	}

	fpm_scoreboard_release(scoreboard);

	return scoreboard_copy;
}

void fpm_scoreboard_free_copy(struct fpm_scoreboard_s *scoreboard)
{
	free(scoreboard);
}

struct fpm_scoreboard_proc_s *fpm_scoreboard_proc_acquire(struct fpm_scoreboard_s *scoreboard, int child_index, int nohang) /* {{{ */
{
	struct fpm_scoreboard_proc_s *proc;

	proc = fpm_scoreboard_proc_get(scoreboard, child_index);
	if (!proc) {
		return NULL;
	}

	if (!fpm_spinlock(&proc->lock, nohang)) {
		return NULL;
	}

	return proc;
}
/* }}} */

void fpm_scoreboard_proc_release(struct fpm_scoreboard_proc_s *proc) /* {{{ */
{
	if (!proc) {
		return;
	}

	proc->lock = 0;
}

void fpm_scoreboard_free(struct fpm_worker_pool_s *wp) /* {{{ */
{
	size_t scoreboard_procs_size, request_slots_size;
	struct fpm_scoreboard_s *scoreboard = wp->scoreboard;
	unsigned int request_slot_count;

	if (!scoreboard) {
		zlog(ZLOG_ERROR, "**scoreboard is NULL");
		return;
	}

	request_slot_count = fpm_scoreboard_request_slot_count(wp);
	scoreboard_procs_size = sizeof(struct fpm_scoreboard_proc_s) * wp->config->pm_max_children;
	request_slots_size = sizeof(struct fpm_scoreboard_request_s) * request_slot_count * wp->config->pm_max_children;

	if (scoreboard->trace_snapshots) {
		fpm_shm_free(scoreboard->trace_snapshots,
			scoreboard->trace_snapshot_stride * request_slot_count * scoreboard->nprocs);
	}
	fpm_shm_free(scoreboard, sizeof(struct fpm_scoreboard_s) + scoreboard_procs_size + request_slots_size);
}
/* }}} */

void fpm_scoreboard_child_use(struct fpm_child_s *child, pid_t pid) /* {{{ */
{
	struct fpm_scoreboard_proc_s *proc;
	fpm_scoreboard = child->wp->scoreboard;
	fpm_scoreboard_i = child->scoreboard_i;
	proc = fpm_scoreboard_proc_get_from_child(child);
	if (!proc) {
		return;
	}
	proc->pid = pid;
	proc->start_epoch = time(NULL);
}
/* }}} */

/* Called only in the forked child: trim its local VMA while master keeps the full MAP_SHARED arena. */
void fpm_scoreboard_trace_snapshot_child_trim(struct fpm_worker_pool_s *wp, int child_index)
{
	struct fpm_scoreboard_s *scoreboard;
	char *base;
	size_t arena_size, keep_offset, keep_size, suffix_offset, suffix_size;

	if (!wp || !(scoreboard = wp->scoreboard) || !scoreboard->trace_snapshots
		|| !scoreboard->trace_snapshot_stride || child_index < 0
		|| (unsigned int) child_index >= scoreboard->nprocs) {
		return;
	}

	base = (char *) scoreboard->trace_snapshots;
	keep_size = scoreboard->trace_snapshot_stride * scoreboard->request_slot_count;
	keep_offset = (size_t) child_index * keep_size;
	arena_size = keep_size * scoreboard->nprocs;
	suffix_offset = keep_offset + keep_size;
	suffix_size = arena_size - suffix_offset;

	if (keep_offset && !fpm_shm_free(base, keep_offset)) {
		zlog(ZLOG_WARNING, "[pool %s] unable to trim snapshot sidecar prefix from child mapping", wp->config->name);
	}
	if (suffix_size && !fpm_shm_free(base + suffix_offset, suffix_size)) {
		zlog(ZLOG_WARNING, "[pool %s] unable to trim snapshot sidecar suffix from child mapping", wp->config->name);
	}
}

/* Status children only read shared scoreboard fields and must not dereference snapshot pointers. */
void fpm_scoreboard_trace_snapshot_child_unmap(struct fpm_worker_pool_s *wp)
{
	struct fpm_scoreboard_s *scoreboard;
	size_t arena_size;

	if (!wp || !(scoreboard = wp->scoreboard) || !scoreboard->trace_snapshots
		|| !scoreboard->trace_snapshot_stride || !scoreboard->nprocs) {
		return;
	}

	arena_size = scoreboard->trace_snapshot_stride * scoreboard->request_slot_count * scoreboard->nprocs;
	if (!fpm_shm_free(scoreboard->trace_snapshots, arena_size)) {
		zlog(ZLOG_WARNING, "[pool %s] unable to unmap inherited trace snapshot arena in status child", wp->config->name);
	}
}

static void fpm_scoreboard_trace_snapshot_clear_slot_internal(
	struct fpm_scoreboard_proc_s *proc, unsigned int slot_index,
	int simulate_madvise_failure, int *failure_injected)
{
	struct fpm_scoreboard_request_s *slot;
	fpm_request_trace_snapshot *snapshot;

	if (!proc || !proc->request_slots || slot_index >= proc->request_slot_count) {
		return;
	}
	slot = &proc->request_slots[slot_index];
	slot->trace_snapshot_valid = 0;
	slot->trace_snapshot_key = 0;
	if (!proc->trace_snapshot) {
		return;
	}
	snapshot = (fpm_request_trace_snapshot *) ((char *) proc->trace_snapshot
		+ (size_t) slot_index * proc->trace_snapshot_stride);
#ifdef MADV_REMOVE
	long page_size = sysconf(_SC_PAGESIZE);
	if (page_size > 0 && proc->trace_snapshot_stride % (size_t) page_size == 0
		&& (uintptr_t) snapshot % (uintptr_t) page_size == 0) {
		if (simulate_madvise_failure) {
			if (failure_injected) {
				*failure_injected = 1;
			}
		} else if (madvise(snapshot, proc->trace_snapshot_stride, MADV_REMOVE) == 0) {
			return;
		}
	}
#endif
	memset(snapshot, 0, sizeof(*snapshot));
}

void fpm_scoreboard_trace_snapshot_clear_for_key(struct fpm_scoreboard_proc_s *proc, unsigned long long key)
{
	unsigned int i;

	if (!proc || !key || !proc->request_slots) {
		return;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		struct fpm_scoreboard_request_s *slot = &proc->request_slots[i];
		if (slot->used && slot->key == key) {
			fpm_scoreboard_trace_snapshot_clear_slot_internal(proc, i, 0, NULL);
			return;
		}
	}
}

void fpm_scoreboard_trace_snapshot_clear(struct fpm_scoreboard_proc_s *proc)
{
	unsigned int i;

	if (!proc || !proc->request_slots) {
		return;
	}
	for (i = 0; i < proc->request_slot_count; i++) {
		fpm_scoreboard_trace_snapshot_clear_slot_internal(proc, i, 0, NULL);
	}
}

#ifdef ZEND_DEBUG
unsigned int fpm_scoreboard_trace_snapshot_clear_fallback_selftest(void)
{
	struct fpm_scoreboard_proc_s proc = {0};
	struct fpm_scoreboard_request_s proc_slots[FPM_SCOREBOARD_REQUEST_SLOTS_MIN] = {{0}};
	long page_size = sysconf(_SC_PAGESIZE);
	fpm_request_trace_snapshot *snapshot, *next_snapshot;
	unsigned char *arena, *prefix_sentinel, *tail_sentinel = NULL, *next_slot;
	size_t page_size_bytes, rounded_size, stride, group_size, arena_size, i;
	unsigned int result = 0;
	int failure_injected = 0;

	if (page_size <= 0) {
		return 0;
	}
	page_size_bytes = (size_t) page_size;
	if (sizeof(*snapshot) > SIZE_MAX - (page_size_bytes - 1)) {
		return 0;
	}
	rounded_size = sizeof(*snapshot) + page_size_bytes - 1;
	stride = (rounded_size / page_size_bytes) * page_size_bytes;
	if (!stride || stride > SIZE_MAX / FPM_SCOREBOARD_REQUEST_SLOTS_MIN) {
		return 0;
	}
	group_size = stride * FPM_SCOREBOARD_REQUEST_SLOTS_MIN;
	if (page_size_bytes > (SIZE_MAX - group_size) / 2) {
		return 0;
	}
	arena_size = group_size + 2 * page_size_bytes;
	arena = fpm_shm_alloc(arena_size);
	if (!arena) {
		return 0;
	}

	memset(arena, 0xa5, arena_size);
	prefix_sentinel = arena;
	snapshot = (fpm_request_trace_snapshot *) (arena + page_size_bytes);
	next_snapshot = (fpm_request_trace_snapshot *) ((char *) snapshot + stride);
	proc.trace_snapshot = snapshot;
	proc.trace_snapshot_stride = stride;
	proc.request_slots = proc_slots;
	proc.request_slot_count = FPM_SCOREBOARD_REQUEST_SLOTS_MIN;
	proc.request_slots[0].used = 1;
	proc.request_slots[0].key = 77;
	proc.request_slots[0].trace_snapshot_valid = 1;
	proc.request_slots[0].trace_snapshot_key = 77;
	proc.request_slots[1].used = 1;
	proc.request_slots[1].key = 78;
	proc.request_slots[1].trace_snapshot_valid = 1;
	proc.request_slots[1].trace_snapshot_key = 78;
	proc.request_slots[0].request_stage = FPM_REQUEST_EXECUTING;
	proc.request_slots[1].request_stage = FPM_REQUEST_EXECUTING;
	memset(snapshot, 0x11, sizeof(*snapshot));
	memset(next_snapshot, 0x22, sizeof(*next_snapshot));
	next_slot = (unsigned char *) next_snapshot + stride;
	*prefix_sentinel = 0x3c;
	*next_slot = 0xc3;
	if (sizeof(*snapshot) < stride) {
		tail_sentinel = (unsigned char *) snapshot + sizeof(*snapshot);
		*tail_sentinel = 0x5a;
	}
	if ((uintptr_t) snapshot % page_size_bytes == 0 && stride % page_size_bytes == 0
		&& (uintptr_t) next_snapshot % page_size_bytes == 0) {
		result |= 1u << 0;
	}

	fpm_scoreboard_trace_snapshot_clear_slot_internal(&proc, 0, 1, &failure_injected);
	for (i = 0; i < sizeof(*snapshot); i++) {
		if (((unsigned char *) snapshot)[i] != 0) {
			break;
		}
	}
	if (i == sizeof(*snapshot) && !proc.request_slots[0].trace_snapshot_valid
		&& !proc.request_slots[0].trace_snapshot_key) {
		result |= 1u << 1;
	}
	for (i = 0; i < sizeof(*next_snapshot); i++) {
		if (((unsigned char *) next_snapshot)[i] != 0x22) {
			break;
		}
	}
	if (i == sizeof(*next_snapshot) && proc.request_slots[1].trace_snapshot_valid
		&& proc.request_slots[1].trace_snapshot_key == 78) {
		result |= 1u << 2;
	}
	if (*prefix_sentinel == 0x3c && *next_slot == 0xc3
		&& (!tail_sentinel || *tail_sentinel == 0x5a)) {
		result |= 1u << 3;
	}
#ifdef MADV_REMOVE
	if (failure_injected) {
		result |= 1u << 5;
	}
#else
	result |= 1u << 5;
#endif

	if (fpm_shm_free(arena, arena_size)) {
		result |= 1u << 4;
	}
	return result;
}
#endif

void fpm_scoreboard_proc_free(struct fpm_child_s *child) /* {{{ */
{
	struct fpm_worker_pool_s *wp = child->wp;
	struct fpm_scoreboard_s *scoreboard = wp->scoreboard;
	struct fpm_scoreboard_request_s *request_slots;
	unsigned int request_slot_count;
	int child_index = child->scoreboard_i;

	if (!scoreboard) {
		return;
	}

	if (child_index < 0 || child_index >= wp->config->pm_max_children) {
		return;
	}

	if (scoreboard->procs[child_index].used > 0) {
		fpm_scoreboard_trace_snapshot_clear(&scoreboard->procs[child_index]);
		/* The slot pointer and count belong to the scoreboard slot, not to the child that used it. */
		request_slots = scoreboard->procs[child_index].request_slots;
		request_slot_count = scoreboard->procs[child_index].request_slot_count;
		memset(&scoreboard->procs[child_index], 0, sizeof(struct fpm_scoreboard_proc_s));
		scoreboard->procs[child_index].request_slots = request_slots;
		scoreboard->procs[child_index].request_slot_count = request_slot_count;
		memset(request_slots, 0, sizeof(struct fpm_scoreboard_request_s) * request_slot_count);
	}

	/* set this slot as free to avoid search on next alloc */
	scoreboard->free_proc = child_index;
}
/* }}} */

int fpm_scoreboard_proc_alloc(struct fpm_child_s *child) /* {{{ */
{
	int i = -1;
	struct fpm_worker_pool_s *wp = child->wp;
	struct fpm_scoreboard_s *scoreboard = wp->scoreboard;
	int nprocs = wp->config->pm_max_children;

	if (!scoreboard) {
		return -1;
	}

	/* first try the slot which is supposed to be free */
	if (scoreboard->free_proc >= 0 && scoreboard->free_proc < nprocs) {
		if (!scoreboard->procs[scoreboard->free_proc].used) {
			i = scoreboard->free_proc;
		}
	}

	if (i < 0) { /* the supposed free slot is not, let's search for a free slot */
		zlog(ZLOG_DEBUG, "[pool %s] the proc->free_slot was not free. Let's search", scoreboard->pool);
		for (i = 0; i < nprocs; i++) {
			if (!scoreboard->procs[i].used) { /* found */
				break;
			}
		}
	}

	/* no free slot */
	if (i < 0 || i >= nprocs) {
		zlog(ZLOG_ERROR, "[pool %s] no free scoreboard slot", scoreboard->pool);
		return -1;
	}

	scoreboard->procs[i].used = 1;
	scoreboard->procs[i].trace_snapshot_stride = scoreboard->trace_snapshot_stride;
	scoreboard->procs[i].trace_snapshot = scoreboard->trace_snapshots
		? (fpm_request_trace_snapshot *) ((char *) scoreboard->trace_snapshots
			+ (size_t) i * scoreboard->trace_snapshot_stride * scoreboard->request_slot_count)
		: NULL;
	child->scoreboard_i = i;

	/* supposed next slot is free */
	if (i + 1 >= nprocs) {
		scoreboard->free_proc = 0;
	} else {
		scoreboard->free_proc = i + 1;
	}

	return 0;
}
/* }}} */

#ifdef HAVE_TIMES
float fpm_scoreboard_get_tick(void)
{
	return fpm_scoreboard_tick;
}
#endif
