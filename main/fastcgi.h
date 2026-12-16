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

/* FastCGI protocol */

#define FCGI_VERSION_1 1

#define FCGI_MAX_LENGTH 0xffff

#define FCGI_KEEP_CONN  1

/* this is near the perfect hash function for most useful FastCGI variables
 * which combines efficiency and minimal hash collisions
 */

#define FCGI_HASH_FUNC(var, var_len) \
	(UNEXPECTED(var_len < 4) ? (unsigned int)var_len : \
		(((unsigned int)var[3]) << 2) + \
		(((unsigned int)var[var_len-2]) << 4) + \
		(((unsigned int)var[var_len-1]) << 2) + \
		var_len)

#define FCGI_GETENV(request, name) \
	fcgi_quick_getenv(request, name, sizeof(name)-1, FCGI_HASH_FUNC(name, sizeof(name)-1))

#define FCGI_PUTENV(request, name, value) \
	fcgi_quick_putenv(request, name, sizeof(name)-1, FCGI_HASH_FUNC(name, sizeof(name)-1), value)

typedef enum _fcgi_role {
	FCGI_RESPONDER	= 1,
	FCGI_AUTHORIZER	= 2,
	FCGI_FILTER		= 3
} fcgi_role;

enum {
	FCGI_DEBUG		= 1,
	FCGI_NOTICE		= 2,
	FCGI_WARNING	= 3,
	FCGI_ERROR		= 4,
	FCGI_ALERT		= 5,
};

typedef enum _fcgi_request_type {
	FCGI_BEGIN_REQUEST		=  1, /* [in]                              */
	FCGI_ABORT_REQUEST		=  2, /* [in]  (not supported)             */
	FCGI_END_REQUEST		=  3, /* [out]                             */
	FCGI_PARAMS				=  4, /* [in]  environment variables       */
	FCGI_STDIN				=  5, /* [in]  post data                   */
	FCGI_STDOUT				=  6, /* [out] response                    */
	FCGI_STDERR				=  7, /* [out] errors                      */
	FCGI_DATA				=  8, /* [in]  filter data (not supported) */
	FCGI_GET_VALUES			=  9, /* [in]                              */
	FCGI_GET_VALUES_RESULT	= 10  /* [out]                             */
} fcgi_request_type;

typedef enum _fcgi_protocol_status {
	FCGI_REQUEST_COMPLETE	= 0,
	FCGI_CANT_MPX_CONN		= 1,
	FCGI_OVERLOADED			= 2,
	FCGI_UNKNOWN_ROLE		= 3
} dcgi_protocol_status;

/* FastCGI client API */

typedef void (*fcgi_apply_func)(const char *var, unsigned int var_len, char *val, unsigned int val_len, void *arg);

#define FCGI_HASH_TABLE_SIZE 128
#define FCGI_HASH_TABLE_MASK (FCGI_HASH_TABLE_SIZE - 1)
#define FCGI_HASH_SEG_SIZE   4096

typedef struct _fcgi_request fcgi_request;
typedef struct _fcgi_transport fcgi_transport;
typedef void (*fcgi_request_hook)(fcgi_request *req, void *arg);

int fcgi_init(void);
void fcgi_shutdown(void);
int fcgi_is_fastcgi(void);
int fcgi_is_closed(fcgi_request *req);
void fcgi_close(fcgi_request *req, int force, int destroy);
int fcgi_in_shutdown(void);
void fcgi_terminate(void);
int fcgi_listen(const char *path, int backlog);
fcgi_request* fcgi_init_request(int listen_socket, void(*on_accept)(void), void(*on_read)(void), void(*on_close)(void));
fcgi_request* fcgi_init_request_ex(int listen_socket, fcgi_request_hook on_accept, fcgi_request_hook on_read, fcgi_request_hook on_close, void *hook_arg);
void fcgi_destroy_request(fcgi_request *req);
void fcgi_set_allowed_clients(char *ip);
int fcgi_accept_request(fcgi_request *req);
/* Coroutine FPM API: the listener must be nonblocking. Returns 1 when a connection was
 * accepted, 0 when none is ready, or -1 on shutdown/fatal error. Does not call req->on_accept:
 * the caller owns idle/active scoreboard transitions and must not tie them to spurious EAGAIN.
 * fcgi_read_request() reads
 * one record sequence from an already accepted connection: 1 = application request ready,
 * 2 = management request handled (continue reading), 0 = malformed/closed connection. */
int fcgi_accept_conn(fcgi_request *req);
/* POSIX stream transport ownership API: accept returns 1 with a transport, 0 when no transport
 * was accepted (EAGAIN), FCGI_ACCEPT_REJECTED when a peer was
 * rejected by the allowlist (caller should yield before retrying), or -1 on fatal error.
 * Adopt requires the request to belong to the same listener. A successful adopt transfers
 * transport ownership to req; failed adopt leaves it caller-owned. Closing an unadopted transport
 * never runs request hooks. Windows returns ENOTSUP. */
#define FCGI_ACCEPT_REJECTED 2
int fcgi_accept_transport(int listen_socket, fcgi_transport **transport);
int fcgi_request_adopt_transport(fcgi_request *req, fcgi_transport *transport);
void fcgi_transport_close(fcgi_transport *transport);
void fcgi_request_on_accept(fcgi_request *req);
/* Returns the connected socket fd, or -1 if the request has no connection. */
int fcgi_request_fd(fcgi_request *req);
/* Start a monotonic read deadline timeout_ms from now for subsequent record reads; 0 clears it. */
int fcgi_request_set_read_timeout_ms(fcgi_request *req, int timeout_ms);
/* 1 if input or EOF/error is pending without blocking; 0 if the socket would block; -1 for invalid/unsupported requests. */
int fcgi_request_has_pending_data(fcgi_request *req);
/* Consume a complete zero-length FCGI_STDIN terminator already queued after the current request.
 * Returns 1 when consumed, 0 when the next record is not a complete terminator,
 * FCGI_REQUEST_SKIP_INCOMPLETE when its header identifies a terminator but its padding is incomplete,
 * FCGI_REQUEST_SKIP_CLOSED when the peer reset the connection during the probe/consume,
 * and -1 on invalid request or other consume error. */
#define FCGI_REQUEST_SKIP_INCOMPLETE (-2)
#define FCGI_REQUEST_SKIP_CLOSED (-3)
int fcgi_request_skip_empty_stdin(fcgi_request *req);
int fcgi_read_request(fcgi_request *req);
int fcgi_finish_request(fcgi_request *req, int force_close);
const char *fcgi_get_client_ip(fcgi_request *req);
int fcgi_request_log_started(fcgi_request *req);
void fcgi_request_set_log_started(fcgi_request *req, int started);
void fcgi_set_in_shutdown(int new_value);
void fcgi_request_set_keep(fcgi_request *req, int new_value);
#ifdef PHP_FCGI_TEST_ALLOCATOR
void fcgi_test_fail_hash_alloc_after(int allocations);
void fcgi_test_set_accept_error_once(int error);
void fcgi_test_set_recv_error_once(int call_index, int error);
#endif

#ifndef HAVE_ATTRIBUTE_WEAK
typedef void (*fcgi_logger)(int type, const char *fmt, ...) ZEND_ATTRIBUTE_FORMAT(printf, 2, 3);
void fcgi_set_logger(fcgi_logger lg);
#endif

int   fcgi_has_env(fcgi_request *req);
char* fcgi_getenv(fcgi_request *req, const char* var, int var_len);
char* fcgi_putenv(fcgi_request *req, char* var, int var_len, char* val);
char* fcgi_quick_getenv(fcgi_request *req, const char* var, int var_len, unsigned int hash_value);
char* fcgi_quick_putenv(fcgi_request *req, char* var, int var_len, unsigned int hash_value, char* val);
void  fcgi_loadenv(fcgi_request *req, fcgi_apply_func load_func, zval *array);

int fcgi_read(fcgi_request *req, char *str, int len);

int fcgi_write(fcgi_request *req, fcgi_request_type type, const char *str, int len);
int fcgi_flush(fcgi_request *req, int end);
int fcgi_end(fcgi_request *req);

#ifdef PHP_WIN32
void fcgi_impersonate(void);
#endif

void fcgi_set_mgmt_var(const char * name, size_t name_len, const char * value, size_t value_len);
void fcgi_free_mgmt_var_cb(zval *zv);
