/*
   +----------------------------------------------------------------------+
   | Copyright © The PHP Group and Contributors.                          |
   +----------------------------------------------------------------------+
   | This source file is subject to the Modified BSD License that is      |
   | bundled with this package in the file LICENSE, and is available      |
   | through the World Wide Web at <https://www.php.net/license/>.        |
   |                                                                      |
   | SPDX-License-Identifier: BSD-3-Clause                                |
   +----------------------------------------------------------------------+
   | Authors: Dmitry Stogov <dmitry@php.net>                              |
   +----------------------------------------------------------------------+
*/

#include "php.h"
#include "php_network.h"
#ifdef PHP_COROUTINE
# include "coro/php_coro.h"
#endif

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <errno.h>
#ifndef _WIN32
# include <poll.h>
# include <time.h>
#endif

#ifndef MAXFQDNLEN
#define MAXFQDNLEN 255
#endif

#define FCGI_MAX_PARAMS_SIZE (1024u * 1024u)
#define FCGI_MAX_PARAMS_RECORDS 1024u
#define FCGI_MAX_PARAMS_COUNT 8192u
/* Bound adversarial bucket collisions independently of the per-request field count. */
#define FCGI_HASH_MAX_CHAIN_LENGTH 256u

#ifdef _WIN32

#include <windows.h>

struct sockaddr_un {
	short   sun_family;
	char    sun_path[MAXPATHLEN];
};

static HANDLE fcgi_accept_mutex = INVALID_HANDLE_VALUE;
static int is_impersonate = 0;

#define FCGI_LOCK(fd) \
	if (fcgi_accept_mutex != INVALID_HANDLE_VALUE) { \
		DWORD ret; \
		while ((ret = WaitForSingleObject(fcgi_accept_mutex, 1000)) == WAIT_TIMEOUT) { \
			if (in_shutdown) return -1; \
		} \
		if (ret == WAIT_FAILED) { \
			fprintf(stderr, "WaitForSingleObject() failed\n"); \
			return -1; \
		} \
	}

#define FCGI_UNLOCK(fd) \
	if (fcgi_accept_mutex != INVALID_HANDLE_VALUE) { \
		ReleaseMutex(fcgi_accept_mutex); \
	}

#else

# include <sys/types.h>
# include <sys/stat.h>
# include <unistd.h>
# include <fcntl.h>
# include <sys/socket.h>
# include <sys/un.h>
# include <netinet/in.h>
# include <netinet/tcp.h>
# include <arpa/inet.h>
# include <netdb.h>
# include <signal.h>

#ifndef INADDR_NONE
#define INADDR_NONE ((unsigned long) -1)
#endif

# ifndef HAVE_SOCKLEN_T
	typedef unsigned int socklen_t;
# endif

# ifdef USE_LOCKING
#  define FCGI_LOCK(fd)								\
	do {											\
		struct flock lock;							\
		lock.l_type = F_WRLCK;						\
		lock.l_start = 0;							\
		lock.l_whence = SEEK_SET;					\
		lock.l_len = 0;								\
		if (fcntl(fd, F_SETLKW, &lock) != -1) {		\
			break;									\
		} else if (errno != EINTR || in_shutdown) {	\
			return -1;								\
		}											\
	} while (1)

#  define FCGI_UNLOCK(fd)							\
	do {											\
		int orig_errno = errno;						\
		while (1) {									\
			struct flock lock;						\
			lock.l_type = F_UNLCK;					\
			lock.l_start = 0;						\
			lock.l_whence = SEEK_SET;				\
			lock.l_len = 0;							\
			if (fcntl(fd, F_SETLK, &lock) != -1) {	\
				break;								\
			} else if (errno != EINTR) {			\
				return -1;							\
			}										\
		}											\
		errno = orig_errno;							\
	} while (0)
# else
#  define FCGI_LOCK(fd)
#  define FCGI_UNLOCK(fd)
# endif

#endif

#include "fastcgi.h"

typedef struct _fcgi_header {
	unsigned char version;
	unsigned char type;
	unsigned char requestIdB1;
	unsigned char requestIdB0;
	unsigned char contentLengthB1;
	unsigned char contentLengthB0;
	unsigned char paddingLength;
	unsigned char reserved;
} fcgi_header;

typedef struct _fcgi_begin_request {
	unsigned char roleB1;
	unsigned char roleB0;
	unsigned char flags;
	unsigned char reserved[5];
} fcgi_begin_request;

typedef struct _fcgi_begin_request_rec {
	fcgi_header hdr;
	fcgi_begin_request body;
} fcgi_begin_request_rec;

typedef struct _fcgi_end_request {
	unsigned char appStatusB3;
	unsigned char appStatusB2;
	unsigned char appStatusB1;
	unsigned char appStatusB0;
	unsigned char protocolStatus;
	unsigned char reserved[3];
} fcgi_end_request;

typedef struct _fcgi_end_request_rec {
	fcgi_header hdr;
	fcgi_end_request body;
} fcgi_end_request_rec;

typedef struct _fcgi_hash_bucket {
	unsigned int              hash_value;
	unsigned int              var_len;
	char                     *var;
	unsigned int              val_len;
	char                     *val;
	struct _fcgi_hash_bucket *next;
	struct _fcgi_hash_bucket *list_next;
} fcgi_hash_bucket;

typedef struct _fcgi_hash_buckets {
	unsigned int	           idx;
	struct _fcgi_hash_buckets *next;
	struct _fcgi_hash_bucket   data[FCGI_HASH_TABLE_SIZE];
} fcgi_hash_buckets;

typedef struct _fcgi_data_seg {
	char                  *pos;
	char                  *end;
	struct _fcgi_data_seg *next;
	char                   data[1];
} fcgi_data_seg;

typedef struct _fcgi_hash {
	fcgi_hash_bucket  *hash_table[FCGI_HASH_TABLE_SIZE];
	fcgi_hash_bucket  *list;
	fcgi_hash_buckets *buckets;
	fcgi_data_seg     *data;
} fcgi_hash;

typedef struct _fcgi_req_hook 	fcgi_req_hook;

struct _fcgi_req_hook {
	void(*on_accept)(void);
	void(*on_read)(void);
	void(*on_close)(void);
	fcgi_request_hook on_accept_request;
	fcgi_request_hook on_read_request;
	fcgi_request_hook on_close_request;
	void *arg;
};

typedef union _sa_t {
	struct sockaddr     sa;
	struct sockaddr_un  sa_unix;
	struct sockaddr_in  sa_inet;
	struct sockaddr_in6 sa_inet6;
} sa_t;

struct _fcgi_request {
	int            listen_socket;
	int            tcp;
	int            fd;
	sa_t           client_sa;
	char           client_ip[INET6_ADDRSTRLEN];
	int            logging_started;
	int            id;
	int            keep;
#ifdef TCP_NODELAY
	int            nodelay;
#endif
	int            ended;
	int            in_len;
	int            in_pad;
#ifndef _WIN32
	int64_t        read_deadline_ms;
#endif

	fcgi_header   *out_hdr;

	unsigned char *out_pos;
	unsigned char  out_buf[1024*8];
	unsigned char  reserved[sizeof(fcgi_end_request_rec)];

	fcgi_req_hook  hook;

	int            has_env;
	fcgi_hash      env;
};

struct _fcgi_transport {
	int fd;
	int listen_socket;
	sa_t client_sa;
};

/* maybe it's better to use weak name instead */
#ifndef HAVE_ATTRIBUTE_WEAK
static fcgi_logger fcgi_log;
#endif

static HashTable fcgi_mgmt_vars;

static int is_initialized = 0;
static int is_fastcgi = 0;
#ifdef PHP_COROUTINE
static volatile sig_atomic_t in_shutdown = 0;
#else
static int in_shutdown = 0;
#endif
static sa_t *allowed_clients = NULL;

#ifdef PHP_FCGI_TEST_ALLOCATOR
static int fcgi_test_hash_alloc_fail_after = -1;
static int fcgi_test_accept_error_once;
static int fcgi_test_recv_error_call;
static int fcgi_test_recv_error_once;
static int fcgi_test_recv_call_count;

void fcgi_test_set_accept_error_once(int error)
{
	fcgi_test_accept_error_once = error;
}

void fcgi_test_set_recv_error_once(int call_index, int error)
{
	fcgi_test_recv_error_call = call_index;
	fcgi_test_recv_error_once = error;
	fcgi_test_recv_call_count = 0;
}

void fcgi_test_fail_hash_alloc_after(int allocations)
{
	fcgi_test_hash_alloc_fail_after = allocations;
}
#endif

static void *fcgi_hash_malloc(size_t size)
{
#ifdef PHP_FCGI_TEST_ALLOCATOR
	if (fcgi_test_hash_alloc_fail_after == 0) {
		fcgi_test_hash_alloc_fail_after = -1;
		return NULL;
	}
	if (fcgi_test_hash_alloc_fail_after > 0) {
		fcgi_test_hash_alloc_fail_after--;
	}
#endif
	return malloc(size);
}

/* hash table */
static zend_result fcgi_hash_init(fcgi_hash *h)
{
	fcgi_hash_buckets *buckets;
	fcgi_data_seg *data;

	memset(h, 0, sizeof(*h));
	buckets = fcgi_hash_malloc(sizeof(fcgi_hash_buckets));
	if (!buckets) {
		return FAILURE;
	}
	data = fcgi_hash_malloc(sizeof(fcgi_data_seg) - 1 + FCGI_HASH_SEG_SIZE);
	if (!data) {
		free(buckets);
		return FAILURE;
	}

	buckets->idx = 0;
	buckets->next = NULL;
	h->buckets = buckets;
	data->pos = data->data;
	data->end = data->pos + FCGI_HASH_SEG_SIZE;
	data->next = NULL;
	h->data = data;
	return SUCCESS;
}

static void fcgi_hash_destroy(fcgi_hash *h)
{
	fcgi_hash_buckets *b;
	fcgi_data_seg *p;

	b = h->buckets;
	while (b) {
		fcgi_hash_buckets *q = b;
		b = b->next;
		free(q);
	}
	p = h->data;
	while (p) {
		fcgi_data_seg *q = p;
		p = p->next;
		free(q);
	}
}

static void fcgi_hash_clean(fcgi_hash *h)
{
	memset(h->hash_table, 0, sizeof(h->hash_table));
	h->list = NULL;
	/* delete all bucket blocks except the first one */
	while (h->buckets->next) {
		fcgi_hash_buckets *q = h->buckets;

		h->buckets = h->buckets->next;
		free(q);
	}
	h->buckets->idx = 0;
	/* delete all data segments except the first one */
	while (h->data->next) {
		fcgi_data_seg *q = h->data;

		h->data = h->data->next;
		free(q);
	}
	h->data->pos = h->data->data;
}

static void fcgi_hash_rollback_data(fcgi_hash *h, fcgi_data_seg *old_data, char *old_pos)
{
	while (h->data != old_data) {
		fcgi_data_seg *segment = h->data;
		h->data = segment->next;
		free(segment);
	}
	old_data->pos = old_pos;
}

static inline char* fcgi_hash_strndup(fcgi_hash *h, char *str, unsigned int str_len)
{
	char *ret;

	if (UNEXPECTED(h->data->pos + str_len + 1 >= h->data->end)) {
		unsigned int seg_size = (str_len + 1 > FCGI_HASH_SEG_SIZE) ? str_len + 1 : FCGI_HASH_SEG_SIZE;
		fcgi_data_seg *p = fcgi_hash_malloc(sizeof(fcgi_data_seg) - 1 + seg_size);

		if (!p) {
			return NULL;
		}
		p->pos = p->data;
		p->end = p->pos + seg_size;
		p->next = h->data;
		h->data = p;
	}
	ret = h->data->pos;
	memcpy(ret, str, str_len);
	ret[str_len] = 0;
	h->data->pos += str_len + 1;
	return ret;
}

static char* fcgi_hash_set(fcgi_hash *h, unsigned int hash_value, char *var, unsigned int var_len, char *val, unsigned int val_len)
{
	unsigned int idx = hash_value & FCGI_HASH_TABLE_MASK;
	fcgi_hash_bucket *p = h->hash_table[idx];
	unsigned int chain_length = 0;
	fcgi_data_seg *old_data;
	char *old_pos;
	char *new_var;
	char *new_val;

	while (UNEXPECTED(p != NULL)) {
		if (UNEXPECTED(chain_length >= FCGI_HASH_MAX_CHAIN_LENGTH)) {
			return NULL;
		}
		chain_length++;
		if (UNEXPECTED(p->hash_value == hash_value) &&
		    p->var_len == var_len &&
		    memcmp(p->var, var, var_len) == 0) {
			old_data = h->data;
			old_pos = old_data->pos;
			new_val = fcgi_hash_strndup(h, val, val_len);
			if (!new_val) {
				fcgi_hash_rollback_data(h, old_data, old_pos);
				return NULL;
			}
			p->val_len = val_len;
			p->val = new_val;
			return p->val;
		}
		p = p->next;
	}
	if (UNEXPECTED(chain_length >= FCGI_HASH_MAX_CHAIN_LENGTH)) {
		return NULL;
	}

	fcgi_hash_buckets *new_buckets = NULL;
	if (UNEXPECTED(h->buckets->idx >= FCGI_HASH_TABLE_SIZE)) {
		new_buckets = fcgi_hash_malloc(sizeof(fcgi_hash_buckets));
		if (!new_buckets) {
			return NULL;
		}
		new_buckets->idx = 0;
		new_buckets->next = h->buckets;
	}

	old_data = h->data;
	old_pos = old_data->pos;
	new_var = fcgi_hash_strndup(h, var, var_len);
	if (!new_var) {
		fcgi_hash_rollback_data(h, old_data, old_pos);
		free(new_buckets);
		return NULL;
	}
	new_val = fcgi_hash_strndup(h, val, val_len);
	if (!new_val) {
		fcgi_hash_rollback_data(h, old_data, old_pos);
		free(new_buckets);
		return NULL;
	}
	if (new_buckets) {
		h->buckets = new_buckets;
	}

	p = h->buckets->data + h->buckets->idx;
	h->buckets->idx++;
	p->next = h->hash_table[idx];
	h->hash_table[idx] = p;
	p->list_next = h->list;
	h->list = p;
	p->hash_value = hash_value;
	p->var_len = var_len;
	p->var = new_var;
	p->val_len = val_len;
	p->val = new_val;
	return p->val;
}

static void fcgi_hash_del(fcgi_hash *h, unsigned int hash_value, char *var, unsigned int var_len)
{
	unsigned int      idx = hash_value & FCGI_HASH_TABLE_MASK;
	fcgi_hash_bucket **p = &h->hash_table[idx];

	while (*p != NULL) {
		if ((*p)->hash_value == hash_value &&
		    (*p)->var_len == var_len &&
		    memcmp((*p)->var, var, var_len) == 0) {

		    (*p)->val = NULL; /* NULL value means deleted */
		    (*p)->val_len = 0;
			*p = (*p)->next;
		    return;
		}
		p = &(*p)->next;
	}
}

static char *fcgi_hash_get(fcgi_hash *h, unsigned int hash_value, char *var, unsigned int var_len, unsigned int *val_len)
{
	unsigned int      idx = hash_value & FCGI_HASH_TABLE_MASK;
	fcgi_hash_bucket *p = h->hash_table[idx];

	while (p != NULL) {
		if (p->hash_value == hash_value &&
		    p->var_len == var_len &&
		    memcmp(p->var, var, var_len) == 0) {
		    *val_len = p->val_len;
		    return p->val;
		}
		p = p->next;
	}
	return NULL;
}

static void fcgi_hash_apply(fcgi_hash *h, fcgi_apply_func func, void *arg)
{
	fcgi_hash_bucket *p	= h->list;

	while (p) {
		if (EXPECTED(p->val != NULL)) {
			func(p->var, p->var_len, p->val, p->val_len, arg);
		}
		p = p->list_next;
	}
}

#ifdef _WIN32

static DWORD WINAPI fcgi_shutdown_thread(LPVOID arg)
{
	HANDLE shutdown_event = (HANDLE) arg;
	WaitForSingleObject(shutdown_event, INFINITE);
	in_shutdown = 1;
	return 0;
}

#else

static void fcgi_signal_handler(int signo)
{
	if (signo == SIGUSR1 || signo == SIGTERM) {
		in_shutdown = 1;
	}
}

static void fcgi_setup_signals(void)
{
	struct sigaction new_sa, old_sa;

	sigemptyset(&new_sa.sa_mask);
	new_sa.sa_flags = 0;
	new_sa.sa_handler = fcgi_signal_handler;
	sigaction(SIGUSR1, &new_sa, NULL);
	sigaction(SIGTERM, &new_sa, NULL);
	sigaction(SIGPIPE, NULL, &old_sa);
	if (old_sa.sa_handler == SIG_DFL) {
		sigaction(SIGPIPE, &new_sa, NULL);
	}
}
#endif

void fcgi_set_in_shutdown(int new_value)
{
	in_shutdown = new_value;
}

int fcgi_in_shutdown(void)
{
	return in_shutdown;
}

void fcgi_terminate(void)
{
	in_shutdown = 1;
}

void fcgi_request_set_keep(fcgi_request *req, int new_value)
{
	req->keep = new_value;
}

#ifndef HAVE_ATTRIBUTE_WEAK
void fcgi_set_logger(fcgi_logger lg) {
	fcgi_log = lg;
}
#else
void __attribute__((weak)) fcgi_log(int type, const char *format, ...) {
	va_list ap;

	va_start(ap, format);
	vfprintf(stderr, format, ap);
	va_end(ap);
}
#endif

int fcgi_init(void)
{
	if (!is_initialized) {
#ifndef _WIN32
		sa_t sa;
		socklen_t len = sizeof(sa);
#endif
		zend_hash_init(&fcgi_mgmt_vars, 8, NULL, fcgi_free_mgmt_var_cb, 1);
		fcgi_set_mgmt_var("FCGI_MPXS_CONNS", sizeof("FCGI_MPXS_CONNS")-1, "0", sizeof("0")-1);

		is_initialized = 1;
#ifdef _WIN32
# if 0
		/* TODO: Support for TCP sockets */
		WSADATA wsaData;

		if (WSAStartup(MAKEWORD(2,0), &wsaData)) {
			fprintf(stderr, "Error starting Windows Sockets.  Error: %d", WSAGetLastError());
			return 0;
		}
# endif
		if ((GetStdHandle(STD_OUTPUT_HANDLE) == INVALID_HANDLE_VALUE) &&
		    (GetStdHandle(STD_ERROR_HANDLE)  == INVALID_HANDLE_VALUE) &&
		    (GetStdHandle(STD_INPUT_HANDLE)  != INVALID_HANDLE_VALUE)) {
			char *str;
			DWORD pipe_mode = PIPE_READMODE_BYTE | PIPE_WAIT;
			HANDLE pipe = GetStdHandle(STD_INPUT_HANDLE);

			SetNamedPipeHandleState(pipe, &pipe_mode, NULL, NULL);

			str = getenv("_FCGI_SHUTDOWN_EVENT_");
			if (str != NULL) {
				zend_long ev = ZEND_ATOL(str);
				HANDLE shutdown_event = (HANDLE) ev;
				if (!CreateThread(NULL, 0, fcgi_shutdown_thread,
				                  shutdown_event, 0, NULL)) {
					return -1;
				}
			}
			str = getenv("_FCGI_MUTEX_");
			if (str != NULL) {
				fcgi_accept_mutex = (HANDLE) ZEND_ATOL(str);
			}
			return is_fastcgi = 1;
		} else {
			return is_fastcgi = 0;
		}
#else
		errno = 0;
		if (getpeername(0, (struct sockaddr *)&sa, &len) != 0 && errno == ENOTCONN) {
			fcgi_setup_signals();
			return is_fastcgi = 1;
		} else {
			return is_fastcgi = 0;
		}
#endif
	}
	return is_fastcgi;
}


int fcgi_is_fastcgi(void)
{
	if (!is_initialized) {
		return fcgi_init();
	} else {
		return is_fastcgi;
	}
}

void fcgi_shutdown(void)
{
	if (is_initialized) {
		zend_hash_destroy(&fcgi_mgmt_vars);
	}
	is_fastcgi = 0;
	if (allowed_clients) {
		free(allowed_clients);
	}
}

#ifdef _WIN32
/* Do some black magic with the NT security API.
 * We prepare a DACL (Discretionary Access Control List) so that
 * we, the creator, are allowed all access, while "Everyone Else"
 * is only allowed to read and write to the pipe.
 * This avoids security issues on shared hosts where a luser messes
 * with the lower-level pipe settings and screws up the FastCGI service.
 */
static PACL prepare_named_pipe_acl(PSECURITY_DESCRIPTOR sd, LPSECURITY_ATTRIBUTES sa)
{
	DWORD req_acl_size;
	char everyone_buf[32], owner_buf[32];
	PSID sid_everyone, sid_owner;
	SID_IDENTIFIER_AUTHORITY
		siaWorld = SECURITY_WORLD_SID_AUTHORITY,
		siaCreator = SECURITY_CREATOR_SID_AUTHORITY;
	PACL acl;

	sid_everyone = (PSID)&everyone_buf;
	sid_owner = (PSID)&owner_buf;

	req_acl_size = sizeof(ACL) +
		(2 * ((sizeof(ACCESS_ALLOWED_ACE) - sizeof(DWORD)) + GetSidLengthRequired(1)));

	acl = malloc(req_acl_size);

	if (acl == NULL) {
		return NULL;
	}

	if (!InitializeSid(sid_everyone, &siaWorld, 1)) {
		goto out_fail;
	}
	*GetSidSubAuthority(sid_everyone, 0) = SECURITY_WORLD_RID;

	if (!InitializeSid(sid_owner, &siaCreator, 1)) {
		goto out_fail;
	}
	*GetSidSubAuthority(sid_owner, 0) = SECURITY_CREATOR_OWNER_RID;

	if (!InitializeAcl(acl, req_acl_size, ACL_REVISION)) {
		goto out_fail;
	}

	if (!AddAccessAllowedAce(acl, ACL_REVISION, FILE_GENERIC_READ | FILE_GENERIC_WRITE, sid_everyone)) {
		goto out_fail;
	}

	if (!AddAccessAllowedAce(acl, ACL_REVISION, FILE_ALL_ACCESS, sid_owner)) {
		goto out_fail;
	}

	if (!InitializeSecurityDescriptor(sd, SECURITY_DESCRIPTOR_REVISION)) {
		goto out_fail;
	}

	if (!SetSecurityDescriptorDacl(sd, TRUE, acl, FALSE)) {
		goto out_fail;
	}

	sa->lpSecurityDescriptor = sd;

	return acl;

out_fail:
	free(acl);
	return NULL;
}
#endif

static int is_port_number(const char *bindpath)
{
	while (*bindpath) {
		if (*bindpath < '0' || *bindpath > '9') {
			return 0;
		}
		bindpath++;
	}
	return 1;
}

int fcgi_listen(const char *path, int backlog)
{
	const char *s;
	int       tcp = 0;
	char      host[MAXPATHLEN];
	short     port = 0;
	int       listen_socket;
	sa_t      sa;
	socklen_t sock_len;
#ifdef SO_REUSEADDR
# ifdef _WIN32
	BOOL reuse = 1;
# else
	int reuse = 1;
# endif
#endif

	if ((s = strchr(path, ':'))) {
		port = atoi(s+1);
		if (port != 0 && (s-path) < MAXPATHLEN) {
			strncpy(host, path, s-path);
			host[s-path] = '\0';
			tcp = 1;
		}
	} else if (is_port_number(path)) {
		port = atoi(path);
		if (port != 0) {
			host[0] = '\0';
			tcp = 1;
		}
	}

	/* Prepare socket address */
	if (tcp) {
		memset(&sa.sa_inet, 0, sizeof(sa.sa_inet));
		sa.sa_inet.sin_family = AF_INET;
		sa.sa_inet.sin_port = htons(port);
		sock_len = sizeof(sa.sa_inet);

		if (!*host || !strncmp(host, "*", sizeof("*")-1)) {
			sa.sa_inet.sin_addr.s_addr = htonl(INADDR_ANY);
		} else {
			if (!inet_pton(AF_INET, host, &sa.sa_inet.sin_addr)) {
				struct hostent *hep;

				if(strlen(host) > MAXFQDNLEN) {
					hep = NULL;
				} else {
					hep = php_network_gethostbyname(host);
				}
				if (!hep || hep->h_addrtype != AF_INET || !hep->h_addr_list[0]) {
					fcgi_log(FCGI_ERROR, "Cannot resolve host name '%s'!\n", host);
					return -1;
				} else if (hep->h_addr_list[1]) {
					fcgi_log(FCGI_ERROR, "Host '%s' has multiple addresses. You must choose one explicitly!\n", host);
					return -1;
				}
				sa.sa_inet.sin_addr.s_addr = ((struct in_addr*)hep->h_addr_list[0])->s_addr;
			}
		}
	} else {
#ifdef _WIN32
		SECURITY_DESCRIPTOR  sd;
		SECURITY_ATTRIBUTES  saw;
		PACL                 acl;
		HANDLE namedPipe;

		memset(&sa, 0, sizeof(saw));
		saw.nLength = sizeof(saw);
		saw.bInheritHandle = FALSE;
		acl = prepare_named_pipe_acl(&sd, &saw);

		namedPipe = CreateNamedPipe(path,
			PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
			PIPE_TYPE_BYTE | PIPE_WAIT | PIPE_READMODE_BYTE,
			PIPE_UNLIMITED_INSTANCES,
			8192, 8192, 0, &saw);
		if (namedPipe == INVALID_HANDLE_VALUE) {
			return -1;
		}
		listen_socket = _open_osfhandle((intptr_t)namedPipe, 0);
		if (!is_initialized) {
			fcgi_init();
		}
		is_fastcgi = 1;
		return listen_socket;

#else
		size_t path_len = strlen(path);

		if (path_len >= sizeof(sa.sa_unix.sun_path)) {
			fcgi_log(FCGI_ERROR, "Listening socket's path name is too long.\n");
			return -1;
		}

		memset(&sa.sa_unix, 0, sizeof(sa.sa_unix));
		sa.sa_unix.sun_family = AF_UNIX;
		memcpy(sa.sa_unix.sun_path, path, path_len + 1);
		sock_len = offsetof(struct sockaddr_un, sun_path) + path_len;
#ifdef HAVE_STRUCT_SOCKADDR_UN_SUN_LEN
		sa.sa_unix.sun_len = sock_len;
#endif
		unlink(path);
#endif
	}

	/* Create, bind socket and start listen on it */
	if ((listen_socket = socket(sa.sa.sa_family, SOCK_STREAM, 0)) < 0 ||
#ifdef SO_REUSEADDR
	    setsockopt(listen_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) < 0 ||
#endif
	    bind(listen_socket, (struct sockaddr *) &sa, sock_len) < 0 ||
	    listen(listen_socket, backlog) < 0) {
		close(listen_socket);
		fcgi_log(FCGI_ERROR, "Cannot bind/listen socket - [%d] %s.\n",errno, strerror(errno));
		return -1;
	}

	if (!tcp) {
		chmod(path, 0777);
	} else {
		char *ip = getenv("FCGI_WEB_SERVER_ADDRS");
		char *cur, *end;
		int n;

		if (ip) {
			ip = strdup(ip);
			cur = ip;
			n = 0;
			while (*cur) {
				if (*cur == ',') n++;
				cur++;
			}
			allowed_clients = malloc(sizeof(sa_t) * (n+2));
			n = 0;
			cur = ip;
			while (cur) {
				end = strchr(cur, ',');
				if (end) {
					*end = 0;
					end++;
				}
				if (inet_pton(AF_INET, cur, &allowed_clients[n].sa_inet.sin_addr)>0) {
					allowed_clients[n].sa.sa_family = AF_INET;
					n++;
#ifdef HAVE_IPV6
				} else if (inet_pton(AF_INET6, cur, &allowed_clients[n].sa_inet6.sin6_addr)>0) {
					allowed_clients[n].sa.sa_family = AF_INET6;
					n++;
#endif
				} else {
					fcgi_log(FCGI_ERROR, "Wrong IP address '%s' in listen.allowed_clients", cur);
				}
				cur = end;
			}
			allowed_clients[n].sa.sa_family = 0;
			free(ip);
			if (!n) {
				fcgi_log(FCGI_ERROR, "There are no allowed addresses");
				/* don't clear allowed_clients as it will create an "open for all" security issue */
			}
		}
	}

	if (!is_initialized) {
		fcgi_init();
	}
	is_fastcgi = 1;

#ifdef _WIN32
	if (tcp) {
		listen_socket = _open_osfhandle((intptr_t)listen_socket, 0);
	}
#else
	fcgi_setup_signals();
#endif
	return listen_socket;
}

void fcgi_set_allowed_clients(char *ip)
{
	char *cur, *end;
	int n;

	if (ip) {
		ip = strdup(ip);
		cur = ip;
		n = 0;
		while (*cur) {
			if (*cur == ',') n++;
			cur++;
		}
		if (allowed_clients) free(allowed_clients);
		allowed_clients = malloc(sizeof(sa_t) * (n+2));
		n = 0;
		cur = ip;
		while (cur) {
			end = strchr(cur, ',');
			if (end) {
				*end = 0;
				end++;
			}
			if (inet_pton(AF_INET, cur, &allowed_clients[n].sa_inet.sin_addr)>0) {
				allowed_clients[n].sa.sa_family = AF_INET;
				n++;
#ifdef HAVE_IPV6
			} else if (inet_pton(AF_INET6, cur, &allowed_clients[n].sa_inet6.sin6_addr)>0) {
				allowed_clients[n].sa.sa_family = AF_INET6;
				n++;
#endif
			} else {
				fcgi_log(FCGI_ERROR, "Wrong IP address '%s' in listen.allowed_clients", cur);
			}
			cur = end;
		}
		allowed_clients[n].sa.sa_family = 0;
		free(ip);
		if (!n) {
			fcgi_log(FCGI_ERROR, "There are no allowed addresses");
			/* don't clear allowed_clients as it will create an "open for all" security issue */
		}
	}
}

static void fcgi_hook_dummy(void) {
	return;
}

static fcgi_request *fcgi_init_request_internal(
	int listen_socket,
	void(*on_accept)(void), void(*on_read)(void), void(*on_close)(void),
	fcgi_request_hook on_accept_request, fcgi_request_hook on_read_request, fcgi_request_hook on_close_request,
	void *hook_arg)
{
	fcgi_request *req = calloc(1, sizeof(fcgi_request));
	if (!req) {
		return NULL;
	}
	req->listen_socket = listen_socket;
	req->fd = -1;
	req->id = -1;

	/*
	req->in_len = 0;
	req->in_pad = 0;

	req->out_hdr = NULL;

#ifdef TCP_NODELAY
	req->nodelay = 0;
#endif

	req->env = NULL;
	req->has_env = 0;

	*/
	req->out_pos = req->out_buf;
	req->hook.on_accept = on_accept ? on_accept : fcgi_hook_dummy;
	req->hook.on_read = on_read ? on_read : fcgi_hook_dummy;
	req->hook.on_close = on_close ? on_close : fcgi_hook_dummy;
	req->hook.on_accept_request = on_accept_request;
	req->hook.on_read_request = on_read_request;
	req->hook.on_close_request = on_close_request;
	req->hook.arg = hook_arg;

#ifdef _WIN32
	req->tcp = !GetNamedPipeInfo((HANDLE)_get_osfhandle(req->listen_socket), NULL, NULL, NULL, NULL);
#endif

	if (UNEXPECTED(fcgi_hash_init(&req->env) == FAILURE)) {
		free(req);
		return NULL;
	}

	return req;
}

fcgi_request *fcgi_init_request(int listen_socket, void(*on_accept)(void), void(*on_read)(void), void(*on_close)(void))
{
	return fcgi_init_request_internal(listen_socket, on_accept, on_read, on_close, NULL, NULL, NULL, NULL);
}

fcgi_request *fcgi_init_request_ex(
	int listen_socket, fcgi_request_hook on_accept, fcgi_request_hook on_read, fcgi_request_hook on_close, void *hook_arg)
{
	return fcgi_init_request_internal(listen_socket, NULL, NULL, NULL, on_accept, on_read, on_close, hook_arg);
}

static void fcgi_call_on_accept(fcgi_request *req)
{
	if (req->hook.on_accept_request) {
		req->hook.on_accept_request(req, req->hook.arg);
	} else {
		req->hook.on_accept();
	}
}

static void fcgi_call_on_read(fcgi_request *req)
{
	if (req->hook.on_read_request) {
		req->hook.on_read_request(req, req->hook.arg);
	} else {
		req->hook.on_read();
	}
}

static void fcgi_call_on_close(fcgi_request *req)
{
	if (req->hook.on_close_request) {
		req->hook.on_close_request(req, req->hook.arg);
	} else {
		req->hook.on_close();
	}
}

void fcgi_destroy_request(fcgi_request *req) {
	fcgi_hash_destroy(&req->env);
	free(req);
}

static inline ssize_t safe_write(fcgi_request *req, const void *buf, size_t count)
{
	int    ret;
	size_t n = 0;

	do {
#ifdef _WIN32
		size_t tmp;
#endif
		errno = 0;
#ifdef _WIN32
		tmp = count - n;

		if (!req->tcp) {
			unsigned int out_len = tmp > UINT_MAX ? UINT_MAX : (unsigned int)tmp;

			ret = write(req->fd, ((char*)buf)+n, out_len);
		} else {
			int out_len = tmp > INT_MAX ? INT_MAX : (int)tmp;

			ret = send(req->fd, ((char*)buf)+n, out_len, 0);
			if (ret <= 0) {
				errno = WSAGetLastError();
			}
		}
#else
		ret = write(req->fd, ((char*)buf)+n, count-n);
#endif
		if (ret > 0) {
			n += ret;
		} else if (ret <= 0 && errno != 0 && errno != EINTR) {
			return ret;
		}
	} while (n != count);
	return n;
}

#ifndef _WIN32
static int64_t fcgi_monotonic_ms(void)
{
	struct timespec now;

	if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
		return -1;
	}
	return (int64_t) now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static ssize_t fcgi_safe_read_with_deadline(fcgi_request *req, void *buf, size_t count)
{
	for (;;) {
		int64_t now = fcgi_monotonic_ms();
		int64_t remaining;
		struct pollfd waitfd;
		int ready;
		ssize_t received;

		if (now < 0) {
			return -1;
		}
		remaining = req->read_deadline_ms - now;
		if (remaining <= 0) {
			errno = ETIMEDOUT;
			return -1;
		}

		waitfd.fd = req->fd;
		waitfd.events = POLLIN;
		waitfd.revents = 0;
		ready = poll(&waitfd, 1, remaining > INT_MAX ? INT_MAX : (int) remaining);
		if (ready == 0) {
			errno = ETIMEDOUT;
			return -1;
		}
		if (ready < 0) {
			if (errno == EINTR) {
				continue;
			}
			return -1;
		}

		now = fcgi_monotonic_ms();
		if (now < 0) {
			return -1;
		}
		if (now >= req->read_deadline_ms) {
			errno = ETIMEDOUT;
			return -1;
		}

		received = recv(req->fd, buf, count, MSG_DONTWAIT);
		if (received < 0 && (errno == EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
			|| errno == EWOULDBLOCK
#endif
			)) {
			continue;
		}
		if (received < 0 && errno == EINTR) {
			continue;
		}
		return received;
	}
}
#endif

#if defined(PHP_COROUTINE) && !defined(_WIN32)
static ssize_t fcgi_safe_read_interruptible(fcgi_request *req, void *buf, size_t count)
{
	size_t received_total = 0;

	while (received_total < count) {
		if (php_coro_io_cancel_pending()) {
			errno = ECANCELED;
			return -1;
		}
		int ready = php_coro_wait_fd(req->fd, PHP_POLL_READ, 20);
		if (ready == PHP_CORO_TIMEOUT) {
			continue;
		}
		if (ready == PHP_CORO_CANCEL) {
			errno = EBADF;
			return -1;
		}
		if (ready != PHP_CORO_READY) {
			errno = EIO;
			return -1;
		}
		ssize_t received = recv(req->fd, (char *) buf + received_total,
			count - received_total, MSG_DONTWAIT);
		if (received > 0) {
			received_total += (size_t) received;
		} else if (received == 0) {
			return (ssize_t) received_total;
		} else if (errno != EINTR && errno != EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
			&& errno != EWOULDBLOCK
#endif
			) {
			return -1;
		}
	}
	return (ssize_t) received_total;
}
#endif

static inline ssize_t safe_read(fcgi_request *req, void *buf, size_t count)
{
	ssize_t ret;
	size_t n = 0;

	if (count == 0) {
		return 0;
	}
#if defined(PHP_COROUTINE) && !defined(_WIN32)
	if (req->read_deadline_ms <= 0 && php_coro_io_cancel_callback_enabled()) {
		return fcgi_safe_read_interruptible(req, buf, count);
	}
#endif

	do {
#ifdef _WIN32
		size_t tmp;
#endif
		errno = 0;
#ifdef _WIN32
		tmp = count - n;

		if (!req->tcp) {
			unsigned int in_len = tmp > INT_MAX ? INT_MAX : (unsigned int)tmp;

			ret = _read(req->fd, ((char*)buf)+n, in_len);
		} else {
			int in_len = tmp > INT_MAX ? INT_MAX : (int)tmp;

			ret = recv(req->fd, ((char*)buf)+n, in_len, 0);
			if (ret <= 0) {
				errno = WSAGetLastError();
			}
		}
#else
		if (req->read_deadline_ms > 0) {
			ret = fcgi_safe_read_with_deadline(req, ((char*)buf)+n, count-n);
		} else {
			ret = read(req->fd, ((char*)buf)+n, count-n);
		}
#endif
		if (ret > 0) {
			n += ret;
		} else if (ret == 0 && errno == 0) {
			return n;
		} else if (ret <= 0 && errno != 0 && errno != EINTR) {
			return ret;
		}
	} while (n != count);
	return n;
}

static inline int fcgi_make_header(fcgi_header *hdr, fcgi_request_type type, int req_id, int len)
{
	int pad = ((len + 7) & ~7) - len;

	hdr->contentLengthB0 = (unsigned char)(len & 0xff);
	hdr->contentLengthB1 = (unsigned char)((len >> 8) & 0xff);
	hdr->paddingLength = (unsigned char)pad;
	hdr->requestIdB0 = (unsigned char)(req_id & 0xff);
	hdr->requestIdB1 = (unsigned char)((req_id >> 8) & 0xff);
	hdr->reserved = 0;
	hdr->type = type;
	hdr->version = FCGI_VERSION_1;
	if (pad) {
		memset(((unsigned char*)hdr) + sizeof(fcgi_header) + len, 0, pad);
	}
	return pad;
}

static int fcgi_send_end_request(fcgi_request *req, unsigned char protocol_status)
{
	fcgi_end_request_rec rec = {0};

	fcgi_make_header(&rec.hdr, FCGI_END_REQUEST, req->id, sizeof(rec.body));
	rec.body.protocolStatus = protocol_status;
	return safe_write(req, &rec, sizeof(rec)) == sizeof(rec);
}

static int fcgi_get_params(fcgi_request *req, unsigned char *p, unsigned char *end, unsigned int *params_count)
{
	unsigned int name_len, val_len;
	size_t remaining;

	while (p < end) {
		name_len = *p++;
		if (UNEXPECTED(name_len >= 128)) {
			if (UNEXPECTED(p + 3 >= end)) return 0;
			name_len = ((name_len & 0x7f) << 24);
			name_len |= (*p++ << 16);
			name_len |= (*p++ << 8);
			name_len |= *p++;
		}
		if (UNEXPECTED(p >= end)) return 0;
		val_len = *p++;
		if (UNEXPECTED(val_len >= 128)) {
			if (UNEXPECTED(p + 3 >= end)) return 0;
			val_len = ((val_len & 0x7f) << 24);
			val_len |= (*p++ << 16);
			val_len |= (*p++ << 8);
			val_len |= *p++;
		}
		remaining = (size_t) (end - p);
		if (UNEXPECTED((size_t) name_len > remaining || (size_t) val_len > remaining - name_len)) {
			/* Malformed request */
			return 0;
		}
		if (params_count && UNEXPECTED(*params_count >= FCGI_MAX_PARAMS_COUNT)) {
			return 0;
		}
		if (UNEXPECTED(!fcgi_hash_set(&req->env, FCGI_HASH_FUNC(p, name_len), (char*)p, name_len, (char*)p + name_len, val_len))) {
			return 0;
		}
		if (params_count) {
			(*params_count)++;
		}
		p += name_len + val_len;
	}
	return 1;
}

static int fcgi_parse_request(fcgi_request *req, int notify_on_begin_request)
{
	fcgi_header hdr;
	int len, padding;
	unsigned char buf[FCGI_MAX_LENGTH+8];
	unsigned char padding_buf[255];
	size_t params_size = 0;
	unsigned int params_records = 0;
	unsigned int params_count = 0;

	if (UNEXPECTED(req->in_len != 0)) {
		return 0;
	}

	req->keep = 0;
	req->ended = 0;
	req->in_len = 0;
	req->out_hdr = NULL;
	req->out_pos = req->out_buf;

	if (req->has_env) {
		fcgi_hash_clean(&req->env);
	} else {
		req->has_env = 1;
	}

	if (safe_read(req, &hdr, sizeof(fcgi_header)) != sizeof(fcgi_header) ||
	    hdr.version != FCGI_VERSION_1) {
		return 0;
	}

	len = (hdr.contentLengthB1 << 8) | hdr.contentLengthB0;
	padding = hdr.paddingLength;

	while (hdr.type == FCGI_STDIN && len == 0) {
		if (req->id == 0 || ((hdr.requestIdB1 << 8) + hdr.requestIdB0) != req->id) {
			req->keep = 0;
			return 0;
		}
		if (padding && safe_read(req, buf, padding) != padding) {
			req->keep = 0;
			return 0;
		}
		if (safe_read(req, &hdr, sizeof(fcgi_header)) != sizeof(fcgi_header) ||
		    hdr.version != FCGI_VERSION_1) {
			return 0;
		}

		len = (hdr.contentLengthB1 << 8) | hdr.contentLengthB0;
		padding = hdr.paddingLength;
	}

	req->id = (hdr.requestIdB1 << 8) + hdr.requestIdB0;

	if (hdr.type == FCGI_BEGIN_REQUEST && req->id == 0) {
		return 0;
	}

	if (hdr.type == FCGI_BEGIN_REQUEST && len == sizeof(fcgi_begin_request)) {
		fcgi_begin_request *b;

		if (safe_read(req, buf, len+padding) != len+padding) {
			return 0;
		}

		b = (fcgi_begin_request*)buf;
		req->keep = (b->flags & FCGI_KEEP_CONN);
#ifdef TCP_NODELAY
		if (req->keep && req->tcp && !req->nodelay) {
# ifdef _WIN32
			BOOL on = 1;
# else
			int on = 1;
# endif

			setsockopt(req->fd, IPPROTO_TCP, TCP_NODELAY, (char*)&on, sizeof(on));
			req->nodelay = 1;
		}
#endif
		switch ((b->roleB1 << 8) + b->roleB0) {
			case FCGI_RESPONDER:
				if (UNEXPECTED(!fcgi_hash_set(&req->env, FCGI_HASH_FUNC("FCGI_ROLE", sizeof("FCGI_ROLE")-1), "FCGI_ROLE", sizeof("FCGI_ROLE")-1, "RESPONDER", sizeof("RESPONDER")-1))) {
					req->keep = 0;
					return 0;
				}
				break;
			case FCGI_AUTHORIZER:
				if (UNEXPECTED(!fcgi_hash_set(&req->env, FCGI_HASH_FUNC("FCGI_ROLE", sizeof("FCGI_ROLE")-1), "FCGI_ROLE", sizeof("FCGI_ROLE")-1, "AUTHORIZER", sizeof("AUTHORIZER")-1))) {
					req->keep = 0;
					return 0;
				}
				break;
			case FCGI_FILTER:
				req->keep = 0;
				fcgi_send_end_request(req, FCGI_UNKNOWN_ROLE);
				return 0;
			default:
				return 0;
		}

		if (notify_on_begin_request) {
			fcgi_call_on_read(req);
		}

		if (safe_read(req, &hdr, sizeof(fcgi_header)) != sizeof(fcgi_header) ||
		    hdr.version != FCGI_VERSION_1 ||
		    ((hdr.requestIdB1 << 8) + hdr.requestIdB0) != req->id) {
			req->keep = 0;
			return 0;
		}

		len = (hdr.contentLengthB1 << 8) | hdr.contentLengthB0;
		padding = hdr.paddingLength;

		while (hdr.type == FCGI_PARAMS && len > 0) {
			if ((size_t) len > FCGI_MAX_PARAMS_SIZE - params_size
				|| params_records >= FCGI_MAX_PARAMS_RECORDS) {
				req->keep = 0;
				return 0;
			}
			params_size += (size_t) len;
			params_records++;
			if (safe_read(req, buf, len) != len) {
				req->keep = 0;
				return 0;
			}

			if (!fcgi_get_params(req, buf, buf+len, &params_count)) {
				req->keep = 0;
				return 0;
			}
			if (padding && safe_read(req, padding_buf, padding) != padding) {
				req->keep = 0;
				return 0;
			}

			if (safe_read(req, &hdr, sizeof(fcgi_header)) != sizeof(fcgi_header) ||
			    hdr.version != FCGI_VERSION_1 ||
			    ((hdr.requestIdB1 << 8) + hdr.requestIdB0) != req->id) {
				req->keep = 0;
				return 0;
			}
			len = (hdr.contentLengthB1 << 8) | hdr.contentLengthB0;
			padding = hdr.paddingLength;
		}

		if (hdr.type != FCGI_PARAMS || len != 0) {
			req->keep = 0;
			return 0;
		}
		if (padding
			&& safe_read(req, padding_buf, padding) != padding) {
			req->keep = 0;
			return 0;
		}
	} else if (hdr.type == FCGI_GET_VALUES) {
		unsigned char *p;
		zval *value;
		unsigned int zlen;
		fcgi_hash_bucket *q;

		if (req->id != 0) {
			return 0;
		}
		p = buf + sizeof(fcgi_header);

		if (safe_read(req, buf, len) != len
			|| (padding && safe_read(req, padding_buf, padding) != padding)) {
			req->keep = 0;
			return 0;
		}

		if (!fcgi_get_params(req, buf, buf+len, &params_count)) {
			req->keep = 0;
			return 0;
		}

		q = req->env.list;
		while (q != NULL) {
			if ((value = zend_hash_str_find(&fcgi_mgmt_vars, q->var, q->var_len)) == NULL) {
				q = q->list_next;
				continue;
			}
			zlen = (unsigned int)Z_STRLEN_P(value);
			if ((p + 4 + 4 + q->var_len + zlen) >= (buf + sizeof(buf))) {
				break;
			}
			if (q->var_len < 0x80) {
				*p++ = q->var_len;
			} else {
				*p++ = ((q->var_len >> 24) & 0xff) | 0x80;
				*p++ = (q->var_len >> 16) & 0xff;
				*p++ = (q->var_len >> 8) & 0xff;
				*p++ = q->var_len & 0xff;
			}
			if (zlen < 0x80) {
				*p++ = zlen;
			} else {
				*p++ = ((zlen >> 24) & 0xff) | 0x80;
				*p++ = (zlen >> 16) & 0xff;
				*p++ = (zlen >> 8) & 0xff;
				*p++ = zlen & 0xff;
			}
			p = zend_mempcpy(p, q->var, q->var_len);
			p = zend_mempcpy(p, Z_STRVAL_P(value), zlen);
			q = q->list_next;
		}
		len = (int)(p - buf - sizeof(fcgi_header));
		len += fcgi_make_header((fcgi_header*)buf, FCGI_GET_VALUES_RESULT, 0, len);
		if (safe_write(req, buf, sizeof(fcgi_header) + len) != (ssize_t)sizeof(fcgi_header)+len) {
			req->keep = 0;
			return 0;
		}
		return 2;
	} else {
		return 0;
	}

	return 1;
}

int fcgi_read(fcgi_request *req, char *str, int len)
{
	int ret, n, rest, expected;
	fcgi_header hdr;
	unsigned char buf[255];

	n = 0;
	rest = len;
	while (rest > 0) {
		if (req->in_len == 0) {
			if (safe_read(req, &hdr, sizeof(fcgi_header)) != sizeof(fcgi_header) ||
			    hdr.version != FCGI_VERSION_1 ||
			    hdr.type != FCGI_STDIN ||
			    ((hdr.requestIdB1 << 8) + hdr.requestIdB0) != req->id) {
				req->keep = 0;
				return 0;
			}
			req->in_len = (hdr.contentLengthB1 << 8) | hdr.contentLengthB0;
			req->in_pad = hdr.paddingLength;
			if (req->in_len == 0) {
				if (req->in_pad && safe_read(req, buf, req->in_pad) != req->in_pad) {
					req->keep = 0;
					return n;
				}
				req->in_pad = 0;
				return n;
			}
		}

		expected = req->in_len >= rest ? rest : req->in_len;
		ret = (int)safe_read(req, str, expected);
		if (ret < 0) {
			req->keep = 0;
			return ret;
		}
		if (ret < expected) {
			req->keep = 0;
			return n ? n : -1;
		} else if (ret > 0) {
			req->in_len -= ret;
			rest -= ret;
			n += ret;
			str += ret;
			if (req->in_len == 0) {
				if (req->in_pad) {
					if (safe_read(req, buf, req->in_pad) != req->in_pad) {
						req->keep = 0;
						return n;
					}
				}
			} else {
				return n;
			}
		} else {
			return n;
		}
	}
	return n;
}

void fcgi_close(fcgi_request *req, int force, int destroy)
{
	if (destroy && req->has_env) {
		fcgi_hash_clean(&req->env);
		req->has_env = 0;
	}

#ifdef _WIN32
	if (is_impersonate && !req->tcp) {
		RevertToSelf();
	}
#endif

	if ((force || !req->keep) && req->fd >= 0) {
#ifdef _WIN32
		if (!req->tcp) {
			HANDLE pipe = (HANDLE)_get_osfhandle(req->fd);

			if (!force) {
				FlushFileBuffers(pipe);
			}
			DisconnectNamedPipe(pipe);
		} else {
			if (!force) {
				char buf[8];

				shutdown(req->fd, 1);
				/* read any remaining data, it may be omitted */
				while (recv(req->fd, buf, sizeof(buf), 0) > 0) {}
			}
			closesocket(req->fd);
		}
#else
		if (!force) {
			char buf[8];
			ssize_t received;

			shutdown(req->fd, SHUT_WR);
			/* Drain data already queued, but don't wait for the peer to close its write side. */
			do {
				received = recv(req->fd, buf, sizeof(buf), MSG_DONTWAIT);
			} while (received > 0 || (received < 0 && errno == EINTR));
		}
		close(req->fd);
#endif
#ifdef TCP_NODELAY
		req->nodelay = 0;
#endif
		req->fd = -1;
		/* a partially read STDIN record does not outlive its connection */
		req->in_len = 0;

		fcgi_call_on_close(req);
	}
}

int fcgi_is_closed(fcgi_request *req)
{
	return (req->fd < 0);
}

static int fcgi_is_allowed(const sa_t *client_sa) {
	int i;

	if (client_sa->sa.sa_family == AF_UNIX) {
		return 1;
	}
	if (!allowed_clients) {
		return 1;
	}
	if (client_sa->sa.sa_family == AF_INET) {
		for (i = 0; allowed_clients[i].sa.sa_family ; i++) {
			if (allowed_clients[i].sa.sa_family == AF_INET
				&& !memcmp(&client_sa->sa_inet.sin_addr, &allowed_clients[i].sa_inet.sin_addr, 4)) {
				return 1;
			}
		}
	}
#ifdef HAVE_IPV6
	if (client_sa->sa.sa_family == AF_INET6) {
		for (i = 0; allowed_clients[i].sa.sa_family ; i++) {
			if (allowed_clients[i].sa.sa_family == AF_INET6
				&& !memcmp(&client_sa->sa_inet6.sin6_addr, &allowed_clients[i].sa_inet6.sin6_addr, sizeof(client_sa->sa_inet6.sin6_addr))) {
				return 1;
			}
#ifdef IN6_IS_ADDR_V4MAPPED
			if (allowed_clients[i].sa.sa_family == AF_INET
			    && IN6_IS_ADDR_V4MAPPED(&client_sa->sa_inet6.sin6_addr)
				&& !memcmp(((char *)&client_sa->sa_inet6.sin6_addr)+12, &allowed_clients[i].sa_inet.sin_addr, 4)) {
				return 1;
			}
#endif
		}
	}
#endif

	return 0;
}

#ifndef _WIN32
static ssize_t fcgi_skip_empty_stdin_recv(int fd, void *buffer, size_t length, int flags)
{
#ifdef PHP_FCGI_TEST_ALLOCATOR
	fcgi_test_recv_call_count++;
	if (fcgi_test_recv_error_call == fcgi_test_recv_call_count) {
		int error = fcgi_test_recv_error_once;
		fcgi_test_recv_error_call = 0;
		fcgi_test_recv_error_once = 0;
		errno = error;
		return -1;
	}
#endif
	return recv(fd, buffer, length, flags);
}

/* Linux accept() can surface pending per-connection network errors on the listener. */
static bool fcgi_accept_error_is_retryable(int error)
{
	if (error == EINTR || error == ECONNABORTED) {
		return true;
	}
#ifdef __linux__
#if defined(ENETDOWN)
	if (error == ENETDOWN) return true;
#endif
#if defined(EPROTO)
	if (error == EPROTO) return true;
#endif
#if defined(ENOPROTOOPT)
	if (error == ENOPROTOOPT) return true;
#endif
#if defined(EHOSTDOWN)
	if (error == EHOSTDOWN) return true;
#endif
#if defined(ENONET)
	if (error == ENONET) return true;
#endif
#if defined(EHOSTUNREACH)
	if (error == EHOSTUNREACH) return true;
#endif
#if defined(EOPNOTSUPP)
	if (error == EOPNOTSUPP) return true;
#endif
#if defined(ENETUNREACH)
	if (error == ENETUNREACH) return true;
#endif
#endif
	return false;
}

static int fcgi_accept_socket(int listen_socket, struct sockaddr *address, socklen_t *address_length)
{
#ifdef PHP_FCGI_TEST_ALLOCATOR
	if (fcgi_test_accept_error_once) {
		errno = fcgi_test_accept_error_once;
		fcgi_test_accept_error_once = 0;
		return -1;
	}
#endif
	return accept(listen_socket, address, address_length);
}
#endif

int fcgi_accept_transport(int listen_socket, fcgi_transport **transport)
{
#ifdef _WIN32
	(void) listen_socket;
	if (transport) {
		*transport = NULL;
	}
	errno = ENOTSUP;
	return -1;
#else
	if (!transport || listen_socket < 0) {
		errno = EINVAL;
		return -1;
	}
	*transport = NULL;
	if (in_shutdown) {
		return -1;
	}
	int listen_flags = fcntl(listen_socket, F_GETFL);
	if (listen_flags < 0) {
		return -1;
	}
	if (!(listen_flags & O_NONBLOCK)) {
		errno = EINVAL;
		return -1;
	}

	while (!in_shutdown) {
		sa_t client_sa = {0};
		socklen_t client_len = sizeof(client_sa);
		int fd;

		FCGI_LOCK(listen_socket);
		fd = fcgi_accept_socket(listen_socket, (struct sockaddr *) &client_sa, &client_len);
		int saved_errno = errno;
		FCGI_UNLOCK(listen_socket);
		errno = saved_errno;

		if (fd < 0) {
			if (fcgi_accept_error_is_retryable(errno)) {
				continue;
			}
			if (errno == EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
				|| errno == EWOULDBLOCK
#endif
			) {
				return 0;
			}
			return -1;
		}

		if (!fcgi_is_allowed(&client_sa)) {
			fcgi_request rejected = {0};
			rejected.client_sa = client_sa;
			fcgi_log(FCGI_ERROR, "Connection disallowed: IP address '%s' has been dropped.", fcgi_get_client_ip(&rejected));
			close(fd);
			return FCGI_ACCEPT_REJECTED;
		}

		fcgi_transport *accepted = calloc(1, sizeof(*accepted));
		if (!accepted) {
			int saved_errno = errno;
			close(fd);
			errno = saved_errno;
			return -1;
		}
		accepted->fd = fd;
		accepted->listen_socket = listen_socket;
		accepted->client_sa = client_sa;
#if defined(F_SETFD) && defined(FD_CLOEXEC)
		int fd_attrs = fcntl(fd, F_GETFD);
		if (fd_attrs < 0 || fcntl(fd, F_SETFD, fd_attrs | FD_CLOEXEC) < 0) {
			fcgi_log(FCGI_WARNING, "failed to set close-on-exec on the connection socket");
		}
#endif
		*transport = accepted;
		return 1;
	}
	return -1;
#endif
}

void fcgi_transport_close(fcgi_transport *transport)
{
	if (!transport) {
		return;
	}
#ifndef _WIN32
	if (transport->fd >= 0) {
		close(transport->fd);
	}
#endif
	free(transport);
}

int fcgi_request_adopt_transport(fcgi_request *req, fcgi_transport *transport)
{
	if (!req || !transport || transport->fd < 0) {
		errno = EINVAL;
		return -1;
	}
	if (req->fd >= 0) {
		errno = EISCONN;
		return -1;
	}
	if (transport->listen_socket != req->listen_socket) {
		errno = EINVAL;
		return -1;
	}

	if (req->has_env) {
		fcgi_hash_clean(&req->env);
		req->has_env = 0;
	}
	req->fd = transport->fd;
	transport->fd = -1;
	req->client_sa = transport->client_sa;
	req->client_ip[0] = '\0';
	req->logging_started = 0;
	req->id = -1;
	req->keep = 0;
	req->ended = 0;
	req->in_len = 0;
	req->in_pad = 0;
#ifndef _WIN32
	req->read_deadline_ms = 0;
#endif
	req->out_hdr = NULL;
	req->out_pos = req->out_buf;
#ifdef TCP_NODELAY
	req->nodelay = 0;
#endif
	free(transport);
	return 0;
}

int fcgi_accept_conn(fcgi_request *req)
{
#ifdef _WIN32
	(void) req;
	errno = EINVAL;
	return -1;
#else
	if (!req) {
		errno = EINVAL;
		return -1;
	}
	if (in_shutdown) {
		return -1;
	}
	if (req->fd >= 0) {
		errno = EISCONN;
		return -1;
	}
	int listen_flags = fcntl(req->listen_socket, F_GETFL);
	if (listen_flags < 0) {
		return -1;
	}
	if (!(listen_flags & O_NONBLOCK)) {
		errno = EINVAL;
		return -1;
	}

	while (!in_shutdown) {
		sa_t sa;
		socklen_t len = sizeof(sa);
		int fd;

		FCGI_LOCK(req->listen_socket);
		fd = fcgi_accept_socket(req->listen_socket, (struct sockaddr *) &sa, &len);
		int saved_errno = errno;
		FCGI_UNLOCK(req->listen_socket);
		errno = saved_errno;

		if (fd < 0) {
			if (fcgi_accept_error_is_retryable(errno)) {
				continue;
			}
			if (errno == EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
				|| errno == EWOULDBLOCK
#endif
			) {
				return 0;
			}
			return -1;
		}

		req->client_sa = sa;
		if (!fcgi_is_allowed(&req->client_sa)) {
			fcgi_log(FCGI_ERROR, "Connection disallowed: IP address '%s' has been dropped.", fcgi_get_client_ip(req));
			close(fd);
			continue;
		}

		req->fd = fd;
#if defined(F_SETFD) && defined(FD_CLOEXEC)
		int fd_attrs = fcntl(req->fd, F_GETFD);
		if (fd_attrs < 0 || fcntl(req->fd, F_SETFD, fd_attrs | FD_CLOEXEC) < 0) {
			fcgi_log(FCGI_WARNING, "failed to set close-on-exec on the connection socket");
		}
#endif
		return 1;
	}
	return -1;
#endif
}

void fcgi_request_on_accept(fcgi_request *req)
{
	if (req) {
		fcgi_call_on_accept(req);
	}
}

int fcgi_request_fd(fcgi_request *req)
{
	return req ? req->fd : -1;
}

int fcgi_request_set_read_timeout_ms(fcgi_request *req, int timeout_ms)
{
#ifndef _WIN32
	int64_t now;

	if (!req || timeout_ms < 0) {
		errno = EINVAL;
		return -1;
	}
	if (timeout_ms == 0) {
		req->read_deadline_ms = 0;
		return 0;
	}
	now = fcgi_monotonic_ms();
	if (now < 0) {
		return -1;
	}
	req->read_deadline_ms = now + timeout_ms;
	return 0;
#else
	(void) req;
	(void) timeout_ms;
	errno = ENOTSUP;
	return -1;
#endif
}

int fcgi_request_has_pending_data(fcgi_request *req)
{
#ifndef _WIN32
	unsigned char byte;
	ssize_t received;
	int saved_errno = errno;
	int result;

	if (!req || req->fd < 0) {
		return -1;
	}
	do {
		received = recv(req->fd, &byte, sizeof(byte), MSG_PEEK | MSG_DONTWAIT);
	} while (received < 0 && errno == EINTR);
	result = received < 0 && (errno == EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
		|| errno == EWOULDBLOCK
#endif
		) ? 0 : 1;
	errno = saved_errno;
	return result;
#else
	(void) req;
	return -1;
#endif
}

int fcgi_request_skip_empty_stdin(fcgi_request *req)
{
#ifndef _WIN32
	unsigned char record[sizeof(fcgi_header) + 255];
	ssize_t received;
	fcgi_header *header = (fcgi_header *) record;
	size_t record_len;

	if (!req || req->fd < 0) {
		return -1;
	}
	do {
		received = fcgi_skip_empty_stdin_recv(req->fd, record, sizeof(fcgi_header), MSG_PEEK | MSG_DONTWAIT);
	} while (received < 0 && errno == EINTR);
	if (received < 0) {
		if (errno == ECONNRESET) {
			return FCGI_REQUEST_SKIP_CLOSED;
		}
		return errno == EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
			|| errno == EWOULDBLOCK
#endif
			? 0 : -1;
	}
	if (received < (ssize_t) sizeof(fcgi_header)) {
		return 0;
	}
	if (header->version != FCGI_VERSION_1 || header->type != FCGI_STDIN
		|| ((header->requestIdB1 << 8) + header->requestIdB0) != req->id
		|| header->contentLengthB1 != 0 || header->contentLengthB0 != 0) {
		return 0;
	}
	record_len = sizeof(fcgi_header) + header->paddingLength;
	do {
		received = fcgi_skip_empty_stdin_recv(req->fd, record, record_len, MSG_PEEK | MSG_DONTWAIT);
	} while (received < 0 && errno == EINTR);
	if (received < 0) {
		if (errno == ECONNRESET) {
			return FCGI_REQUEST_SKIP_CLOSED;
		}
		return errno == EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
			|| errno == EWOULDBLOCK
#endif
			? FCGI_REQUEST_SKIP_INCOMPLETE : -1;
	}
	if (received < (ssize_t) record_len) {
		return FCGI_REQUEST_SKIP_INCOMPLETE;
	}
	do {
		received = fcgi_skip_empty_stdin_recv(req->fd, record, record_len, MSG_DONTWAIT);
	} while (received < 0 && errno == EINTR);
	if (received < 0 && errno == ECONNRESET) {
		return FCGI_REQUEST_SKIP_CLOSED;
	}
	return received == (ssize_t) record_len ? 1 : -1;
#else
	(void) req;
	return -1;
#endif
}

int fcgi_read_request(fcgi_request *req)
{
	return fcgi_parse_request(req, 1);
}

int fcgi_accept_request(fcgi_request *req)
{
#ifdef _WIN32
	HANDLE pipe;
	OVERLAPPED ov;
#endif

	while (1) {
		if (req->fd < 0) {
			int accept_hook_called = 0;
			while (1) {
				if (in_shutdown) {
					return -1;
				}

				if (!accept_hook_called) {
					fcgi_call_on_accept(req);
					accept_hook_called = 1;
				}
#ifdef _WIN32
				if (!req->tcp) {
					pipe = (HANDLE)_get_osfhandle(req->listen_socket);
					FCGI_LOCK(req->listen_socket);
					ov.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
					if (!ConnectNamedPipe(pipe, &ov)) {
						errno = GetLastError();
						if (errno == ERROR_IO_PENDING) {
							while (WaitForSingleObject(ov.hEvent, 1000) == WAIT_TIMEOUT) {
								if (in_shutdown) {
									CloseHandle(ov.hEvent);
									FCGI_UNLOCK(req->listen_socket);
									return -1;
								}
							}
						} else if (errno != ERROR_PIPE_CONNECTED) {
						}
					}
					CloseHandle(ov.hEvent);
					req->fd = req->listen_socket;
					FCGI_UNLOCK(req->listen_socket);
				} else {
					SOCKET listen_socket = (SOCKET)_get_osfhandle(req->listen_socket);
#else
				{
					int listen_socket = req->listen_socket;
#endif
					sa_t sa;
					socklen_t len = sizeof(sa);

					FCGI_LOCK(req->listen_socket);
#ifdef _WIN32
					req->fd = accept(listen_socket, (struct sockaddr *)&sa, &len);
#else
					req->fd = fcgi_accept_socket(listen_socket, (struct sockaddr *)&sa, &len);
#endif
					FCGI_UNLOCK(req->listen_socket);

					if (req->fd >= 0) {
						req->client_sa = sa;
						if (!fcgi_is_allowed(&req->client_sa)) {
							fcgi_log(FCGI_ERROR, "Connection disallowed: IP address '%s' has been dropped.", fcgi_get_client_ip(req));
							closesocket(req->fd);
							req->fd = -1;
							continue;
						}
					}
				}

#ifdef _WIN32
				if (req->fd < 0 && (in_shutdown || errno != EINTR)) {
#else
				if (req->fd < 0 && (errno == EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
					|| errno == EWOULDBLOCK
#endif
				)) {
					int poll_result;
					do {
						poll_result = php_pollfd_for_ms(req->listen_socket, POLLIN, -1);
					} while (poll_result < 0 && errno == EINTR && !in_shutdown);
					if (in_shutdown || !(poll_result & POLLIN)) {
						return -1;
					}
					continue;
				}
				if (req->fd < 0 && (in_shutdown || !fcgi_accept_error_is_retryable(errno))) {
#endif
					return -1;
				}
#ifndef _WIN32
				if (req->fd < 0) {
					continue;
				}
#endif

#if defined(F_SETFD) && defined(FD_CLOEXEC)
				int fd_attrs = fcntl(req->fd, F_GETFD);
				if (0 > fd_attrs) {
					fcgi_log(FCGI_WARNING, "failed to get attributes of the connection socket");
				}
				if (0 > fcntl(req->fd, F_SETFD, fd_attrs | FD_CLOEXEC)) {
					fcgi_log(FCGI_WARNING, "failed to change attribute of the connection socket");
				}
#endif

#ifdef _WIN32
				break;
#else
				if (req->fd >= 0) {
					int ret;

					do {
						errno = 0;
						ret = php_pollfd_for_ms(req->fd, POLLIN, 5000);
					} while (ret < 0 && errno == EINTR);
					if (ret & POLLIN) {
						break;
					}
					fcgi_close(req, 1, 0);
				}
#endif
			}
		} else if (in_shutdown) {
			return -1;
		}
		/* The request-keyed hooks must not run for management records (FCGI_GET_VALUES on a kept-alive
		 * connection): notify once the BEGIN_REQUEST record is identified, like the coroutine accept path. */
		int read_result = fcgi_parse_request(req, 1);
		if (read_result == 1) {
#ifdef _WIN32
			if (is_impersonate && !req->tcp) {
				pipe = (HANDLE)_get_osfhandle(req->fd);
				if (!ImpersonateNamedPipeClient(pipe)) {
					fcgi_close(req, 1, 1);
					continue;
				}
			}
#endif
			return req->fd;
		} else if (read_result == 0) {
			fcgi_close(req, 1, 1);
		}
	}
}

static inline fcgi_header* open_packet(fcgi_request *req, fcgi_request_type type)
{
	req->out_hdr = (fcgi_header*) req->out_pos;
	req->out_hdr->type = type;
	req->out_pos += sizeof(fcgi_header);
	return req->out_hdr;
}

static inline void close_packet(fcgi_request *req)
{
	if (req->out_hdr) {
		int len = (int)(req->out_pos - ((unsigned char*)req->out_hdr + sizeof(fcgi_header)));

		req->out_pos += fcgi_make_header(req->out_hdr, (fcgi_request_type)req->out_hdr->type, req->id, len);
		req->out_hdr = NULL;
	}
}

int fcgi_flush(fcgi_request *req, int end)
{
	int len;

	close_packet(req);

	len = (int)(req->out_pos - req->out_buf);

	if (end) {
		fcgi_end_request_rec *rec = (fcgi_end_request_rec*)(req->out_pos);

		fcgi_make_header(&rec->hdr, FCGI_END_REQUEST, req->id, sizeof(fcgi_end_request));
		rec->body.appStatusB3 = 0;
		rec->body.appStatusB2 = 0;
		rec->body.appStatusB1 = 0;
		rec->body.appStatusB0 = 0;
		rec->body.protocolStatus = FCGI_REQUEST_COMPLETE;
		len += sizeof(fcgi_end_request_rec);
	}

	if (safe_write(req, req->out_buf, len) != len) {
		req->keep = 0;
		req->out_pos = req->out_buf;
		return 0;
	}

	req->out_pos = req->out_buf;
	return 1;
}

int fcgi_write(fcgi_request *req, fcgi_request_type type, const char *str, int len)
{
	int limit, rest;

	if (len <= 0) {
		return 0;
	}

	if (req->out_hdr && req->out_hdr->type != type) {
		close_packet(req);
	}
#if 0
	/* Unoptimized, but clear version */
	rest = len;
	while (rest > 0) {
		limit = sizeof(req->out_buf) - (req->out_pos - req->out_buf);

		if (!req->out_hdr) {
			if (limit < sizeof(fcgi_header)) {
				if (!fcgi_flush(req, 0)) {
					return -1;
				}
			}
			open_packet(req, type);
		}
		limit = sizeof(req->out_buf) - (req->out_pos - req->out_buf);
		if (rest < limit) {
			memcpy(req->out_pos, str, rest);
			req->out_pos += rest;
			return len;
		} else {
			memcpy(req->out_pos, str, limit);
			req->out_pos += limit;
			rest -= limit;
			str += limit;
			if (!fcgi_flush(req, 0)) {
				return -1;
			}
		}
	}
#else
	/* Optimized version */
	limit = (int)(sizeof(req->out_buf) - (req->out_pos - req->out_buf));
	if (!req->out_hdr) {
		limit -= sizeof(fcgi_header);
		if (limit < 0) limit = 0;
	}

	if (len < limit) {
		if (!req->out_hdr) {
			open_packet(req, type);
		}
		req->out_pos = zend_mempcpy(req->out_pos, str, len);
	} else if (len - limit < (int)(sizeof(req->out_buf) - sizeof(fcgi_header))) {
		if (limit > 0) {
			if (!req->out_hdr) {
				open_packet(req, type);
			}
			req->out_pos = zend_mempcpy(req->out_pos, str, limit);
		}
		if (!fcgi_flush(req, 0)) {
			return -1;
		}
		if (len > limit) {
			open_packet(req, type);
			req->out_pos = zend_mempcpy(req->out_pos, str + limit, len - limit);
		}
	} else {
		int pos = 0;
		int pad;

		close_packet(req);
		while ((len - pos) > 0xffff) {
			open_packet(req, type);
			fcgi_make_header(req->out_hdr, type, req->id, 0xfff8);
			req->out_hdr = NULL;
			if (!fcgi_flush(req, 0)) {
				return -1;
			}
			if (safe_write(req, str + pos, 0xfff8) != 0xfff8) {
				req->keep = 0;
				return -1;
			}
			pos += 0xfff8;
		}

		pad = (((len - pos) + 7) & ~7) - (len - pos);
		rest = pad ? 8 - pad : 0;

		open_packet(req, type);
		fcgi_make_header(req->out_hdr, type, req->id, (len - pos) - rest);
		req->out_hdr = NULL;
		if (!fcgi_flush(req, 0)) {
			return -1;
		}
		if (safe_write(req, str + pos, (len - pos) - rest) != (len - pos) - rest) {
			req->keep = 0;
			return -1;
		}
		if (pad) {
			open_packet(req, type);
			req->out_pos = zend_mempcpy(req->out_pos, str + len - rest, rest);
		}
	}
#endif
	return len;
}

int fcgi_end(fcgi_request *req) {
	int ret = 1;
	if (!req->ended) {
		ret = fcgi_flush(req, 1);
		req->ended = 1;
	}
	return ret;
}

int fcgi_finish_request(fcgi_request *req, int force_close)
{
	int ret = 1;

	if (req->fd >= 0) {
		ret = fcgi_end(req);
		fcgi_close(req, force_close, 1);
	}
	return ret;
}

int fcgi_has_env(fcgi_request *req)
{
	return req && req->has_env;
}

char* fcgi_getenv(fcgi_request *req, const char* var, int var_len)
{
	unsigned int val_len;

	if (!req) return NULL;

	return fcgi_hash_get(&req->env, FCGI_HASH_FUNC(var, var_len), (char*)var, var_len, &val_len);
}

char* fcgi_quick_getenv(fcgi_request *req, const char* var, int var_len, unsigned int hash_value)
{
	unsigned int val_len;

	return fcgi_hash_get(&req->env, hash_value, (char*)var, var_len, &val_len);
}

char* fcgi_putenv(fcgi_request *req, char* var, int var_len, char* val)
{
	if (!req) return NULL;
	if (val == NULL) {
		fcgi_hash_del(&req->env, FCGI_HASH_FUNC(var, var_len), var, var_len);
		return NULL;
	} else {
		return fcgi_hash_set(&req->env, FCGI_HASH_FUNC(var, var_len), var, var_len, val, (unsigned int)strlen(val));
	}
}

char* fcgi_quick_putenv(fcgi_request *req, char* var, int var_len, unsigned int hash_value, char* val)
{
	if (val == NULL) {
		fcgi_hash_del(&req->env, hash_value, var, var_len);
		return NULL;
	} else {
		return fcgi_hash_set(&req->env, hash_value, var, var_len, val, (unsigned int)strlen(val));
	}
}

void fcgi_loadenv(fcgi_request *req, fcgi_apply_func func, zval *array)
{
	fcgi_hash_apply(&req->env, func, array);
}

#ifdef _WIN32
void fcgi_impersonate(void)
{
	char *os_name;

	os_name = getenv("OS");
	if (os_name && stricmp(os_name, "Windows_NT") == 0) {
		is_impersonate = 1;
	}
}
#endif

void fcgi_set_mgmt_var(const char * name, size_t name_len, const char * value, size_t value_len)
{
	zval zvalue;
	zend_string *key = zend_string_init(name, name_len, 1);
	ZVAL_NEW_STR(&zvalue, zend_string_init(value, value_len, 1));
	GC_MAKE_PERSISTENT_LOCAL(key);
	GC_MAKE_PERSISTENT_LOCAL(Z_STR(zvalue));
	zend_hash_add(&fcgi_mgmt_vars, key, &zvalue);
	zend_string_release_ex(key, 1);
}

void fcgi_free_mgmt_var_cb(zval *zv)
{
	pefree(Z_STR_P(zv), 1);
}

int fcgi_request_log_started(fcgi_request *req)
{
	return req ? req->logging_started : 0;
}

void fcgi_request_set_log_started(fcgi_request *req, int started)
{
	if (req) {
		req->logging_started = started != 0;
	}
}

const char *fcgi_get_client_ip(fcgi_request *req)
{
	if (!req) {
		return NULL;
	}

	/* IPv4 */
	if (req->client_sa.sa.sa_family == AF_INET) {
		return inet_ntop(req->client_sa.sa.sa_family, &req->client_sa.sa_inet.sin_addr,
			req->client_ip, sizeof(req->client_ip));
	}
#ifdef HAVE_IPV6
#ifdef IN6_IS_ADDR_V4MAPPED
	/* IPv4-mapped IPv6 */
	if (req->client_sa.sa.sa_family == AF_INET6
		&& IN6_IS_ADDR_V4MAPPED(&req->client_sa.sa_inet6.sin6_addr)) {
		return inet_ntop(AF_INET, ((char *)&req->client_sa.sa_inet6.sin6_addr) + 12,
			req->client_ip, sizeof(req->client_ip));
	}
#endif
	/* IPv6 */
	if (req->client_sa.sa.sa_family == AF_INET6) {
		return inet_ntop(req->client_sa.sa.sa_family, &req->client_sa.sa_inet6.sin6_addr,
			req->client_ip, sizeof(req->client_ip));
	}
#endif
	/* Unix socket */
	return NULL;
}
