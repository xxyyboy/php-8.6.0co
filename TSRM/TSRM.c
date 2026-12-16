/*
   +----------------------------------------------------------------------+
   | Thread Safe Resource Manager                                         |
   +----------------------------------------------------------------------+
   | Copyright (c) 1999-2011, Andi Gutmans, Sascha Schumann, Zeev Suraski |
   | This source file is subject to the TSRM license, that is bundled     |
   | with this package in the file LICENSE                                |
   +----------------------------------------------------------------------+
   | Authors:  Zeev Suraski <zeev@php.net>                                |
   +----------------------------------------------------------------------+
*/

#include "TSRM.h"

#ifdef ZTS

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#ifdef __linux__
# include <link.h>
# include <elf.h>
#endif

#if ZEND_DEBUG
# include <assert.h>
# define TSRM_ASSERT(c) assert(c)
#else
# define TSRM_ASSERT(c)
#endif

typedef struct _tsrm_tls_entry tsrm_tls_entry;

/* TSRMLS_CACHE_DEFINE; is already done in Zend, this is being always compiled statically. */
TSRMLS_CACHE_EXTERN();

struct _tsrm_tls_entry {
	void **storage;
	int count;
	THREAD_T thread_id;
	tsrm_tls_entry *next;
};

typedef struct {
	size_t size;
	ts_allocate_ctor ctor;
	ts_allocate_dtor dtor;
	ptrdiff_t fast_offset;
	/* When set, storage comes from __thread memory instead of being allocated by TSRM. */
	void *(*tls_addr)(void);
	int done;
} tsrm_resource_type;


/* The memory manager table */
static tsrm_tls_entry	**tsrm_tls_table=NULL;
static int				tsrm_tls_table_size;
static ts_rsrc_id		id_count;

/* The resource sizes table */
static tsrm_resource_type	*resource_types_table=NULL;
static int					resource_types_table_size;

/* Reserved space for fast globals access */
static size_t tsrm_reserved_pos  = 0;
static size_t tsrm_reserved_size = 0;
static size_t tsrm_reserved_front = 0;

static MUTEX_T tsmm_mutex;	  /* thread-safe memory manager mutex */
static MUTEX_T tsrm_env_mutex; /* tsrm environ mutex */

/* ---- Several TSRM contexts on one thread (tsrm_ctx_*, implemented at the end of this file) ----
 *
 * A context is a tsrm_tls_entry that is NOT registered in tsrm_tls_table, so it never competes
 * with the thread's own entry for the thread-id key. Switching contexts swaps three things:
 *   1. the pthread key (what tsrm_get_ls_cache()/ts_resource_ex() read),
 *   2. _tsrm_ls_cache  (what EG()/CG()/PG()/... read inside the engine),
 *   3. the thread-local (__thread / ZEND_TLS) variables that hold per-request state.
 *
 * (3) is the hard part. Besides the blocks registered with ts_allocate_tls_id() (alloc_globals,
 * language_scanner_globals) there are about twenty plain ZEND_TLS variables scattered over the
 * engine and the extensions (spl/autoload registries, pcre contexts, lexbor, ...). They hold pointers
 * into the request heap, so they must follow the context or a heap pointer of one request gets freed
 * in another request's heap.
 *
 * Rather than enumerating them, the whole TLS segment of the module that contains TSRM is saved and
 * restored as one image. That covers every variable of every extension that is linked into the same
 * module (a static build; extensions loaded with dl() have their own TLS segments and are not covered).
 * The address and size of the segment are found at run time (dl_iterate_phdr + __tls_get_addr), nothing
 * is hard coded. A few variables describe the THREAD, not the request, and are written back after
 * every restore: tsrm_ctx_cur, in_main_thread, is_thread_shutdown, _tsrm_ls_cache.
 *
 * Variables registered with ts_allocate_tls_id() are ordinary TLS variables of the same segment, so the
 * whole-segment image already covers them. The per-resource images (tls_image) are kept for a context
 * that is created from a thread whose segment cannot be located, and as a self-check.
 */
typedef struct _tsrm_ctx tsrm_ctx;
struct _tsrm_ctx {
	tsrm_tls_entry *entry;
	void **tls_image;
	int tls_image_count;
	char *seg_image;		/* saved copy of this context's TLS segment while it is not installed */
	bool adopted;			/* wrapper around the thread's own entry; the entry is not owned by us */
	THREAD_T thread_id;
	tsrm_ctx *next;			/* list, protected by tsmm_mutex */
};

static tsrm_ctx *tsrm_ctx_head = NULL;			/* protected by tsmm_mutex */
static int tsrm_ctx_owned_count = 0;			/* contexts created by tsrm_ctx_new(), protected by tsmm_mutex */
static TSRM_TLS tsrm_ctx *tsrm_ctx_cur = NULL;	/* context currently installed on this thread */

/* TLS segment of the module that contains this file */
typedef struct {
	bool located;
	size_t size;				/* PT_TLS p_memsz */
	size_t filesz;				/* PT_TLS p_filesz (the initialised part) */
	const void *init_image;		/* PT_TLS initialisation image (read only, in the mapped module) */
	size_t modid;				/* dlpi_tls_modid */
} tsrm_tls_seg_info;

static tsrm_tls_seg_info tsrm_tls_seg;
static size_t tsrm_tls_keep_off[4];		/* offsets (inside the segment) of the variables kept across switches */
static size_t tsrm_tls_keep_len[4];
static int tsrm_tls_keep_count;

static void tsrm_ctx_shutdown_thread(void);
static void tsrm_ctx_forget_entry(tsrm_tls_entry *entry);


/* New thread handlers */
static tsrm_thread_begin_func_t tsrm_new_thread_begin_handler = NULL;
static tsrm_thread_end_func_t tsrm_new_thread_end_handler = NULL;
static tsrm_shutdown_func_t tsrm_shutdown_handler = NULL;

/* Debug support */
int tsrm_error(int level, const char *format, ...);

/* Read a resource from a thread's resource storage */
static int tsrm_error_level;
static FILE *tsrm_error_file;

#ifdef TSRM_DEBUG
#define TSRM_ERROR(args) tsrm_error args
#define TSRM_SAFE_RETURN_RSRC(array, offset, range)																		\
	{																													\
		int unshuffled_offset = TSRM_UNSHUFFLE_RSRC_ID(offset);															\
																														\
		if (offset==0) {																								\
			return &array;																								\
		} else if ((unshuffled_offset)>=0 && (unshuffled_offset)<(range)) {												\
			TSRM_ERROR((TSRM_ERROR_LEVEL_INFO, "Successfully fetched resource id %d for thread id %ld - 0x%0.8X",		\
						unshuffled_offset, (long) thread_resources->thread_id, array[unshuffled_offset]));				\
			return array[unshuffled_offset];																			\
		} else {																										\
			TSRM_ERROR((TSRM_ERROR_LEVEL_ERROR, "Resource id %d is out of range (%d..%d)",								\
						unshuffled_offset, TSRM_SHUFFLE_RSRC_ID(0), TSRM_SHUFFLE_RSRC_ID(thread_resources->count-1)));	\
			return NULL;																								\
		}																												\
	}
#else
#define TSRM_ERROR(args)
#define TSRM_SAFE_RETURN_RSRC(array, offset, range)		\
	if (offset==0) {									\
		return &array;									\
	} else {											\
		return array[TSRM_UNSHUFFLE_RSRC_ID(offset)];	\
	}
#endif

#ifdef TSRM_WIN32
static DWORD tls_key;
# define tsrm_tls_set(what)		TlsSetValue(tls_key, (void*)(what))
# define tsrm_tls_get()			TlsGetValue(tls_key)
#else
static pthread_key_t tls_key;
# define tsrm_tls_set(what)		pthread_setspecific(tls_key, (void*)(what))
# define tsrm_tls_get()			pthread_getspecific(tls_key)
#endif

TSRM_TLS bool in_main_thread = false;
TSRM_TLS bool is_thread_shutdown = false;

/* Startup TSRM (call once for the entire process) */
TSRM_API bool tsrm_startup(int expected_threads, int expected_resources, int debug_level, const char *debug_filename)
{/*{{{*/
#ifdef TSRM_WIN32
	tls_key = TlsAlloc();
#else
	pthread_key_create(&tls_key, 0);
#endif

	/* ensure singleton */
	in_main_thread = true;
	is_thread_shutdown = false;

	tsrm_error_file = stderr;
	tsrm_error_set(debug_level, debug_filename);
	tsrm_tls_table_size = expected_threads;

	tsrm_tls_table = (tsrm_tls_entry **) calloc(tsrm_tls_table_size, sizeof(tsrm_tls_entry *));
	if (!tsrm_tls_table) {
		TSRM_ERROR((TSRM_ERROR_LEVEL_ERROR, "Unable to allocate TLS table"));
		is_thread_shutdown = true;
		return 0;
	}
	id_count=0;

	resource_types_table_size = expected_resources;
	resource_types_table = (tsrm_resource_type *) calloc(resource_types_table_size, sizeof(tsrm_resource_type));
	if (!resource_types_table) {
		TSRM_ERROR((TSRM_ERROR_LEVEL_ERROR, "Unable to allocate resource types table"));
		is_thread_shutdown = true;
		free(tsrm_tls_table);
		return 0;
	}

	tsmm_mutex = tsrm_mutex_alloc();

	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Started up TSRM, %d expected threads, %d expected resources", expected_threads, expected_resources));

	tsrm_reserved_pos  = 0;
	tsrm_reserved_size = 0;
	tsrm_reserved_front = 0;

	tsrm_env_mutex = tsrm_mutex_alloc();

	return 1;
}/*}}}*/

static void ts_free_resources(tsrm_tls_entry *thread_resources)
{
	bool own_thread = thread_resources->thread_id == tsrm_thread_id();

	/* Need to destroy in reverse order to respect dependencies. */
	for (int i = thread_resources->count - 1; i >= 0; i--) {
		if (!resource_types_table[i].done) {
			/* A __thread block of a foreign thread is inaccessible. */
			if (resource_types_table[i].tls_addr && !own_thread) {
				continue;
			}
			if (resource_types_table[i].dtor) {
				resource_types_table[i].dtor(thread_resources->storage[i]);
			}

			if (!resource_types_table[i].fast_offset && !resource_types_table[i].tls_addr) {
				free(thread_resources->storage[i]);
			}
		}
	}

	free(thread_resources->storage);
}

/* Shutdown TSRM (call once for the entire process). Tears down every thread left
 * in the table. For resources allocated with ts_allocate_tls_id(), only the dtor
 * of the calling thread is invoked. */
TSRM_API void tsrm_shutdown(void)
{/*{{{*/
	if (is_thread_shutdown) {
		/* shutdown must only occur once */
		return;
	}

	is_thread_shutdown = true;

	if (!in_main_thread) {
		/* only the main thread may shutdown tsrm */
		return;
	}

	/* Contexts created with tsrm_ctx_new() are not in tsrm_tls_table. They should have been freed
	 * before module shutdown; free whatever is left while the thread's own entry still exists. */
	tsrm_ctx_shutdown_thread();

	for (int i=0; i<tsrm_tls_table_size; i++) {
		tsrm_tls_entry *p = tsrm_tls_table[i], *next_p;

		while (p) {
			next_p = p->next;
			if (resource_types_table) {
				/* This call will already free p->storage for us */
				ts_free_resources(p);
			} else {
				free(p->storage);
			}
			free((char *) p - tsrm_reserved_front);
			p = next_p;
		}
	}
	free(tsrm_tls_table);
	free(resource_types_table);
	tsrm_mutex_free(tsmm_mutex);
	tsrm_mutex_free(tsrm_env_mutex);
	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Shutdown TSRM"));
	if (tsrm_error_file!=stderr) {
		fclose(tsrm_error_file);
	}
#ifdef TSRM_WIN32
	TlsFree(tls_key);
#else
	pthread_setspecific(tls_key, 0);
	pthread_key_delete(tls_key);
#endif
	if (tsrm_shutdown_handler) {
		tsrm_shutdown_handler();
	}
	tsrm_new_thread_begin_handler = NULL;
	tsrm_new_thread_end_handler = NULL;
	tsrm_shutdown_handler = NULL;

	tsrm_reserved_pos  = 0;
	tsrm_reserved_size = 0;
	tsrm_reserved_front = 0;
}/*}}}*/

/* {{{ */
/* environ lock api */
TSRM_API void tsrm_env_lock(void) {
	tsrm_mutex_lock(tsrm_env_mutex);
}

TSRM_API void tsrm_env_unlock(void) {
	tsrm_mutex_unlock(tsrm_env_mutex);
} /* }}} */

/* enlarge the arrays for the already active threads */
static void tsrm_update_active_threads(void)
{/*{{{*/
	if (tsrm_ctx_owned_count > 0) {
		/* Contexts are not in tsrm_tls_table, so their storage arrays cannot be grown here, and
		 * a constructor must not run on them while another context is installed. Every module
		 * has to be registered before the first tsrm_ctx_new(). */
		fprintf(stderr, "TSRM: a resource was allocated after tsrm_ctx_new(); load all modules first (dl() is not supported with coroutine contexts)\n");
		abort();
	}

	for (int i=0; i<tsrm_tls_table_size; i++) {
		tsrm_tls_entry *p = tsrm_tls_table[i];

		while (p) {
			if (p->count < id_count) {
				int j;

				p->storage = (void *) realloc(p->storage, sizeof(void *)*id_count);
				for (j=p->count; j<id_count; j++) {
					if (resource_types_table[j].tls_addr) {
						TSRM_ASSERT(p->thread_id == tsrm_thread_id());
						p->storage[j] = resource_types_table[j].tls_addr();
					} else if (resource_types_table[j].fast_offset) {
						p->storage[j] = (void *) (((char*)p) + resource_types_table[j].fast_offset);
					} else {
						p->storage[j] = (void *) malloc(resource_types_table[j].size);
					}
					if (resource_types_table[j].ctor) {
						resource_types_table[j].ctor(p->storage[j]);
					}
				}
				p->count = id_count;
			}
			p = p->next;
		}
	}
}/*}}}*/


/* allocates a new thread-safe-resource id */
TSRM_API ts_rsrc_id ts_allocate_id(ts_rsrc_id *rsrc_id, size_t size, ts_allocate_ctor ctor, ts_allocate_dtor dtor)
{/*{{{*/
	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Obtaining a new resource id, %d bytes", size));

	tsrm_mutex_lock(tsmm_mutex);

	/* obtain a resource id */
	*rsrc_id = TSRM_SHUFFLE_RSRC_ID(id_count++);
	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Obtained resource id %d", *rsrc_id));

	/* store the new resource type in the resource sizes table */
	if (resource_types_table_size < id_count) {
		tsrm_resource_type *_tmp;
		_tmp = (tsrm_resource_type *) realloc(resource_types_table, sizeof(tsrm_resource_type)*id_count);
		if (!_tmp) {
			TSRM_ERROR((TSRM_ERROR_LEVEL_ERROR, "Unable to allocate storage for resource"));
			id_count--;
			*rsrc_id = 0;
			tsrm_mutex_unlock(tsmm_mutex);
			return 0;
		}
		resource_types_table = _tmp;
		resource_types_table_size = id_count;
	}
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].size = size;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].ctor = ctor;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].dtor = dtor;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].fast_offset = 0;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].tls_addr = NULL;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].done = 0;

	tsrm_update_active_threads();
	tsrm_mutex_unlock(tsmm_mutex);

	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Successfully allocated new resource id %d", *rsrc_id));
	return *rsrc_id;
}/*}}}*/


/* Reserve space for fast thread-safe-resources */
TSRM_API void tsrm_reserve(size_t size)
{/*{{{*/
	tsrm_reserved_pos  = 0;
	tsrm_reserved_size = TSRM_ALIGNED_SIZE(size);
}/*}}}*/


/* Carve a fixed-offset front region out of the reserved space. It is placed
 * before the TLS entry, so the hot globals get compile-time-constant negative
 * offsets from the cache pointer. */
TSRM_API void tsrm_reserve_fast_front(size_t size)
{
	tsrm_reserved_front = TSRM_ALIGNED_SIZE(size);
	tsrm_reserved_size -= tsrm_reserved_front;
}


/* allocates a new fast thread-safe-resource id */
TSRM_API ts_rsrc_id ts_allocate_fast_id(ts_rsrc_id *rsrc_id, size_t *offset, size_t size, ts_allocate_ctor ctor, ts_allocate_dtor dtor)
{/*{{{*/
	tsrm_mutex_lock(tsmm_mutex);
	size = TSRM_ALIGNED_SIZE(size);
	if (tsrm_reserved_size - tsrm_reserved_pos < size) {
		TSRM_ERROR((TSRM_ERROR_LEVEL_ERROR, "Unable to allocate space for fast resource"));
		*rsrc_id = 0;
		*offset = 0;
		tsrm_mutex_unlock(tsmm_mutex);
		return 0;
	}
	ptrdiff_t fixed_offset = TSRM_ALIGNED_SIZE(sizeof(tsrm_tls_entry)) + tsrm_reserved_pos;
	tsrm_reserved_pos += size;
	tsrm_mutex_unlock(tsmm_mutex);

	return ts_allocate_fast_id_at(rsrc_id, offset, fixed_offset, size, ctor, dtor);
}/*}}}*/


TSRM_API ts_rsrc_id ts_allocate_fast_id_at(ts_rsrc_id *rsrc_id, size_t *offset, ptrdiff_t fixed_offset, size_t size, ts_allocate_ctor ctor, ts_allocate_dtor dtor)
{
	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Obtaining a new fast resource id, %d bytes", size));

	tsrm_mutex_lock(tsmm_mutex);

	/* obtain a resource id */
	*rsrc_id = TSRM_SHUFFLE_RSRC_ID(id_count++);
	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Obtained resource id %d", *rsrc_id));

	size = TSRM_ALIGNED_SIZE(size);
	*offset = (size_t) fixed_offset;

	/* store the new resource type in the resource sizes table */
	if (resource_types_table_size < id_count) {
		tsrm_resource_type *_tmp;
		_tmp = (tsrm_resource_type *) realloc(resource_types_table, sizeof(tsrm_resource_type)*id_count);
		if (!_tmp) {
			TSRM_ERROR((TSRM_ERROR_LEVEL_ERROR, "Unable to allocate storage for resource"));
			id_count--;
			*rsrc_id = 0;
			tsrm_mutex_unlock(tsmm_mutex);
			return 0;
		}
		resource_types_table = _tmp;
		resource_types_table_size = id_count;
	}
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].size = size;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].ctor = ctor;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].dtor = dtor;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].fast_offset = *offset;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].tls_addr = NULL;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].done = 0;

	tsrm_update_active_threads();
	tsrm_mutex_unlock(tsmm_mutex);

	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Successfully allocated new resource id %d", *rsrc_id));
	return *rsrc_id;
}

/* allocates a resource id whose per-thread storage is a native __thread block */
TSRM_API ts_rsrc_id ts_allocate_tls_id(ts_rsrc_id *rsrc_id, void *(*tls_addr)(void), size_t size, ts_allocate_ctor ctor, ts_allocate_dtor dtor)
{
	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Obtaining a new TLS resource id, %d bytes", size));

	tsrm_mutex_lock(tsmm_mutex);

	*rsrc_id = TSRM_SHUFFLE_RSRC_ID(id_count++);

	if (resource_types_table_size < id_count) {
		tsrm_resource_type *_tmp;
		_tmp = (tsrm_resource_type *) realloc(resource_types_table, sizeof(tsrm_resource_type)*id_count);
		if (!_tmp) {
			TSRM_ERROR((TSRM_ERROR_LEVEL_ERROR, "Unable to allocate storage for resource"));
			id_count--;
			*rsrc_id = 0;
			tsrm_mutex_unlock(tsmm_mutex);
			return 0;
		}
		resource_types_table = _tmp;
		resource_types_table_size = id_count;
	}
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].size = size;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].ctor = ctor;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].dtor = dtor;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].fast_offset = 0;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].tls_addr = tls_addr;
	resource_types_table[TSRM_UNSHUFFLE_RSRC_ID(*rsrc_id)].done = 0;

	tsrm_update_active_threads();
	tsrm_mutex_unlock(tsmm_mutex);

	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Successfully allocated new TLS resource id %d", *rsrc_id));
	return *rsrc_id;
}

static void set_thread_local_storage_resource_to(tsrm_tls_entry *thread_resource)
{
	tsrm_tls_set(thread_resource);
	TSRMLS_CACHE = thread_resource;
}

/* Must be called with tsmm_mutex held */
static void allocate_new_resource(tsrm_tls_entry **thread_resources_ptr, THREAD_T thread_id)
{/*{{{*/
	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Creating data structures for thread %x", thread_id));
	/* The entry follows the fixed-offset front region.
	 * hot globals live at negative offsets from the TLS cache pointer. */
	char *block = (char *) malloc(tsrm_reserved_front + TSRM_ALIGNED_SIZE(sizeof(tsrm_tls_entry)) + tsrm_reserved_size);
	(*thread_resources_ptr) = (tsrm_tls_entry *) (block + tsrm_reserved_front);
	(*thread_resources_ptr)->storage = NULL;
	if (id_count > 0) {
		(*thread_resources_ptr)->storage = (void **) malloc(sizeof(void *)*id_count);
	}
	(*thread_resources_ptr)->count = id_count;
	(*thread_resources_ptr)->thread_id = thread_id;
	(*thread_resources_ptr)->next = NULL;

	/* Set thread local storage to this new thread resources structure */
	set_thread_local_storage_resource_to(*thread_resources_ptr);

	if (tsrm_new_thread_begin_handler) {
		tsrm_new_thread_begin_handler(thread_id);
	}
	for (int i=0; i<id_count; i++) {
		if (resource_types_table[i].done) {
			(*thread_resources_ptr)->storage[i] = NULL;
		} else {
			if (resource_types_table[i].tls_addr) {
				(*thread_resources_ptr)->storage[i] = resource_types_table[i].tls_addr();
			} else if (resource_types_table[i].fast_offset) {
				(*thread_resources_ptr)->storage[i] = (void *) (((char*)(*thread_resources_ptr)) + resource_types_table[i].fast_offset);
			} else {
				(*thread_resources_ptr)->storage[i] = (void *) malloc(resource_types_table[i].size);
			}
			if (resource_types_table[i].ctor) {
				resource_types_table[i].ctor((*thread_resources_ptr)->storage[i]);
			}
		}
	}

	if (tsrm_new_thread_end_handler) {
		tsrm_new_thread_end_handler(thread_id);
	}
}/*}}}*/

/* fetches the requested resource for the current thread */
TSRM_API void *ts_resource_ex(ts_rsrc_id id, THREAD_T *th_id)
{/*{{{*/
	THREAD_T thread_id;
	int hash_value;
	tsrm_tls_entry *thread_resources, **last_thread_resources;

	if (!th_id) {
		/* Fast path for looking up the resources for the current
		 * thread. Its used by just about every call to
		 * ts_resource_ex(). This avoids the need for a mutex lock
		 * and our hashtable lookup.
		 */
		thread_resources = tsrm_tls_get();

		if (thread_resources) {
			TSRM_ERROR((TSRM_ERROR_LEVEL_INFO, "Fetching resource id %d for current thread %d", id, (long) thread_resources->thread_id));
			/* Read a specific resource from the thread's resources.
			 * This is called outside of a mutex, so have to be aware about external
			 * changes to the structure as we read it.
			 */
			TSRM_SAFE_RETURN_RSRC(thread_resources->storage, id, thread_resources->count);
		}
		thread_id = tsrm_thread_id();
	} else {
		thread_id = *th_id;
	}

	TSRM_ERROR((TSRM_ERROR_LEVEL_INFO, "Fetching resource id %d for thread %ld", id, (long) thread_id));
	tsrm_mutex_lock(tsmm_mutex);

	hash_value = THREAD_HASH_OF(thread_id, tsrm_tls_table_size);
	thread_resources = tsrm_tls_table[hash_value];

	if (!thread_resources) {
		allocate_new_resource(&tsrm_tls_table[hash_value], thread_id);
		tsrm_mutex_unlock(tsmm_mutex);
		return ts_resource_ex(id, &thread_id);
	} else {
		 last_thread_resources = &tsrm_tls_table[hash_value];
		 while (thread_resources->thread_id != thread_id) {
			last_thread_resources = &thread_resources->next;
			if (thread_resources->next) {
				thread_resources = thread_resources->next;
			} else {
				allocate_new_resource(&thread_resources->next, thread_id);
				tsrm_mutex_unlock(tsmm_mutex);
				return ts_resource_ex(id, &thread_id);
			}
		 }
	}

	/* It's possible that the current thread resources are requested, and that we get here.
	 * This means that the TSRM key pointer and cached pointer are NULL, but there is still
	 * a thread resource associated with this ID in the hashtable. This can occur if a thread
	 * goes away, but its resources are never cleaned up, and then that thread ID is reused.
	 * Since we don't always have a way to know when a thread goes away, we can't clean up
	 * the thread's resources before the new thread spawns.
	 * To solve this issue, we'll free up the old thread resources gracefully (gracefully
	 * because there might still be resources open like database connection which need to
	 * be shut down cleanly). After freeing up, we'll create the new resources for this thread
	 * as if the stale resources never existed in the first place. From that point forward,
	 * it is as if that situation never occurred.
	 * The fact that this situation happens isn't that bad because a child process containing
	 * threads will eventually be respawned anyway by the SAPI, so the stale threads won't last
	 * forever. */
	TSRM_ASSERT(thread_resources->thread_id == thread_id);
	if (thread_id == tsrm_thread_id() && !tsrm_tls_get()) {
		tsrm_tls_entry *next = thread_resources->next;
		/* In case that extensions don't use the pointer passed from the dtor, but incorrectly
		 * use the global pointer, we need to setup the global pointer temporarily here. */
		set_thread_local_storage_resource_to(thread_resources);
		/* Dead thread with a recycled id: its __thread blocks are gone, and this
		 * thread's blocks were never constructed, so keep tls dtors from running. */
		thread_resources->thread_id = 0;
		ts_free_resources(thread_resources);
		free((char *) thread_resources - tsrm_reserved_front);
		/* Allocate a new resource at the same point in the linked list, and relink the next pointer */
		allocate_new_resource(last_thread_resources, thread_id);
		thread_resources = *last_thread_resources;
		thread_resources->next = next;
		/* We don't have to tail-call ts_resource_ex, we can take the fast path to the return
		 * because we already have the correct pointer. */
	}

	tsrm_mutex_unlock(tsmm_mutex);

	/* Read a specific resource from the thread's resources.
	 * This is called outside of a mutex, so have to be aware about external
	 * changes to the structure as we read it.
	 */
	TSRM_SAFE_RETURN_RSRC(thread_resources->storage, id, thread_resources->count);
}/*}}}*/


/* frees all resources allocated for the current thread */
void ts_free_thread(void)
{/*{{{*/
	tsrm_tls_entry *thread_resources;
	THREAD_T thread_id = tsrm_thread_id();
	int hash_value;
	tsrm_tls_entry *last=NULL;

	TSRM_ASSERT(!in_main_thread);

	tsrm_mutex_lock(tsmm_mutex);
	hash_value = THREAD_HASH_OF(thread_id, tsrm_tls_table_size);
	thread_resources = tsrm_tls_table[hash_value];

	while (thread_resources) {
		if (thread_resources->thread_id == thread_id) {
			tsrm_ctx_forget_entry(thread_resources);
			ts_free_resources(thread_resources);
			if (last) {
				last->next = thread_resources->next;
			} else {
				tsrm_tls_table[hash_value] = thread_resources->next;
			}
			tsrm_tls_set(0);
			free((char *) thread_resources - tsrm_reserved_front);
			break;
		}
		if (thread_resources->next) {
			last = thread_resources;
		}
		thread_resources = thread_resources->next;
	}
	tsrm_mutex_unlock(tsmm_mutex);
}/*}}}*/

/* deallocates all occurrences of a given id */
void ts_free_id(ts_rsrc_id id)
{/*{{{*/
	int rsrc_id = TSRM_UNSHUFFLE_RSRC_ID(id);
	THREAD_T current_thread = tsrm_thread_id();
	tsrm_ctx *current_ctx = tsrm_ctx_cur;

	tsrm_mutex_lock(tsmm_mutex);

	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Freeing resource id %d", id));

	if (tsrm_tls_table) {
		for (int i=0; i<tsrm_tls_table_size; i++) {
			tsrm_tls_entry *p = tsrm_tls_table[i];

			while (p) {
				if (p->count > rsrc_id && p->storage[rsrc_id]) {
					if (resource_types_table) {
						if (resource_types_table[rsrc_id].dtor) {
							resource_types_table[rsrc_id].dtor(p->storage[rsrc_id]);
						}
						if (!resource_types_table[rsrc_id].fast_offset && !resource_types_table[rsrc_id].tls_addr) {
							free(p->storage[rsrc_id]);
						}
					}
					p->storage[rsrc_id] = NULL;
				}
				p = p->next;
			}
		}
	}
	/* Coroutine-owned entries are not in tsrm_tls_table; release their resource occurrences too. */
	for (tsrm_ctx *ctx = tsrm_ctx_head; ctx; ctx = ctx->next) {
		if (ctx->adopted || !ctx->entry) {
			continue;
		}
		tsrm_tls_entry *p = ctx->entry;
		if (p->count > rsrc_id && p->storage[rsrc_id]) {
			bool switch_context = current_ctx && ctx->thread_id == current_thread && ctx != current_ctx;
			if (switch_context) {
				tsrm_ctx_switch(ctx);
			}
			if (resource_types_table[rsrc_id].dtor) {
				resource_types_table[rsrc_id].dtor(p->storage[rsrc_id]);
			}
			if (!resource_types_table[rsrc_id].fast_offset && !resource_types_table[rsrc_id].tls_addr) {
				free(p->storage[rsrc_id]);
			}
			p->storage[rsrc_id] = NULL;
			if (switch_context) {
				tsrm_ctx_switch(current_ctx);
			}
		}
	}
	resource_types_table[rsrc_id].done = 1;

	tsrm_mutex_unlock(tsmm_mutex);

	TSRM_ERROR((TSRM_ERROR_LEVEL_CORE, "Successfully freed resource id %d", id));
}/*}}}*/

TSRM_API void ts_apply_for_id(ts_rsrc_id id, void (*cb)(void *))
{
	int rsrc_id = TSRM_UNSHUFFLE_RSRC_ID(id);

	tsrm_mutex_lock(tsmm_mutex);

	if (tsrm_tls_table && resource_types_table) {
		for (int i = 0; i < tsrm_tls_table_size; i++) {
			tsrm_tls_entry *p = tsrm_tls_table[i];

			while (p) {
				if (p->count > rsrc_id && p->storage[rsrc_id]) {
					cb(p->storage[rsrc_id]);
				}
				p = p->next;
			}
		}
	}

	tsrm_mutex_unlock(tsmm_mutex);
}

/*
 * Utility Functions
 */

/* Obtain the current thread id */
TSRM_API THREAD_T tsrm_thread_id(void)
{/*{{{*/
#ifdef TSRM_WIN32
	return GetCurrentThreadId();
#else
	return pthread_self();
#endif
}/*}}}*/


/* Allocate a mutex */
TSRM_API MUTEX_T tsrm_mutex_alloc(void)
{/*{{{*/
	MUTEX_T mutexp;
#ifdef TSRM_WIN32
	mutexp = malloc(sizeof(CRITICAL_SECTION));
	InitializeCriticalSection(mutexp);
#else
	mutexp = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
	pthread_mutex_init(mutexp,NULL);
#endif
#ifdef THR_DEBUG
	printf("Mutex created thread: %d\n",mythreadid());
#endif
	return( mutexp );
}/*}}}*/


/* Free a mutex */
TSRM_API void tsrm_mutex_free(MUTEX_T mutexp)
{/*{{{*/
	if (mutexp) {
#ifdef TSRM_WIN32
		DeleteCriticalSection(mutexp);
		free(mutexp);
#else
		pthread_mutex_destroy(mutexp);
		free(mutexp);
#endif
	}
#ifdef THR_DEBUG
	printf("Mutex freed thread: %d\n",mythreadid());
#endif
}/*}}}*/


/*
  Lock a mutex.
  A return value of 0 indicates success
*/
TSRM_API int tsrm_mutex_lock(MUTEX_T mutexp)
{/*{{{*/
	TSRM_ERROR((TSRM_ERROR_LEVEL_INFO, "Mutex locked thread: %ld", tsrm_thread_id()));
#ifdef TSRM_WIN32
	EnterCriticalSection(mutexp);
	return 0;
#else
	return pthread_mutex_lock(mutexp);
#endif
}/*}}}*/


/*
  Unlock a mutex.
  A return value of 0 indicates success
*/
TSRM_API int tsrm_mutex_unlock(MUTEX_T mutexp)
{/*{{{*/
	TSRM_ERROR((TSRM_ERROR_LEVEL_INFO, "Mutex unlocked thread: %ld", tsrm_thread_id()));
#ifdef TSRM_WIN32
	LeaveCriticalSection(mutexp);
	return 0;
#else
	return pthread_mutex_unlock(mutexp);
#endif
}/*}}}*/

/*
  Changes the signal mask of the calling thread
*/
#ifdef HAVE_SIGPROCMASK
TSRM_API int tsrm_sigmask(int how, const sigset_t *set, sigset_t *oldset)
{/*{{{*/
	TSRM_ERROR((TSRM_ERROR_LEVEL_INFO, "Changed sigmask in thread: %ld", tsrm_thread_id()));

    return pthread_sigmask(how, set, oldset);
}/*}}}*/
#endif


TSRM_API void *tsrm_set_new_thread_begin_handler(tsrm_thread_begin_func_t new_thread_begin_handler)
{/*{{{*/
	void *retval = (void *) tsrm_new_thread_begin_handler;

	tsrm_new_thread_begin_handler = new_thread_begin_handler;
	return retval;
}/*}}}*/


TSRM_API void *tsrm_set_new_thread_end_handler(tsrm_thread_end_func_t new_thread_end_handler)
{/*{{{*/
	void *retval = (void *) tsrm_new_thread_end_handler;

	tsrm_new_thread_end_handler = new_thread_end_handler;
	return retval;
}/*}}}*/


TSRM_API void *tsrm_set_shutdown_handler(tsrm_shutdown_func_t shutdown_handler)
{/*{{{*/
	void *retval = (void *) tsrm_shutdown_handler;

	tsrm_shutdown_handler = shutdown_handler;
	return retval;
}/*}}}*/


/*
 * Debug support
 */

#ifdef TSRM_DEBUG
int tsrm_error(int level, const char *format, ...)
{/*{{{*/
	if (level<=tsrm_error_level) {
		va_list args;
		int size;

		fprintf(tsrm_error_file, "TSRM:  ");
		va_start(args, format);
		size = vfprintf(tsrm_error_file, format, args);
		va_end(args);
		fprintf(tsrm_error_file, "\n");
		fflush(tsrm_error_file);
		return size;
	} else {
		return 0;
	}
}/*}}}*/
#endif


void tsrm_error_set(int level, const char *debug_filename)
{/*{{{*/
	tsrm_error_level = level;

#ifdef TSRM_DEBUG
	if (tsrm_error_file!=stderr) { /* close files opened earlier */
		fclose(tsrm_error_file);
	}

	if (debug_filename) {
		tsrm_error_file = fopen(debug_filename, "w");
		if (!tsrm_error_file) {
			tsrm_error_file = stderr;
		}
	} else {
		tsrm_error_file = stderr;
	}
#endif
}/*}}}*/

TSRM_API void *tsrm_get_ls_cache(void)
{/*{{{*/
	return tsrm_tls_get();
}/*}}}*/

/* Returns offset of tsrm_ls_cache slot from Thread Control Block address */
TSRM_API size_t tsrm_get_ls_cache_tcb_offset(void)
{/*{{{*/
#if defined(TSRM_TLS_MODEL_USE_DEFAULT) && defined(__PIC__) && !defined(__PIE__)
	/* The compiler may use dynamic TLS. Do not force a static TLS relocation. */
	return 0;
#elif defined(__APPLE__) && defined(__x86_64__)
    // TODO: Implement support for fast JIT ZTS code ???
	return 0;
#elif defined(__x86_64__) && defined(__GNUC__) && !defined(__FreeBSD__) && \
	!defined(__NetBSD__) && !defined(__OpenBSD__) && !defined(__MUSL__) && \
	!defined(__HAIKU__) && !defined(__CYGWIN__)
	size_t ret;

	asm ("movq _tsrm_ls_cache@gottpoff(%%rip),%0"
          : "=r" (ret));
	return ret;
#elif defined(__i386__) && defined(__GNUC__) && !defined(__FreeBSD__) && \
	!defined(__NetBSD__) && !defined(__OpenBSD__) && !defined(__MUSL__) && \
	!defined(__HAIKU__) && !defined(__CYGWIN__)
	size_t ret;

	asm ("leal _tsrm_ls_cache@ntpoff,%0"
          : "=r" (ret));
	return ret;
#elif defined(__aarch64__)
	size_t ret;

# ifdef __APPLE__
	// Points to struct TLVDecriptor for _tsrm_ls_cache in macOS.
	asm("adrp %0, #__tsrm_ls_cache@TLVPPAGE\n\t"
	    "ldr %0, [%0, #__tsrm_ls_cache@TLVPPAGEOFF]"
	     : "=r" (ret));
# elif defined(TSRM_TLS_MODEL_DEFAULT)
	/* Surplus Static TLS space isn't guaranteed. */
	ret = 0;
# elif defined(TSRM_TLS_MODEL_INITIAL_EXEC)
	asm("adrp %0, :gottprel:_tsrm_ls_cache\n\t"
		"ldr %0, [%0, #:gottprel_lo12:_tsrm_ls_cache]"
		: "=r" (ret));
# elif defined(TSRM_TLS_MODEL_LOCAL_EXEC)
	asm("mov %0, xzr\n\t"
	    "add %0, %0, #:tprel_hi12:_tsrm_ls_cache, lsl #12\n\t"
	    "add %0, %0, #:tprel_lo12_nc:_tsrm_ls_cache"
	     : "=r" (ret));
# else
#  error "TSRM TLS model not set"
# endif
	return ret;
#else
	return 0;
#endif
}/*}}}*/

TSRM_API bool tsrm_is_main_thread(void)
{/*{{{*/
	return in_main_thread;
}/*}}}*/

TSRM_API bool tsrm_is_shutdown(void)
{/*{{{*/
	return is_thread_shutdown;
}/*}}}*/

TSRM_API const char *tsrm_api_name(void)
{/*{{{*/
#ifdef TSRM_WIN32
	return "Windows Threads";
#else
	return "POSIX Threads";
#endif
}/*}}}*/

TSRM_API bool tsrm_is_managed_thread(void)
{/*{{{*/
	return tsrm_tls_get() ? true : false;
}/*}}}*/

/* ====================================================================
 * Several TSRM contexts on one thread: tsrm_ctx_*
 *
 * All functions must be called from the thread that owns the contexts. Contexts are never
 * running concurrently; the owner switches between them explicitly.
 * ==================================================================== */

/* ---- locating and swapping the TLS segment ---- */

#ifdef __linux__
extern void *__tls_get_addr(void *);

typedef struct { size_t module; size_t offset; } tsrm_tls_index;

struct tsrm_seg_search {
	const void *marker;		/* address of a function inside this module */
	tsrm_tls_seg_info *out;
};

static int tsrm_seg_cb(struct dl_phdr_info *info, size_t size, void *data)
{
	struct tsrm_seg_search *s = data;
	uintptr_t m = (uintptr_t) s->marker;
	bool inside = false;

	for (int i = 0; i < info->dlpi_phnum; i++) {
		const ElfW(Phdr) *ph = &info->dlpi_phdr[i];
		if (ph->p_type == PT_LOAD) {
			uintptr_t lo = info->dlpi_addr + ph->p_vaddr;
			if (m >= lo && m < lo + ph->p_memsz) {
				inside = true;
			}
		}
	}
	if (!inside) {
		return 0;
	}
	for (int i = 0; i < info->dlpi_phnum; i++) {
		const ElfW(Phdr) *ph = &info->dlpi_phdr[i];
		if (ph->p_type == PT_TLS) {
			s->out->size = ph->p_memsz;
			s->out->filesz = ph->p_filesz;
			s->out->init_image = (const void *) (info->dlpi_addr + ph->p_vaddr);
			s->out->modid = info->dlpi_tls_modid;
			s->out->located = true;
		}
	}
	return 1;
}

/* Base address of the calling thread's block for the segment (dynamic TLS: via __tls_get_addr) */
static char *tsrm_seg_base(void)
{
	tsrm_tls_index ti = { tsrm_tls_seg.modid, 0 };
	return (char *) __tls_get_addr(&ti);
}
#endif /* __linux__ */

static void tsrm_tls_keep_add(const void *var, size_t len)
{
#ifdef __linux__
	char *base = tsrm_seg_base();
	if ((const char *) var >= base && (const char *) var + len <= base + tsrm_tls_seg.size
	 && tsrm_tls_keep_count < (int) (sizeof(tsrm_tls_keep_off) / sizeof(tsrm_tls_keep_off[0]))) {
		tsrm_tls_keep_off[tsrm_tls_keep_count] = (size_t) ((const char *) var - base);
		tsrm_tls_keep_len[tsrm_tls_keep_count] = len;
		tsrm_tls_keep_count++;
	}
#else
	(void) var; (void) len;
#endif
}

/* Locate the segment once. Needs the thread that is going to use contexts to be the caller, so that
 * the addresses of the "keep" variables are resolved against this thread's block. */
static bool tsrm_tls_seg_init(void)
{
#ifdef __linux__
	if (tsrm_tls_seg.located) {
		return true;
	}
	struct tsrm_seg_search s = { (const void *) &tsrm_tls_seg_init, &tsrm_tls_seg };
	if (!dl_iterate_phdr(tsrm_seg_cb, &s) || !tsrm_tls_seg.located || !tsrm_tls_seg.modid) {
		tsrm_tls_seg.located = false;
		return false;
	}
	tsrm_tls_keep_count = 0;
	/* Variables that describe the THREAD (which context is installed, who owns the process-wide
	 * resources) and must survive a switch. _tsrm_ls_cache is written explicitly after a switch. */
	tsrm_tls_keep_add(&tsrm_ctx_cur, sizeof(tsrm_ctx_cur));
	tsrm_tls_keep_add(&in_main_thread, sizeof(in_main_thread));
	tsrm_tls_keep_add(&is_thread_shutdown, sizeof(is_thread_shutdown));
	tsrm_tls_keep_add(&_tsrm_ls_cache, sizeof(_tsrm_ls_cache));
	return true;
#else
	return false;
#endif
}

#ifdef __linux__
/* The thread's live segment <- a stored image, keeping the thread-describing variables. */
static void tsrm_tls_seg_load(const char *image)
{
	char *base = tsrm_seg_base();
	char keep[sizeof(tsrm_tls_keep_off) / sizeof(tsrm_tls_keep_off[0])][sizeof(void *)];

	for (int i = 0; i < tsrm_tls_keep_count; i++) {
		memcpy(keep[i], base + tsrm_tls_keep_off[i], tsrm_tls_keep_len[i]);
	}
	memcpy(base, image, tsrm_tls_seg.size);
	for (int i = 0; i < tsrm_tls_keep_count; i++) {
		memcpy(base + tsrm_tls_keep_off[i], keep[i], tsrm_tls_keep_len[i]);
	}
}

/* A new thread starts with its TLS block initialised from the module's TLS template. A new context
 * starts the same way. */
static void tsrm_tls_seg_load_template(void)
{
	char *base = tsrm_seg_base();
	char keep[sizeof(tsrm_tls_keep_off) / sizeof(tsrm_tls_keep_off[0])][sizeof(void *)];

	for (int i = 0; i < tsrm_tls_keep_count; i++) {
		memcpy(keep[i], base + tsrm_tls_keep_off[i], tsrm_tls_keep_len[i]);
	}
	memcpy(base, tsrm_tls_seg.init_image, tsrm_tls_seg.filesz);
	memset(base + tsrm_tls_seg.filesz, 0, tsrm_tls_seg.size - tsrm_tls_seg.filesz);
	for (int i = 0; i < tsrm_tls_keep_count; i++) {
		memcpy(base + tsrm_tls_keep_off[i], keep[i], tsrm_tls_keep_len[i]);
	}
}
#endif

/* The live segment -> c's stored image. */
static void tsrm_tls_save(tsrm_ctx *c)
{
#ifdef __linux__
	memcpy(c->seg_image, tsrm_seg_base(), tsrm_tls_seg.size);
#else
	(void) c;
#endif
}

static void tsrm_tls_load(tsrm_ctx *c)
{
#ifdef __linux__
	tsrm_tls_seg_load(c->seg_image);
#else
	(void) c;
#endif
}

static void tsrm_tls_load_fresh(void)
{
#ifdef __linux__
	tsrm_tls_seg_load_template();
#endif
}

/* ---- context bookkeeping ---- */

static void tsrm_ctx_destroy(tsrm_ctx *c)
{
	free(c->seg_image);
	free(c);
}

static tsrm_ctx *tsrm_ctx_create_locked(tsrm_tls_entry *entry, bool adopted)
{
	tsrm_ctx *c = calloc(1, sizeof(*c));
	if (!c) {
		return NULL;
	}
	c->entry = entry;
	c->adopted = adopted;
	c->thread_id = tsrm_thread_id();
	c->seg_image = calloc(1, tsrm_tls_seg.size ? tsrm_tls_seg.size : 1);
	if (!c->seg_image) {
		free(c);
		return NULL;
	}
	c->next = tsrm_ctx_head;
	tsrm_ctx_head = c;
	return c;
}

static void tsrm_ctx_unlink_locked(tsrm_ctx *c)
{
	for (tsrm_ctx **pp = &tsrm_ctx_head; *pp; pp = &(*pp)->next) {
		if (*pp == c) {
			*pp = c->next;
			break;
		}
	}
}

/* The context for the entry this thread already owns. Needs tsmm_mutex. */
static tsrm_ctx *tsrm_ctx_adopt_current_locked(void)
{
	if (tsrm_ctx_cur) {
		return tsrm_ctx_cur;
	}
	tsrm_tls_entry *entry = tsrm_tls_get();
	if (!entry || !tsrm_tls_seg_init()) {
		return NULL;
	}
	tsrm_ctx *c = tsrm_ctx_create_locked(entry, true);
	tsrm_ctx_cur = c;
	return c;
}

static void tsrm_ctx_install(tsrm_ctx *to)
{
	set_thread_local_storage_resource_to(to->entry);
	tsrm_ctx_cur = to;
}

TSRM_API void *tsrm_ctx_current(void)
{/*{{{*/
	tsrm_ctx *c = tsrm_ctx_cur;

	if (!c) {
		tsrm_mutex_lock(tsmm_mutex);
		c = tsrm_ctx_adopt_current_locked();
		tsrm_mutex_unlock(tsmm_mutex);
	}
	return c;
}/*}}}*/

TSRM_API void *tsrm_ctx_new(void)
{/*{{{*/
	if (!tsrm_tls_get()) {
		/* The thread has no entry of its own yet; create it so there is something to switch back to. */
		(void) ts_resource(0);
	}

	tsrm_mutex_lock(tsmm_mutex);

	tsrm_ctx *cur = tsrm_ctx_adopt_current_locked();
	tsrm_ctx *c = NULL;

	if (cur) {
		c = tsrm_ctx_create_locked(NULL, false);
	}
	if (!c) {
		tsrm_mutex_unlock(tsmm_mutex);
		return NULL;
	}

	/* Run the constructors of every resource against a freshly initialised TLS segment, exactly like
	 * a new thread would. allocate_new_resource() installs the new entry (pthread key and cache). */
	tsrm_tls_save(cur);
	tsrm_tls_load_fresh();
	allocate_new_resource(&c->entry, c->thread_id);
	tsrm_tls_save(c);

	/* Go back to the caller's context. */
	tsrm_tls_load(cur);
	tsrm_ctx_install(cur);

	tsrm_ctx_owned_count++;
	tsrm_mutex_unlock(tsmm_mutex);
	return c;
}/*}}}*/

TSRM_API void tsrm_ctx_switch(void *ctx)
{/*{{{*/
	tsrm_ctx *to = (tsrm_ctx *) ctx;
	tsrm_ctx *from = (tsrm_ctx *) tsrm_ctx_current();

	TSRM_ASSERT(from != NULL && to != NULL);
	TSRM_ASSERT(to->entry != NULL);
	TSRM_ASSERT(to->thread_id == tsrm_thread_id());

	if (to == from) {
		return;
	}

	tsrm_tls_save(from);
	tsrm_tls_load(to);
	tsrm_ctx_install(to);
}/*}}}*/

/* Destroys a context created by tsrm_ctx_new(). The context must not be the current one.
 * The destructors run with the context installed, so every thread-local variable they see (the
 * memory manager heap above all) is the context's own. */
TSRM_API bool tsrm_ctx_free(void *ctx)
{/*{{{*/
	tsrm_ctx *c = (tsrm_ctx *) ctx;
	tsrm_ctx *cur = (tsrm_ctx *) tsrm_ctx_current();

	if (!c || !cur || c == cur) {
		return false;
	}
	TSRM_ASSERT(c->thread_id == tsrm_thread_id());

	tsrm_mutex_lock(tsmm_mutex);

	if (c->adopted) {
		/* Only the wrapper goes; the entry belongs to the thread. */
		tsrm_ctx_unlink_locked(c);
		tsrm_mutex_unlock(tsmm_mutex);
		tsrm_ctx_destroy(c);
		return true;
	}

	tsrm_tls_save(cur);
	tsrm_tls_load(c);
	tsrm_ctx_install(c);

	ts_free_resources(c->entry);
	free((char *) c->entry - tsrm_reserved_front);
	c->entry = NULL;

	tsrm_tls_load(cur);
	tsrm_ctx_install(cur);

	tsrm_ctx_unlink_locked(c);
	tsrm_ctx_owned_count--;
	tsrm_mutex_unlock(tsmm_mutex);

	tsrm_ctx_destroy(c);
	return true;
}/*}}}*/

TSRM_API void *tsrm_ctx_ls_cache(void *ctx)
{/*{{{*/
	return ctx ? ((tsrm_ctx *) ctx)->entry : NULL;
}/*}}}*/

/* Both ways of finding the current entry (the pthread key and _tsrm_ls_cache) must agree. */
TSRM_API bool tsrm_ctx_check_consistency(void)
{/*{{{*/
	return tsrm_tls_get() == TSRMLS_CACHE;
}/*}}}*/

/* Size of the TLS segment that is swapped, 0 if it could not be located. For tests and diagnostics. */
TSRM_API size_t tsrm_ctx_tls_segment_size(void)
{/*{{{*/
	return tsrm_tls_seg.located ? tsrm_tls_seg.size : 0;
}/*}}}*/

/* The thread's own entry is about to be freed (ts_free_thread). Needs tsmm_mutex. */
static void tsrm_ctx_forget_entry(tsrm_tls_entry *entry)
{/*{{{*/
	tsrm_ctx *c = tsrm_ctx_cur;

	if (c && c->adopted && c->entry == entry) {
		TSRM_ASSERT(tsrm_ctx_owned_count == 0 && "free all contexts before ts_free_thread()");
		tsrm_ctx_unlink_locked(c);
		tsrm_ctx_cur = NULL;
		tsrm_ctx_destroy(c);
	}
}/*}}}*/

/* tsrm_shutdown(): free the contexts this thread still owns, then the wrapper of its own entry. */
static void tsrm_ctx_shutdown_thread(void)
{/*{{{*/
	THREAD_T tid = tsrm_thread_id();
	tsrm_ctx *primary = NULL, *victim;

	tsrm_mutex_lock(tsmm_mutex);
	for (tsrm_ctx *c = tsrm_ctx_head; c; c = c->next) {
		if (c->adopted && c->thread_id == tid) {
			primary = c;
		}
	}
	tsrm_mutex_unlock(tsmm_mutex);

	if (!primary) {
		return;
	}
	if (tsrm_ctx_cur != primary) {
		tsrm_ctx_switch(primary);
	}

	for (;;) {
		victim = NULL;
		tsrm_mutex_lock(tsmm_mutex);
		for (tsrm_ctx *c = tsrm_ctx_head; c; c = c->next) {
			if (!c->adopted && c->thread_id == tid) {
				victim = c;
				break;
			}
		}
		tsrm_mutex_unlock(tsmm_mutex);
		if (!victim || !tsrm_ctx_free(victim)) {
			break;
		}
	}

	tsrm_mutex_lock(tsmm_mutex);
	tsrm_ctx_unlink_locked(primary);
	tsrm_ctx_cur = NULL;
	tsrm_mutex_unlock(tsmm_mutex);
	tsrm_ctx_destroy(primary);
}/*}}}*/

#endif /* ZTS */
