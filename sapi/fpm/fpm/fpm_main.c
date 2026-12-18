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
   | Authors: Rasmus Lerdorf <rasmus@lerdorf.on.ca>                       |
   |          Stig Bakken <ssb@php.net>                                   |
   |          Zeev Suraski <zeev@php.net>                                 |
   | FastCGI: Ben Mansell <php@slimyhorror.com>                           |
   |          Shane Caraveo <shane@caraveo.com>                           |
   |          Dmitry Stogov <dmitry@php.net>                              |
   +----------------------------------------------------------------------+
*/

#include "php.h"
#include "php_globals.h"
#include "php_variables.h"
#include "php_ini_builder.h"
#include "zend_modules.h"
#include "zend_ini_scanner.h"
#include "zend_globals.h"
#include "zend_stream.h"

#include "SAPI.h"

#include <stdio.h>
#include <limits.h>

#ifdef HAVE_SYS_TIME_H
# include <sys/time.h>
#endif

#ifdef HAVE_UNISTD_H
# include <unistd.h>
#endif

#include <signal.h>

#include <locale.h>

#ifdef HAVE_SYS_TYPES_H
# include <sys/types.h>
#endif

#ifdef HAVE_SYS_WAIT_H
# include <sys/wait.h>
#endif

#ifdef HAVE_FCNTL_H
# include <fcntl.h>
#endif

#include "zend.h"
#include "zend_extensions.h"
#include "php_ini.h"
#include "php_main.h"
#include "fopen_wrappers.h"
#include "ext/standard/php_standard.h"

#ifdef __riscos__
# include <unixlib/local.h>
int __riscosify_control = __RISCOSIFY_STRICT_UNIX_SPECS;
#endif

#include "zend_compile.h"
#include "zend_execute.h"
#include "zend_highlight.h"

#include "php_getopt.h"

#include "http_status_codes.h"

#include "fastcgi.h"

#include <php_config.h>
#include "fpm.h"
#include "fpm_events.h"
#include "fpm_main_arginfo.h"
#include "fpm_request.h"
#include "fpm_scoreboard.h"
#include "fpm_status.h"
#include "fpm_signals.h"
#include "fpm_stdio.h"
#include "fpm_conf.h"
#include "fpm_php.h"
#include "fpm_log.h"
#if defined(ZEND_DEBUG) && HAVE_FPM_TRACE
unsigned int fpm_php_trace_cleanup_selftest(void);
#endif
#include "zlog.h"

#ifdef PHP_COROUTINE
# include "coro/php_coro.h"
# include "fpm_clock.h"
# include "zend_signal.h"
#endif

#if defined(PHP_COROUTINE) && ZEND_DEBUG
# include "TSRM.h"
# include <sys/time.h>
# include <sys/socket.h>
# include <netinet/in.h>
# include <arpa/inet.h>
#endif

static void (*php_php_import_environment_variables)(zval *array_ptr);

/* these globals used for forking children on unix systems */

/**
 * Set to non-zero if we are the parent process
 */
static int parent = 1;

#ifdef PHP_COROUTINE
ZEND_TLS int request_body_fd;
#else
static int request_body_fd;
#endif
static int fpm_is_running = 0;

static char *sapi_cgibin_getenv(const char *name, size_t name_len);
static void fastcgi_ini_parser(zval *arg1, zval *arg2, zval *arg3, int callback_type, void *arg);

#define PHP_MODE_STANDARD	1
#define PHP_MODE_HIGHLIGHT	2
#define PHP_MODE_INDENT		3
#define PHP_MODE_LINT		4
#define PHP_MODE_STRIP		5

static char *php_optarg = NULL;
static int php_optind = 1;
static zend_module_entry cgi_module_entry;

static const opt_struct OPTIONS[] = {
	{'c', 1, "php-ini"},
	{'d', 1, "define"},
	{'e', 0, "profile-info"},
	{'h', 0, "help"},
	{'i', 0, "info"},
	{'m', 0, "modules"},
	{'n', 0, "no-php-ini"},
	{'?', 0, "usage"},/* help alias (both '?' and 'usage') */
	{'v', 0, "version"},
	{'y', 1, "fpm-config"},
	{'t', 0, "test"},
	{'p', 1, "prefix"},
	{'g', 1, "pid"},
	{'R', 0, "allow-to-run-as-root"},
	{'D', 0, "daemonize"},
	{'F', 0, "nodaemonize"},
	{'O', 0, "force-stderr"},
	{'-', 0, NULL} /* end of args */
};

typedef struct _php_cgi_globals_struct {
	bool rfc2616_headers;
	bool nph;
	bool fix_pathinfo;
	bool discard_path;
	bool fcgi_script_path_encoded;
	bool fcgi_logging;
	HashTable user_config_cache;
	char *error_header;
	char *fpm_config;
} php_cgi_globals_struct;

/* {{{ user_config_cache
 *
 * Key for each cache entry is dirname(PATH_TRANSLATED).
 *
 * NOTE: Each cache entry config_hash contains the combination from all user ini files found in
 *       the path starting from doc_root through to dirname(PATH_TRANSLATED).  There is no point
 *       storing per-file entries as it would not be possible to detect added / deleted entries
 *       between separate files.
 */
typedef struct _user_config_cache_entry {
	time_t expires;
	HashTable *user_config;
} user_config_cache_entry;

static void user_config_cache_entry_dtor(zval *el)
{
	user_config_cache_entry *entry = (user_config_cache_entry *)Z_PTR_P(el);
	zend_hash_destroy(entry->user_config);
	free(entry->user_config);
	free(entry);
}
/* }}} */

#ifdef ZTS
static int php_cgi_globals_id;
#define CGIG(v) ZEND_TSRMG(php_cgi_globals_id, php_cgi_globals_struct *, v)
#else
static php_cgi_globals_struct php_cgi_globals;
#define CGIG(v) (php_cgi_globals.v)
#endif

static int module_name_cmp(Bucket *f, Bucket *s) /* {{{ */
{
	return strcasecmp(	((zend_module_entry *) Z_PTR(f->val))->name,
						((zend_module_entry *) Z_PTR(s->val))->name);
}
/* }}} */

static void print_modules(void) /* {{{ */
{
	HashTable sorted_registry;
	zend_module_entry *module;

	zend_hash_init(&sorted_registry, 50, NULL, NULL, 1);
	zend_hash_copy(&sorted_registry, &module_registry, NULL);
	zend_hash_sort(&sorted_registry, module_name_cmp, 0);
	ZEND_HASH_MAP_FOREACH_PTR(&sorted_registry, module) {
		php_printf("%s\n", module->name);
	} ZEND_HASH_FOREACH_END();
	zend_hash_destroy(&sorted_registry);
}
/* }}} */

static void print_extension_info(zend_extension *ext) /* {{{ */
{
	php_printf("%s\n", ext->name);
}
/* }}} */

static int extension_name_cmp(const zend_llist_element **f, const zend_llist_element **s) /* {{{ */
{
	zend_extension *fe = (zend_extension*)(*f)->data;
	zend_extension *se = (zend_extension*)(*s)->data;
	return strcmp(fe->name, se->name);
}
/* }}} */

static void print_extensions(void) /* {{{ */
{
	zend_llist sorted_exts;

	zend_llist_copy(&sorted_exts, &zend_extensions);
	sorted_exts.dtor = NULL;
	zend_llist_sort(&sorted_exts, extension_name_cmp);
	zend_llist_apply(&sorted_exts, (llist_apply_func_t) print_extension_info);
	zend_llist_destroy(&sorted_exts);
}
/* }}} */

#ifndef STDOUT_FILENO
#define STDOUT_FILENO 1
#endif

static inline size_t sapi_cgibin_single_write(const char *str, uint32_t str_length) /* {{{ */
{
	ssize_t ret;

	/* sapi has started which means everything must be send through fcgi */
	if (fpm_is_running) {
		fcgi_request *request = (fcgi_request*) SG(server_context);
		ret = fcgi_write(request, FCGI_STDOUT, str, str_length);
		if (ret <= 0) {
			return 0;
		}
		return (size_t)ret;
	}

	/* sapi has not started, output to stdout instead of fcgi */
#ifdef PHP_WRITE_STDOUT
	ret = write(STDOUT_FILENO, str, str_length);
	if (ret <= 0) {
		return 0;
	}
	return (size_t)ret;
#else
	return fwrite(str, 1, MIN(str_length, 16384), stdout);
#endif
}
/* }}} */

static size_t sapi_cgibin_ub_write(const char *str, size_t str_length) /* {{{ */
{
	const char *ptr = str;
	uint32_t remaining = str_length;
	size_t ret;

	while (remaining > 0) {
		ret = sapi_cgibin_single_write(ptr, remaining);
		if (!ret) {
			php_handle_aborted_connection();
			return str_length - remaining;
		}
		ptr += ret;
		remaining -= ret;
	}

	return str_length;
}
/* }}} */

static void sapi_cgibin_flush(void *server_context) /* {{{ */
{
	/* fpm has started, let use fcgi instead of stdout */
	if (fpm_is_running) {
		fcgi_request *request = (fcgi_request*) server_context;
		if (!parent && request) {
			sapi_send_headers();
			if (!fcgi_flush(request, 0)) {
				php_handle_aborted_connection();
			}
		}
		return;
	}

	/* fpm has not started yet, let use stdout instead of fcgi */
	if (fflush(stdout) == EOF) {
		php_handle_aborted_connection();
	}
}
/* }}} */

#define SAPI_CGI_MAX_HEADER_LENGTH 1024

static int sapi_cgi_send_headers(sapi_headers_struct *sapi_headers) /* {{{ */
{
	char buf[SAPI_CGI_MAX_HEADER_LENGTH];
	sapi_header_struct *h;
	zend_llist_position pos;
	bool ignore_status = 0;
	int response_status = SG(sapi_headers).http_response_code;

	if (SG(request_info).no_headers == 1) {
		return  SAPI_HEADER_SENT_SUCCESSFULLY;
	}

	if (CGIG(nph) || SG(sapi_headers).http_response_code != 200)
	{
		int len;
		bool has_status = 0;

		if (CGIG(rfc2616_headers) && SG(sapi_headers).http_status_line) {
			char *s;
			len = slprintf(buf, SAPI_CGI_MAX_HEADER_LENGTH, "%s", SG(sapi_headers).http_status_line);
			if ((s = strchr(SG(sapi_headers).http_status_line, ' '))) {
				response_status = atoi((s + 1));
			}

			if (len > SAPI_CGI_MAX_HEADER_LENGTH) {
				len = SAPI_CGI_MAX_HEADER_LENGTH;
			}

		} else {
			char *s;

			if (SG(sapi_headers).http_status_line &&
				(s = strchr(SG(sapi_headers).http_status_line, ' ')) != 0 &&
				(s - SG(sapi_headers).http_status_line) >= 5 &&
				strncasecmp(SG(sapi_headers).http_status_line, "HTTP/", 5) == 0
			) {
				len = slprintf(buf, sizeof(buf), "Status:%s", s);
				response_status = atoi((s + 1));
			} else {
				h = (sapi_header_struct*)zend_llist_get_first_ex(&sapi_headers->headers, &pos);
				while (h) {
					if (h->header_len > sizeof("Status:") - 1 &&
						strncasecmp(h->header, "Status:", sizeof("Status:") - 1) == 0
					) {
						has_status = 1;
						break;
					}
					h = (sapi_header_struct*)zend_llist_get_next_ex(&sapi_headers->headers, &pos);
				}
				if (!has_status) {
					http_response_status_code_pair *err = (http_response_status_code_pair*)http_status_map;

					while (err->code != 0) {
						if (err->code == SG(sapi_headers).http_response_code) {
							break;
						}
						err++;
					}
					if (err->str) {
						len = slprintf(buf, sizeof(buf), "Status: %d %s", SG(sapi_headers).http_response_code, err->str);
					} else {
						len = slprintf(buf, sizeof(buf), "Status: %d", SG(sapi_headers).http_response_code);
					}
				}
			}
		}

		if (!has_status) {
			PHPWRITE_H(buf, len);
			PHPWRITE_H("\r\n", 2);
			ignore_status = 1;
		}
	}

	h = (sapi_header_struct*)zend_llist_get_first_ex(&sapi_headers->headers, &pos);
	while (h) {
		/* prevent CRLFCRLF */
		if (h->header_len) {
			if (h->header_len > sizeof("Status:") - 1 &&
				strncasecmp(h->header, "Status:", sizeof("Status:") - 1) == 0
			) {
				if (!ignore_status) {
					ignore_status = 1;
					PHPWRITE_H(h->header, h->header_len);
					PHPWRITE_H("\r\n", 2);
				}
			} else if (response_status == 304 && h->header_len > sizeof("Content-Type:") - 1 &&
				strncasecmp(h->header, "Content-Type:", sizeof("Content-Type:") - 1) == 0
			) {
				h = (sapi_header_struct*)zend_llist_get_next_ex(&sapi_headers->headers, &pos);
				continue;
			} else {
				PHPWRITE_H(h->header, h->header_len);
				PHPWRITE_H("\r\n", 2);
			}
		}
		h = (sapi_header_struct*)zend_llist_get_next_ex(&sapi_headers->headers, &pos);
	}
	PHPWRITE_H("\r\n", 2);

	return SAPI_HEADER_SENT_SUCCESSFULLY;
}
/* }}} */

#ifndef STDIN_FILENO
# define STDIN_FILENO 0
#endif

#ifndef HAVE_ATTRIBUTE_WEAK
static void fpm_fcgi_log(int type, const char *fmt, ...) /* {{{ */
#else
void fcgi_log(int type, const char *fmt, ...)
#endif
{
	va_list args;
	va_start(args, fmt);
	vzlog("", 0, type, fmt, args);
	va_end(args);
}
/* }}} */

static size_t sapi_cgi_read_post(char *buffer, size_t count_bytes) /* {{{ */
{
	uint32_t read_bytes = 0;
	int tmp_read_bytes;
	size_t remaining = SG(request_info).content_length - SG(read_post_bytes);

	if (remaining < count_bytes) {
		count_bytes = remaining;
	}
	while (read_bytes < count_bytes) {
		fcgi_request *request = (fcgi_request*) SG(server_context);
		if (request_body_fd == -1) {
			char *request_body_filename = FCGI_GETENV(request, "REQUEST_BODY_FILE");

			if (request_body_filename && *request_body_filename) {
				request_body_fd = open(request_body_filename, O_RDONLY);

				if (0 > request_body_fd) {
					php_error(E_WARNING, "REQUEST_BODY_FILE: open('%s') failed: %s (%d)",
							request_body_filename, strerror(errno), errno);
					return 0;
				}
			}
		}

		/* If REQUEST_BODY_FILE variable not available - read post body from fastcgi stream */
		if (request_body_fd < 0) {
			tmp_read_bytes = fcgi_read(request, buffer + read_bytes, count_bytes - read_bytes);
		} else {
			tmp_read_bytes = read(request_body_fd, buffer + read_bytes, count_bytes - read_bytes);
		}
		if (tmp_read_bytes <= 0) {
			break;
		}
		read_bytes += tmp_read_bytes;
	}
	return read_bytes;
}
/* }}} */

static char *sapi_cgibin_getenv(const char *name, size_t name_len) /* {{{ */
{
	/* if fpm has started, use fcgi env */
	if (fpm_is_running) {
		fcgi_request *request = (fcgi_request*) SG(server_context);
		return fcgi_getenv(request, name, name_len);
	}

	/* if fpm has not started yet, use std env */
	return getenv(name);
}
/* }}} */

#if 0
static char *_sapi_cgibin_putenv(char *name, char *value) /* {{{ */
{
	int name_len;

	if (!name) {
		return NULL;
	}
	name_len = strlen(name);

	fcgi_request *request = (fcgi_request*) SG(server_context);
	return fcgi_putenv(request, name, name_len, value);
}
/* }}} */
#endif

static char *sapi_cgi_read_cookies(void) /* {{{ */
{
	fcgi_request *request = (fcgi_request*) SG(server_context);

	return FCGI_GETENV(request, "HTTP_COOKIE");
}
/* }}} */

static void cgi_php_load_env_var(const char *var, unsigned int var_len, char *val, unsigned int val_len, void *arg) /* {{{ */
{
	zval *array_ptr = (zval *) arg;
	int filter_arg = (Z_ARR_P(array_ptr) == Z_ARR(PG(http_globals)[TRACK_VARS_ENV])) ? PARSE_ENV : PARSE_SERVER;
	size_t new_val_len;

	if (sapi_module.input_filter(filter_arg, var, &val, strlen(val), &new_val_len)) {
		php_register_variable_safe(var, val, new_val_len, array_ptr);
	}
}
/* }}} */

static void cgi_php_load_env_var_unfilterd(const char *var, unsigned int var_len, char *val, unsigned int val_len, void *arg)
{
	zval *array_ptr = (zval *) arg;
	php_register_variable_safe(var, val, val_len, array_ptr);
}

static void cgi_php_load_environment_variables(zval *array_ptr)
{
	php_php_import_environment_variables(array_ptr);

	fcgi_request *request = (fcgi_request*) SG(server_context);
	fcgi_loadenv(request, cgi_php_load_env_var_unfilterd, array_ptr);
}

static void cgi_php_import_environment_variables(zval *array_ptr)
{
	fcgi_request *request = NULL;

	if (Z_TYPE(PG(http_globals)[TRACK_VARS_ENV]) == IS_ARRAY &&
		Z_ARR_P(array_ptr) != Z_ARR(PG(http_globals)[TRACK_VARS_ENV]) &&
		zend_hash_num_elements(Z_ARRVAL(PG(http_globals)[TRACK_VARS_ENV])) > 0
	) {
		zend_array_destroy(Z_ARR_P(array_ptr));
		Z_ARR_P(array_ptr) = zend_array_dup(Z_ARR(PG(http_globals)[TRACK_VARS_ENV]));
		return;
	} else if (Z_TYPE(PG(http_globals)[TRACK_VARS_SERVER]) == IS_ARRAY &&
		Z_ARR_P(array_ptr) != Z_ARR(PG(http_globals)[TRACK_VARS_SERVER]) &&
		zend_hash_num_elements(Z_ARRVAL(PG(http_globals)[TRACK_VARS_SERVER])) > 0
	) {
		zend_array_destroy(Z_ARR_P(array_ptr));
		Z_ARR_P(array_ptr) = zend_array_dup(Z_ARR(PG(http_globals)[TRACK_VARS_SERVER]));
		return;
	}

	/* call php's original import as a catch-all */
	php_php_import_environment_variables(array_ptr);

	request = (fcgi_request*) SG(server_context);
	fcgi_loadenv(request, cgi_php_load_env_var, array_ptr);
}

static void sapi_cgi_register_variables(zval *track_vars_array) /* {{{ */
{
	size_t php_self_len;
	char *php_self;

	/* In CGI mode, we consider the environment to be a part of the server
	 * variables
	 */
	php_import_environment_variables(track_vars_array);

	if (CGIG(fix_pathinfo)) {
		char *script_name = SG(request_info).request_uri;
		unsigned int script_name_len = script_name ? strlen(script_name) : 0;
		char *path_info = sapi_cgibin_getenv("PATH_INFO", sizeof("PATH_INFO") - 1);
		unsigned int path_info_len = path_info ? strlen(path_info) : 0;

		php_self_len = script_name_len + path_info_len;
		/* Concat script_name and path_info into php_self */
		php_self = zend_cstr_concat(
			script_name, script_name_len,
			path_info, path_info_len);

		/* Build the special-case PHP_SELF variable for the CGI version */
		if (sapi_module.input_filter(PARSE_SERVER, "PHP_SELF", &php_self, php_self_len, &php_self_len)) {
			php_register_variable_safe("PHP_SELF", php_self, php_self_len, track_vars_array);
		}
		efree(php_self);
	} else {
		php_self = SG(request_info).request_uri ? SG(request_info).request_uri : "";
		php_self_len = strlen(php_self);
		if (sapi_module.input_filter(PARSE_SERVER, "PHP_SELF", &php_self, php_self_len, &php_self_len)) {
			php_register_variable_safe("PHP_SELF", php_self, php_self_len, track_vars_array);
		}
	}
}
/* }}} */

/* {{{ sapi_cgi_log_fastcgi
 *
 * Ignore level, we want to send all messages through fastcgi
 */
static void sapi_cgi_log_fastcgi(int level, char *message, size_t len)
{

	fcgi_request *request = (fcgi_request*) SG(server_context);

	/* message is written to FCGI_STDERR if following conditions are met:
	 * - logging is enabled (fastcgi.logging in php.ini)
	 * - we are currently dealing with a request
	 * - the message is not empty
	 */
	if (CGIG(fcgi_logging) && request && message && len > 0) {
		if (fcgi_request_log_started(request)) {
			fcgi_write(request, FCGI_STDERR, "; ", 2);
		} else {
			fcgi_request_set_log_started(request, 1);
		}
		if (fcgi_write(request, FCGI_STDERR, message, len) < 0) {
			php_handle_aborted_connection();
		}
	}
}
/* }}} */

/* {{{ sapi_cgi_log_message */
static void sapi_cgi_log_message(const char *message, int syslog_type_int)
{
	zlog_msg(ZLOG_NOTICE, "PHP message: ", message);
}
/* }}} */

/* {{{ php_cgi_ini_activate_user_config */
static void php_cgi_ini_activate_user_config(char *path, int path_len, const char *doc_root, int doc_root_len)
{
	char *ptr;
	time_t request_time = sapi_get_request_time();
	user_config_cache_entry *entry = zend_hash_str_find_ptr(&CGIG(user_config_cache), path, path_len);

	/* Find cached config entry: If not found, create one */
	if (!entry) {
		entry = pemalloc(sizeof(user_config_cache_entry), 1);
		entry->expires = 0;
		entry->user_config = (HashTable *) pemalloc(sizeof(HashTable), 1);
		zend_hash_init(entry->user_config, 0, NULL, config_zval_dtor, 1);
		zend_hash_str_update_ptr(&CGIG(user_config_cache), path, path_len, entry);
	}

	/* Check whether cache entry has expired and rescan if it is */
	if (request_time > entry->expires) {
		char * real_path;
		int real_path_len;
		char *s1, *s2;
		int s_len;

		/* Clear the expired config */
		zend_hash_clean(entry->user_config);

		if (!IS_ABSOLUTE_PATH(path, path_len)) {
			real_path = tsrm_realpath(path, NULL);
			if (real_path == NULL) {
				return;
			}
			real_path_len = strlen(real_path);
			path = real_path;
			path_len = real_path_len;
		}

		if (path_len > doc_root_len) {
			s1 = (char *) doc_root;
			s2 = path;
			s_len = doc_root_len;
		} else {
			s1 = path;
			s2 = (char *) doc_root;
			s_len = path_len;
		}

		/* we have to test if path is part of DOCUMENT_ROOT.
		  if it is inside the docroot, we scan the tree up to the docroot
			to find more user.ini, if not we only scan the current path.
		  */
		if (strncmp(s1, s2, s_len) == 0) {
			ptr = s2 + doc_root_len;
			while ((ptr = strchr(ptr, DEFAULT_SLASH)) != NULL) {
				*ptr = 0;
				php_parse_user_ini_file(path, PG(user_ini_filename), entry->user_config);
				*ptr = '/';
				ptr++;
			}
		} else {
			php_parse_user_ini_file(path, PG(user_ini_filename), entry->user_config);
		}

		entry->expires = request_time + PG(user_ini_cache_ttl);
	}

	/* Activate ini entries with values from the user config hash */
	php_ini_activate_config(entry->user_config, PHP_INI_PERDIR, PHP_INI_STAGE_HTACCESS);
}
/* }}} */

static int sapi_cgi_pre_request_init(void)
{
	fcgi_request *request = (fcgi_request*) SG(server_context);
	char *path, *doc_root, *server_name;
	uint32_t path_len, doc_root_len, server_name_len;

	/* PATH_TRANSLATED should be defined at this stage but better safe than sorry :) */
	if (!SG(request_info).path_translated) {
		return FAILURE;
	}

	if (php_ini_has_per_host_config()) {
		/* Activate per-host-system-configuration defined in php.ini and stored into configuration_hash during startup */
		server_name = FCGI_GETENV(request, "SERVER_NAME");
		/* SERVER_NAME should also be defined at this stage..but better check it anyway */
		if (server_name) {
			server_name_len = strlen(server_name);
			server_name = estrndup(server_name, server_name_len);
			zend_str_tolower(server_name, server_name_len);
			php_ini_activate_per_host_config(server_name, server_name_len);
			efree(server_name);
		}
	}

	if (php_ini_has_per_dir_config() ||
		(PG(user_ini_filename) && *PG(user_ini_filename))
	) {
		/* Prepare search path */
		path_len = strlen(SG(request_info).path_translated);

		/* Make sure we have trailing slash! */
		if (!IS_SLASH(SG(request_info).path_translated[path_len])) {
			path = emalloc(path_len + 2);
			memcpy(path, SG(request_info).path_translated, path_len + 1);
			path_len = zend_dirname(path, path_len);
			path[path_len++] = DEFAULT_SLASH;
		} else {
			path = estrndup(SG(request_info).path_translated, path_len);
			path_len = zend_dirname(path, path_len);
		}
		path[path_len] = 0;

		/* Activate per-dir-system-configuration defined in php.ini and stored into configuration_hash during startup */
		php_ini_activate_per_dir_config(path, path_len); /* Note: for global settings sake we check from root to path */

		/* Load and activate user ini files in path starting from DOCUMENT_ROOT */
		if (PG(user_ini_filename) && *PG(user_ini_filename)) {
			doc_root = FCGI_GETENV(request, "DOCUMENT_ROOT");
			/* DOCUMENT_ROOT should also be defined at this stage..but better check it anyway */
			if (doc_root) {
				doc_root_len = strlen(doc_root);
				if (doc_root_len > 0 && IS_SLASH(doc_root[doc_root_len - 1])) {
					--doc_root_len;
				}

				php_cgi_ini_activate_user_config(path, path_len, doc_root, doc_root_len);
			}
		}

		efree(path);
	}

	return SUCCESS;
}

static int sapi_cgi_activate(void) /* {{{ */
{
	return SUCCESS;
}
/* }}} */

static int sapi_cgi_deactivate(void) /* {{{ */
{
	/* flush only when SAPI was started. The reasons are:
		1. SAPI Deactivate is called from two places: module init and request shutdown
		2. When the first call occurs and the request is not set up, flush fails on FastCGI.
	*/
	if (SG(sapi_started)) {
		if (!parent && !fcgi_finish_request((fcgi_request*)SG(server_context), 0)) {
			php_handle_aborted_connection();
		}
	}
	return SUCCESS;
}
/* }}} */

static int php_cgi_startup(sapi_module_struct *sapi_module) /* {{{ */
{
	return php_module_startup(sapi_module, &cgi_module_entry);
}
/* }}} */

/* {{{ sapi_module_struct cgi_sapi_module */
static sapi_module_struct cgi_sapi_module = {
	"fpm-fcgi",						/* name */
	"FPM/FastCGI",					/* pretty name */

	php_cgi_startup,				/* startup */
	php_module_shutdown_wrapper,	/* shutdown */

	sapi_cgi_activate,				/* activate */
	sapi_cgi_deactivate,			/* deactivate */

	sapi_cgibin_ub_write,			/* unbuffered write */
	sapi_cgibin_flush,				/* flush */
	NULL,							/* get uid */
	sapi_cgibin_getenv,				/* getenv */

	php_error,						/* error handler */

	NULL,							/* header handler */
	sapi_cgi_send_headers,			/* send headers handler */
	NULL,							/* send header handler */

	sapi_cgi_read_post,				/* read POST data */
	sapi_cgi_read_cookies,			/* read Cookies */

	sapi_cgi_register_variables,	/* register server variables */
	sapi_cgi_log_message,			/* Log message */
	NULL,							/* Get request time */
	NULL,							/* Child terminate */

	STANDARD_SAPI_MODULE_PROPERTIES
};
/* }}} */

/* {{{ php_cgi_usage */
static void php_cgi_usage(char *argv0)
{
	char *prog;

	prog = strrchr(argv0, '/');
	if (prog) {
		prog++;
	} else {
		prog = "php";
	}

	php_printf(	"Usage: %s [-n] [-e] [-h] [-i] [-m] [-v] [-t] [-p <prefix>] [-g <pid>] [-c <file>] [-d foo[=bar]] [-y <file>] [-D] [-F [-O]]\n"
				"  -c <path>|<file> Look for php.ini file in this directory\n"
				"  -n               No php.ini file will be used\n"
				"  -d foo[=bar]     Define INI entry foo with value 'bar'\n"
				"  -e               Generate extended information for debugger/profiler\n"
				"  -h               This help\n"
				"  -i               PHP information\n"
				"  -m               Show compiled in modules\n"
				"  -v               Version number\n"
				"  -p, --prefix <dir>\n"
				"                   Specify alternative prefix path to FastCGI process manager (default: %s).\n"
				"  -g, --pid <file>\n"
				"                   Specify the PID file location.\n"
				"  -y, --fpm-config <file>\n"
				"                   Specify alternative path to FastCGI process manager config file.\n"
				"  -t, --test       Test FPM configuration and exit\n"
				"  -D, --daemonize  force to run in background, and ignore daemonize option from config file\n"
				"  -F, --nodaemonize\n"
				"                   force to stay in foreground, and ignore daemonize option from config file\n"
                                "  -O, --force-stderr\n"
                                "                   force output to stderr in nodaemonize even if stderr is not a TTY\n"
				"  -R, --allow-to-run-as-root\n"
				"                   Allow pool to run as root (disabled by default)\n",
				prog, PHP_PREFIX);
}
/* }}} */

/* {{{ is_valid_path
 *
 * some server configurations allow '..' to slip through in the
 * translated path.   We'll just refuse to handle such a path.
 */
static int is_valid_path(const char *path)
{
	const char *p;

	if (!path) {
		return 0;
	}
	p = strstr(path, "..");
	if (p) {
		if ((p == path || IS_SLASH(*(p-1))) &&
			(*(p+2) == 0 || IS_SLASH(*(p+2)))
		) {
			return 0;
		}
		while (1) {
			p = strstr(p+1, "..");
			if (!p) {
				break;
			}
			if (IS_SLASH(*(p-1)) &&
				(*(p+2) == 0 || IS_SLASH(*(p+2)))
			) {
					return 0;
			}
		}
	}
	return 1;
}
/* }}} */

/* {{{ init_request_info

  initializes request_info structure

  specifically in this section we handle proper translations
  for:

  PATH_INFO
	derived from the portion of the URI path following
	the script name but preceding any query data
	may be empty

  PATH_TRANSLATED
    derived by taking any path-info component of the
	request URI and performing any virtual-to-physical
	translation appropriate to map it onto the server's
	document repository structure

	empty if PATH_INFO is empty

	The env var PATH_TRANSLATED **IS DIFFERENT** than the
	request_info.path_translated variable, the latter should
	match SCRIPT_FILENAME instead.

  SCRIPT_NAME
    set to a URL path that could identify the CGI script
	rather than the interpreter.  PHP_SELF is set to this

  REQUEST_URI
    uri section following the domain:port part of a URI

  SCRIPT_FILENAME
    The virtual-to-physical translation of SCRIPT_NAME (as per
	PATH_TRANSLATED)

  These settings are documented at
  http://cgi-spec.golux.com/


  Based on the following URL request:

  http://localhost/info.php/test?a=b

  should produce, which btw is the same as if
  we were running under mod_cgi on apache (ie. not
  using ScriptAlias directives):

  PATH_INFO=/test
  PATH_TRANSLATED=/docroot/test
  SCRIPT_NAME=/info.php
  REQUEST_URI=/info.php/test?a=b
  SCRIPT_FILENAME=/docroot/info.php
  QUERY_STRING=a=b

  but what we get is (cgi/mod_fastcgi under apache):

  PATH_INFO=/info.php/test
  PATH_TRANSLATED=/docroot/info.php/test
  SCRIPT_NAME=/php/php-cgi  (from the Action setting I suppose)
  REQUEST_URI=/info.php/test?a=b
  SCRIPT_FILENAME=/path/to/php/bin/php-cgi  (Action setting translated)
  QUERY_STRING=a=b

  Comments in the code below refer to using the above URL in a request

 */
static void init_request_info(void)
{
	fcgi_request *request = (fcgi_request*) SG(server_context);
	char *env_script_filename = FCGI_GETENV(request, "SCRIPT_FILENAME");
	char *env_path_translated = FCGI_GETENV(request, "PATH_TRANSLATED");
	char *script_path_translated = env_script_filename;
	char *ini;
	int apache_was_here = 0;

	/* some broken servers do not have script_filename or argv0
	 * an example, IIS configured in some ways.  then they do more
	 * broken stuff and set path_translated to the cgi script location */
	if (!script_path_translated && env_path_translated) {
		script_path_translated = env_path_translated;
	}

	/* initialize the defaults */
	SG(request_info).path_translated = NULL;
	SG(request_info).request_method = FCGI_GETENV(request, "REQUEST_METHOD");
	SG(request_info).proto_num = 1000;
	SG(request_info).query_string = NULL;
	SG(request_info).request_uri = NULL;
	SG(request_info).content_type = NULL;
	SG(request_info).content_length = 0;
	SG(sapi_headers).http_response_code = 200;

	/* if script_path_translated is not set, then there is no point to carry on
	 * as the response is 404 and there is no further processing. */
	if (script_path_translated) {
		const char *auth;
		char *content_length = FCGI_GETENV(request, "CONTENT_LENGTH");
		char *content_type = FCGI_GETENV(request, "CONTENT_TYPE");
		char *env_path_info = FCGI_GETENV(request, "PATH_INFO");
		char *env_script_name = FCGI_GETENV(request, "SCRIPT_NAME");

		/* Hack for buggy IIS that sets incorrect PATH_INFO */
		char *env_server_software = FCGI_GETENV(request, "SERVER_SOFTWARE");
		if (env_server_software &&
			env_script_name &&
			env_path_info &&
			strncmp(env_server_software, "Microsoft-IIS", sizeof("Microsoft-IIS") - 1) == 0 &&
			strncmp(env_path_info, env_script_name, strlen(env_script_name)) == 0
		) {
			env_path_info = FCGI_PUTENV(request, "ORIG_PATH_INFO", env_path_info);
			env_path_info += strlen(env_script_name);
			if (*env_path_info == 0) {
				env_path_info = NULL;
			}
			env_path_info = FCGI_PUTENV(request, "PATH_INFO", env_path_info);
		}

#define APACHE_PROXY_FCGI_PREFIX "proxy:fcgi://"
#define APACHE_PROXY_BALANCER_PREFIX "proxy:balancer://"
		/* Fix proxy URLs in SCRIPT_FILENAME generated by Apache mod_proxy_fcgi and mod_proxy_balancer:
		 *     proxy:fcgi://localhost:9000/some-dir/info.php/test?foo=bar
		 *     proxy:balancer://localhost:9000/some-dir/info.php/test?foo=bar
		 * should be changed to:
		 *     /some-dir/info.php/test
		 * See: http://bugs.php.net/bug.php?id=54152
		 *      http://bugs.php.net/bug.php?id=62172
		 *      https://issues.apache.org/bugzilla/show_bug.cgi?id=50851
		 */
		if (env_script_filename &&
			strncasecmp(env_script_filename, APACHE_PROXY_FCGI_PREFIX, sizeof(APACHE_PROXY_FCGI_PREFIX) - 1) == 0) {
			/* advance to first character of hostname */
			char *p = env_script_filename + (sizeof(APACHE_PROXY_FCGI_PREFIX) - 1);
			while (*p != '\0' && *p != '/') {
				p++;	/* move past hostname and port */
			}
			if (*p != '\0') {
				/* Copy path portion in place to avoid memory leak.  Note
				 * that this also affects what script_path_translated points
				 * to. */
				memmove(env_script_filename, p, strlen(p) + 1);
				apache_was_here = 1;
			}
			/* ignore query string if sent by Apache (RewriteRule) */
			p = strchr(env_script_filename, '?');
			if (p) {
				*p =0;
			}
		}

		if (env_script_filename &&
			strncasecmp(env_script_filename, APACHE_PROXY_BALANCER_PREFIX, sizeof(APACHE_PROXY_BALANCER_PREFIX) - 1) == 0) {
			/* advance to first character of hostname */
			char *p = env_script_filename + (sizeof(APACHE_PROXY_BALANCER_PREFIX) - 1);
			while (*p != '\0' && *p != '/') {
				p++;	/* move past hostname and port */
			}
			if (*p != '\0') {
				/* Copy path portion in place to avoid memory leak.  Note
				 * that this also affects what script_path_translated points
				 * to. */
				memmove(env_script_filename, p, strlen(p) + 1);
				apache_was_here = 1;
			}
			/* ignore query string if sent by Apache (RewriteRule) */
			p = strchr(env_script_filename, '?');
			if (p) {
				*p =0;
			}
		}

		if (apache_was_here && !CGIG(fcgi_script_path_encoded)) {
			php_raw_url_decode(env_script_filename, strlen(env_script_filename));
		}

		if (CGIG(fix_pathinfo)) {
			struct stat st;
			char *real_path = NULL;
			char *env_redirect_url = FCGI_GETENV(request, "REDIRECT_URL");
			char *env_document_root = FCGI_GETENV(request, "DOCUMENT_ROOT");
			char *orig_path_translated = env_path_translated;
			char *orig_path_info = env_path_info;
			char *orig_script_name = env_script_name;
			char *orig_script_filename = env_script_filename;
			int script_path_translated_len;

			if (!env_document_root && PG(doc_root)) {
				env_document_root = FCGI_PUTENV(request, "DOCUMENT_ROOT", ZSTR_VAL(PG(doc_root)));
			}

			if (!apache_was_here && env_path_translated != NULL && env_redirect_url != NULL &&
			    env_path_translated != script_path_translated &&
			    strcmp(env_path_translated, script_path_translated) != 0) {
				/*
				 * pretty much apache specific.  If we have a redirect_url
				 * then our script_filename and script_name point to the
				 * php executable
				 * we don't want to do this for the new mod_proxy_fcgi approach,
				 * where redirect_url may also exist but the below will break
				 * with rewrites to PATH_INFO, hence the !apache_was_here check
				 */
				script_path_translated = env_path_translated;
				/* we correct SCRIPT_NAME now in case we don't have PATH_INFO */
				env_script_name = env_redirect_url;
			}

#ifdef __riscos__
			/* Convert path to unix format*/
			__riscosify_control |= __RISCOSIFY_DONT_CHECK_DIR;
			script_path_translated = __unixify(script_path_translated, 0, NULL, 1, 0);
#endif

			/*
			 * if the file doesn't exist, try to extract PATH_INFO out
			 * of it by stat'ing back through the '/'
			 * this fixes url's like /info.php/test
			 */
			if (script_path_translated &&
				(script_path_translated_len = strlen(script_path_translated)) > 0 &&
				(script_path_translated[script_path_translated_len-1] == '/' ||
				(real_path = tsrm_realpath(script_path_translated, NULL)) == NULL)
			) {
				char *pt = estrndup(script_path_translated, script_path_translated_len);
				int len = script_path_translated_len;
				char *ptr;

				if (pt) {
					while ((ptr = strrchr(pt, '/')) || (ptr = strrchr(pt, '\\'))) {
						*ptr = 0;
						if (stat(pt, &st) == 0 && S_ISREG(st.st_mode)) {
							/*
							 * okay, we found the base script!
							 * work out how many chars we had to strip off;
							 * then we can modify PATH_INFO
							 * accordingly
							 *
							 * we now have the makings of
							 * PATH_INFO=/test
							 * SCRIPT_FILENAME=/docroot/info.php
							 *
							 * we now need to figure out what docroot is.
							 * if DOCUMENT_ROOT is set, this is easy, otherwise,
							 * we have to play the game of hide and seek to figure
							 * out what SCRIPT_NAME should be
							 */
							int ptlen = strlen(pt);
							int slen = len - ptlen;
							int pilen = env_path_info ? strlen(env_path_info) : 0;
							int tflag = 0;
							char *path_info;
							if (apache_was_here) {
								/* recall that PATH_INFO won't exist */
								path_info = script_path_translated + ptlen;
								tflag = (slen != 0 && (!orig_path_info || strcmp(orig_path_info, path_info) != 0));
							} else {
								path_info = (env_path_info && pilen > slen) ? env_path_info + pilen - slen : NULL;
								tflag = path_info && (orig_path_info != path_info);
							}

							if (tflag) {
								char *decoded_path_info = NULL;
								if (orig_path_info) {
									char old;

									FCGI_PUTENV(request, "ORIG_PATH_INFO", orig_path_info);
									old = path_info[0];
									path_info[0] = 0;
									if (!orig_script_name ||
										strcmp(orig_script_name, env_path_info) != 0) {
										if (orig_script_name) {
											FCGI_PUTENV(request, "ORIG_SCRIPT_NAME", orig_script_name);
										}
										SG(request_info).request_uri = FCGI_PUTENV(request, "SCRIPT_NAME", env_path_info);
									} else {
										SG(request_info).request_uri = orig_script_name;
									}
									path_info[0] = old;
								} else if (apache_was_here && env_script_name) {
									/* Using mod_proxy_fcgi and ProxyPass, apache cannot set PATH_INFO
									 * As we can extract PATH_INFO from PATH_TRANSLATED
									 * it is probably also in SCRIPT_NAME and need to be removed
									 */
									size_t decoded_path_info_len = 0;
									if (CGIG(fcgi_script_path_encoded) && strchr(path_info, '%')) {
										decoded_path_info = estrdup(path_info);
										decoded_path_info_len = php_raw_url_decode(decoded_path_info, strlen(path_info));
									}
									size_t snlen = strlen(env_script_name);
									size_t env_script_file_info_start = 0;
									if (
										(
											snlen > slen &&
											!strcmp(env_script_name + (env_script_file_info_start = snlen - slen), path_info)
										) ||
										(
											decoded_path_info &&
											snlen > decoded_path_info_len &&
											!strcmp(env_script_name + (env_script_file_info_start = snlen - decoded_path_info_len), decoded_path_info)
										)
									) {
										FCGI_PUTENV(request, "ORIG_SCRIPT_NAME", orig_script_name);
										env_script_name[env_script_file_info_start] = 0;
										SG(request_info).request_uri = FCGI_PUTENV(request, "SCRIPT_NAME", env_script_name);
									}
								}
								if (decoded_path_info) {
									env_path_info = FCGI_PUTENV(request, "PATH_INFO", decoded_path_info);
									efree(decoded_path_info);
								} else {
									env_path_info = FCGI_PUTENV(request, "PATH_INFO", path_info);
								}
							}
							if (!orig_script_filename ||
								strcmp(orig_script_filename, pt) != 0) {
								if (orig_script_filename) {
									FCGI_PUTENV(request, "ORIG_SCRIPT_FILENAME", orig_script_filename);
								}
								script_path_translated = FCGI_PUTENV(request, "SCRIPT_FILENAME", pt);
							}

							/* figure out docroot
							 * SCRIPT_FILENAME minus SCRIPT_NAME
							 */
							if (env_document_root) {
								int l = strlen(env_document_root);
								int path_translated_len = 0;
								char *path_translated = NULL;

								if (l && env_document_root[l - 1] == '/') {
									--l;
								}

								/* we have docroot, so we should have:
								 * DOCUMENT_ROOT=/docroot
								 * SCRIPT_FILENAME=/docroot/info.php
								 */

								/* PATH_TRANSLATED = DOCUMENT_ROOT + PATH_INFO */
								path_translated_len = l + (env_path_info ? strlen(env_path_info) : 0);
								path_translated = zend_cstr_concat(
									env_document_root, l,
									env_path_info, path_translated_len - l);
								if (orig_path_translated) {
									FCGI_PUTENV(request, "ORIG_PATH_TRANSLATED", orig_path_translated);
								}
								env_path_translated = FCGI_PUTENV(request, "PATH_TRANSLATED", path_translated);
								efree(path_translated);
							} else if (	env_script_name &&
										strstr(pt, env_script_name)
							) {
								/* PATH_TRANSLATED = PATH_TRANSLATED - SCRIPT_NAME + PATH_INFO */
								int ptlen = strlen(pt) - strlen(env_script_name);
								int path_translated_len = ptlen + (env_path_info ? strlen(env_path_info) : 0);
								char *path_translated = NULL;

								path_translated = zend_cstr_concat(
									pt, ptlen,
									env_path_info, path_translated_len - ptlen);
								if (orig_path_translated) {
									FCGI_PUTENV(request, "ORIG_PATH_TRANSLATED", orig_path_translated);
								}
								env_path_translated = FCGI_PUTENV(request, "PATH_TRANSLATED", path_translated);
								efree(path_translated);
							}
							break;
						}
					}
				} else {
					ptr = NULL;
				}
				if (!ptr) {
					/*
					 * if we stripped out all the '/' and still didn't find
					 * a valid path... we will fail, badly. of course we would
					 * have failed anyway... we output 'no input file' now.
					 */
					if (orig_script_filename) {
						FCGI_PUTENV(request, "ORIG_SCRIPT_FILENAME", orig_script_filename);
					}
					script_path_translated = FCGI_PUTENV(request, "SCRIPT_FILENAME", NULL);
					SG(sapi_headers).http_response_code = 404;
				}
				if (!SG(request_info).request_uri) {
					if (!orig_script_name ||
						strcmp(orig_script_name, env_script_name) != 0) {
						if (orig_script_name) {
							FCGI_PUTENV(request, "ORIG_SCRIPT_NAME", orig_script_name);
						}
						SG(request_info).request_uri = FCGI_PUTENV(request, "SCRIPT_NAME", env_script_name);
					} else {
						SG(request_info).request_uri = orig_script_name;
					}
				}
				if (pt) {
					efree(pt);
				}
			} else {
				/* make sure original values are remembered in ORIG_ copies if we've changed them */
				if (!orig_script_filename ||
					(script_path_translated != orig_script_filename &&
					strcmp(script_path_translated, orig_script_filename) != 0)) {
					if (orig_script_filename) {
						FCGI_PUTENV(request, "ORIG_SCRIPT_FILENAME", orig_script_filename);
					}
					script_path_translated = FCGI_PUTENV(request, "SCRIPT_FILENAME", script_path_translated);
				}
				if (!apache_was_here && env_redirect_url) {
					/* if we used PATH_TRANSLATED to work around Apache mod_fastcgi (but not mod_proxy_fcgi,
					 * hence !apache_was_here) weirdness, strip info accordingly */
					if (orig_path_info) {
						FCGI_PUTENV(request, "ORIG_PATH_INFO", orig_path_info);
						FCGI_PUTENV(request, "PATH_INFO", NULL);
					}
					if (orig_path_translated) {
						FCGI_PUTENV(request, "ORIG_PATH_TRANSLATED", orig_path_translated);
						FCGI_PUTENV(request, "PATH_TRANSLATED", NULL);
					}
				}
				if (env_script_name != orig_script_name) {
					if (orig_script_name) {
						FCGI_PUTENV(request, "ORIG_SCRIPT_NAME", orig_script_name);
					}
					SG(request_info).request_uri = FCGI_PUTENV(request, "SCRIPT_NAME", env_script_name);
				} else {
					SG(request_info).request_uri = env_script_name;
				}
				efree(real_path);
			}
		} else {
			/* pre 4.3 behaviour, shouldn't be used but provides BC */
			if (env_path_info) {
				SG(request_info).request_uri = env_path_info;
			} else {
				SG(request_info).request_uri = env_script_name;
			}
			if (!CGIG(discard_path) && env_path_translated) {
				script_path_translated = env_path_translated;
			}
		}

		if (is_valid_path(script_path_translated)) {
			SG(request_info).path_translated = estrdup(script_path_translated);
		}

		/* FIXME - Work out proto_num here */
		SG(request_info).query_string = FCGI_GETENV(request, "QUERY_STRING");
		SG(request_info).content_type = (content_type ? content_type : "" );
		SG(request_info).content_length = (content_length ? atol(content_length) : 0);

		/* The CGI RFC allows servers to pass on unvalidated Authorization data */
		auth = FCGI_GETENV(request, "HTTP_AUTHORIZATION");
		php_handle_auth_data(auth);
	}

	/* INI stuff */
	ini = FCGI_GETENV(request, "PHP_VALUE");
	if (ini) {
		int mode = ZEND_INI_USER;
		char *tmp;
		spprintf(&tmp, 0, "%s\n", ini);
		zend_parse_ini_string(tmp, 1, ZEND_INI_SCANNER_NORMAL, (zend_ini_parser_cb_t)fastcgi_ini_parser, &mode);
		efree(tmp);
	}

	ini = FCGI_GETENV(request, "PHP_ADMIN_VALUE");
	if (ini) {
		int mode = ZEND_INI_SYSTEM;
		char *tmp;
		spprintf(&tmp, 0, "%s\n", ini);
		zend_parse_ini_string(tmp, 1, ZEND_INI_SCANNER_NORMAL, (zend_ini_parser_cb_t)fastcgi_ini_parser, &mode);
		efree(tmp);
	}
}
/* }}} */

static void fpm_request_accepting_hook(fcgi_request *request, void *arg)
{
	(void) arg;
	fpm_request_accepting_for(request);
}

static void fpm_request_reading_headers_hook(fcgi_request *request, void *arg)
{
	(void) arg;
	fpm_request_reading_headers_for(request);
}

static void fpm_request_finished_hook(fcgi_request *request, void *arg)
{
	(void) arg;
	fpm_request_finished_for(request);
}

static fcgi_request *fpm_init_request(int listen_fd) /* {{{ */ {
	return fcgi_init_request_ex(listen_fd,
		fpm_request_accepting_hook,
		fpm_request_reading_headers_hook,
		fpm_request_finished_hook,
		NULL);
}
/* }}} */

static void fastcgi_ini_parser(zval *arg1, zval *arg2, zval *arg3, int callback_type, void *arg) /* {{{ */
{
	int *mode = (int *)arg;
	char *key;
	char *value = NULL;
	struct key_value_s kv;

	if (!mode || !arg1) return;

	if (callback_type != ZEND_INI_PARSER_ENTRY) {
		zlog(ZLOG_ERROR, "Passing INI directive through FastCGI: only classic entries are allowed");
		return;
	}

	key = Z_STRVAL_P(arg1);

	if (!key || strlen(key) < 1) {
		zlog(ZLOG_ERROR, "Passing INI directive through FastCGI: empty key");
		return;
	}

	if (arg2) {
		value = Z_STRVAL_P(arg2);
	}

	if (!value) {
		zlog(ZLOG_ERROR, "Passing INI directive through FastCGI: empty value for key '%s'", key);
		return;
	}

	kv.key = key;
	kv.value = value;
	kv.next = NULL;
	if (fpm_php_apply_defines_ex(&kv, *mode) == -1) {
		zlog(ZLOG_ERROR, "Passing INI directive through FastCGI: unable to set '%s'", key);
	}
}
/* }}} */

PHP_INI_BEGIN()
	STD_PHP_INI_BOOLEAN("cgi.rfc2616_headers",         "0",  PHP_INI_ALL,    OnUpdateBool,   rfc2616_headers, php_cgi_globals_struct, php_cgi_globals)
	STD_PHP_INI_BOOLEAN("cgi.nph",                     "0",  PHP_INI_ALL,    OnUpdateBool,   nph, php_cgi_globals_struct, php_cgi_globals)
	STD_PHP_INI_BOOLEAN("cgi.fix_pathinfo",            "1",  PHP_INI_SYSTEM, OnUpdateBool,   fix_pathinfo, php_cgi_globals_struct, php_cgi_globals)
	STD_PHP_INI_BOOLEAN("cgi.discard_path",            "0",  PHP_INI_SYSTEM, OnUpdateBool,   discard_path, php_cgi_globals_struct, php_cgi_globals)
	STD_PHP_INI_BOOLEAN("fastcgi.script_path_encoded", "1",  PHP_INI_SYSTEM, OnUpdateBool,   fcgi_script_path_encoded, php_cgi_globals_struct, php_cgi_globals)
	STD_PHP_INI_BOOLEAN("fastcgi.logging",             "1",  PHP_INI_SYSTEM, OnUpdateBool,   fcgi_logging, php_cgi_globals_struct, php_cgi_globals)
	STD_PHP_INI_ENTRY("fastcgi.error_header",          NULL, PHP_INI_SYSTEM, OnUpdateString, error_header, php_cgi_globals_struct, php_cgi_globals)
	STD_PHP_INI_ENTRY("fpm.config",                    NULL, PHP_INI_SYSTEM, OnUpdateString, fpm_config, php_cgi_globals_struct, php_cgi_globals)
PHP_INI_END()

/* {{{ php_cgi_globals_ctor */
static void php_cgi_globals_ctor(php_cgi_globals_struct *php_cgi_globals)
{
	php_cgi_globals->rfc2616_headers = 0;
	php_cgi_globals->nph = 0;
	php_cgi_globals->fix_pathinfo = 1;
	php_cgi_globals->discard_path = 0;
	php_cgi_globals->fcgi_script_path_encoded = 1;
	php_cgi_globals->fcgi_logging = 1;
	zend_hash_init(&php_cgi_globals->user_config_cache, 0, NULL, user_config_cache_entry_dtor, 1);
	php_cgi_globals->error_header = NULL;
	php_cgi_globals->fpm_config = NULL;
}
/* }}} */

/* {{{ PHP_MINIT_FUNCTION */
static PHP_MINIT_FUNCTION(cgi)
{
#ifdef ZTS
	ts_allocate_id(&php_cgi_globals_id, sizeof(php_cgi_globals_struct), (ts_allocate_ctor) php_cgi_globals_ctor, NULL);
#else
	php_cgi_globals_ctor(&php_cgi_globals);
#endif
	REGISTER_INI_ENTRIES();
	return SUCCESS;
}
/* }}} */

/* {{{ PHP_MSHUTDOWN_FUNCTION */
static PHP_MSHUTDOWN_FUNCTION(cgi)
{
	zend_hash_destroy(&CGIG(user_config_cache));

	UNREGISTER_INI_ENTRIES();
	return SUCCESS;
}
/* }}} */

/* {{{ PHP_MINFO_FUNCTION */
static PHP_MINFO_FUNCTION(cgi)
{
	php_info_print_table_start();
	php_info_print_table_row(2, "php-fpm", "active");
	php_info_print_table_end();

	DISPLAY_INI_ENTRIES();
}
/* }}} */

PHP_FUNCTION(fastcgi_finish_request) /* {{{ */
{
	fcgi_request *request = (fcgi_request*) SG(server_context);

	ZEND_PARSE_PARAMETERS_NONE();

	if (!fcgi_is_closed(request)) {
		php_output_end_all();
		php_header();

		fcgi_end(request);
		fcgi_close(request, 0, 0);
		RETURN_TRUE;
	}

	RETURN_FALSE;

}
/* }}} */

PHP_FUNCTION(apache_request_headers) /* {{{ */
{
	fcgi_request *request;

	ZEND_PARSE_PARAMETERS_NONE();

	array_init(return_value);
	if ((request = (fcgi_request*) SG(server_context))) {
		fcgi_loadenv(request, sapi_add_request_header, return_value);
	}
} /* }}} */

/* {{{ Returns the status of the fastcgi process manager */
PHP_FUNCTION(fpm_get_status) /* {{{ */
{
	ZEND_PARSE_PARAMETERS_NONE();

	if (fpm_status_export_to_zval(return_value)) {
		RETURN_FALSE;
	}
}
/* }}} */

static zend_module_entry cgi_module_entry = {
	STANDARD_MODULE_HEADER,
	"cgi-fcgi",
	ext_functions,
	PHP_MINIT(cgi),
	PHP_MSHUTDOWN(cgi),
	NULL,
	NULL,
	PHP_MINFO(cgi),
	PHP_VERSION,
	STANDARD_MODULE_PROPERTIES
};

#ifdef PHP_COROUTINE
#define FPM_CORO_MAX_PENDING_CONNECTIONS 2
/* Compile-time bound of a connection slot pool: pending transports plus as many active connections as the
 * highest pm.max_coroutines allows. This is only the size of the embedded storage; a pool's real capacity is
 * set at run time by fpm_coro_slot_pool_init() (2 pending + the pool's pm.max_coroutines active slots), so
 * loops and bounds must use fpm_coro_slot_pool.slot_count / max_active, never these constants. */
#define FPM_CORO_MAX_ACTIVE_CONNECTIONS_BOUND FPM_MAX_COROUTINES
#define FPM_CORO_CONNECTION_SLOT_COUNT (FPM_CORO_MAX_PENDING_CONNECTIONS + FPM_CORO_MAX_ACTIVE_CONNECTIONS_BOUND)
/* Active slots of the stack-built pools in selftests. */
#define FPM_CORO_SELFTEST_MAX_ACTIVE FPM_SCOREBOARD_REQUEST_SLOTS_MIN
#define FPM_CORO_MANAGEMENT_RECORD_YIELD_BUDGET 16
#define FPM_CORO_KEEPALIVE_REQUEST_YIELD_BUDGET 16

typedef enum {
	FPM_CORO_SLOT_FREE,
	FPM_CORO_SLOT_PENDING,
	FPM_CORO_SLOT_ACTIVE
} fpm_coro_slot_state;

typedef struct {
	unsigned int index;
	unsigned long generation;
} fpm_coro_slot_token;

typedef struct fpm_coro_server_s fpm_coro_server;

#if defined(PHP_COROUTINE) && ZEND_DEBUG
static unsigned int fpm_coro_context_slot_selftest(void);
#endif
static int fpm_coro_keepalive_wait_decision(int connection_ready, unsigned int pending_count);
static bool fpm_coro_listener_events_are_terminal(uint32_t revents);

typedef struct {
	fpm_coro_server *server;
	fpm_coro_slot_token token;
} fpm_coro_connection_context;

typedef struct {
	fpm_coro_slot_state state;
	unsigned long generation;
	unsigned long sequence;
	fcgi_transport *transport;
	fcgi_request *request;
	bool request_active;
	fpm_coro_connection_context context;
} fpm_coro_connection_slot;

typedef struct {
	fpm_coro_connection_slot slots[FPM_CORO_CONNECTION_SLOT_COUNT];
	unsigned int slot_count;   /* usable entries in slots[]: FPM_CORO_MAX_PENDING_CONNECTIONS + max_active */
	unsigned int max_active;   /* pm.max_coroutines of the pool this pool serves */
	unsigned int pending_count;
	unsigned int active_count;
	unsigned long next_sequence;
} fpm_coro_slot_pool;

static void fpm_coro_slot_pool_init(fpm_coro_slot_pool *pool, unsigned int max_active)
{
	memset(pool, 0, sizeof(*pool));
	pool->max_active = max_active;
	pool->slot_count = FPM_CORO_MAX_PENDING_CONNECTIONS + max_active;
}

static int fpm_coro_slot_enqueue(fpm_coro_slot_pool *pool, fpm_coro_slot_token *token);
static int fpm_coro_slot_activate_next(fpm_coro_slot_pool *pool, fpm_coro_slot_token *token);
static int fpm_coro_slot_set_transport(fpm_coro_slot_pool *pool, fpm_coro_slot_token token, fcgi_transport *transport);
static fcgi_transport *fpm_coro_slot_take_transport(fpm_coro_slot_pool *pool, fpm_coro_slot_token token);
static int fpm_coro_slot_release(fpm_coro_slot_pool *pool, fpm_coro_slot_token token);
#endif

#if defined(PHP_COROUTINE) && ZEND_DEBUG
/* Debug-only integration self-test for the real php-fpm executable: verify main-executable TLS context
 * switching, the new nonblocking FastCGI accept/read API, and libc-hooked coroutine scheduling. Triggered
 * by PHP_CORO_FPM_SELFTEST; it returns before fpm_init(), so normal startup and the configured listener are
 * untouched. */

static void (*php_coro_selftest_saved_interrupt)(zend_execute_data *execute_data);
static unsigned int php_coro_selftest_interrupt_chain_calls;

static void php_coro_selftest_interrupt_chain(zend_execute_data *execute_data)
{
	php_coro_selftest_interrupt_chain_calls++;
	if (php_coro_selftest_saved_interrupt) {
		php_coro_selftest_saved_interrupt(execute_data);
	}
}

typedef struct {
	const char *id;
	int ok;
	int body_fd_ok;
	int trace_ok;
	int interrupt_trace_ok;
	fpm_request_trace_snapshot trace_snapshot;
	fpm_request_trace_snapshot interrupt_snapshot;
} php_coro_selftest_job;

static double php_coro_selftest_now_ms(void)
{
	struct timeval tv;
	gettimeofday(&tv, NULL);
	return (double) tv.tv_sec * 1000.0 + (double) tv.tv_usec / 1000.0;
}

static int php_coro_fpm_selftest_fastcgi(int *peer_ok, int *log_state_ok)
{
	int listener = -1, client = -1, client2 = -1, stage = 1;
	fcgi_request *req = NULL, *req2 = NULL;
	struct sockaddr_in addr = {0}, client_addr = {0};
	socklen_t addr_len = sizeof(addr);
	if (peer_ok) *peer_ok = 0;
	if (log_state_ok) *log_state_ok = 0;
	const unsigned char records[] = {
		1, 1, 0, 1, 0, 8, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0,
		1, 4, 0, 1, 0, 0, 0, 0
	};

	listener = socket(AF_INET, SOCK_STREAM, 0);
	if (listener < 0) goto done;
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (bind(listener, (struct sockaddr *) &addr, sizeof(addr)) < 0 || listen(listener, 1) < 0
		|| getsockname(listener, (struct sockaddr *) &addr, &addr_len) < 0) {
		stage = 2;
		goto done;
	}
	req = fcgi_init_request(listener, NULL, NULL, NULL);
	if (!req) {
		stage = 3;
		goto done;
	}
	if (fcgi_accept_conn(req) != -1 || errno != EINVAL) {
		stage = 4;
		goto done;
	}
	int flags = fcntl(listener, F_GETFL, 0);
	if (flags < 0 || fcntl(listener, F_SETFL, flags | O_NONBLOCK) < 0) {
		stage = 5;
		goto done;
	}
	if (fcgi_accept_conn(req) != 0) {
		stage = 6;
		goto done;
	}
	client = socket(AF_INET, SOCK_STREAM, 0);
	if (client < 0 || connect(client, (struct sockaddr *) &addr, sizeof(addr)) < 0) {
		stage = 7;
		goto done;
	}
	for (size_t sent = 0; sent < sizeof(records); ) {
		ssize_t n = send(client, records + sent, sizeof(records) - sent, 0);
		if (n <= 0) {
			stage = 8;
			goto done;
		}
		sent += (size_t) n;
	}
	if (fcgi_accept_conn(req) != 1) {
		stage = 9;
		goto done;
	}
	if (fcgi_read_request(req) != 1) {
		stage = 10;
		goto done;
	}
	char *role = fcgi_getenv(req, "FCGI_ROLE", (int) sizeof("FCGI_ROLE") - 1);
	if (!role || strcmp(role, "RESPONDER")) {
		stage = 11;
		goto done;
	}

	req2 = fcgi_init_request(listener, NULL, NULL, NULL);
	client2 = socket(AF_INET, SOCK_STREAM, 0);
	if (!req2 || client2 < 0) {
		stage = 12;
		goto done;
	}
	client_addr.sin_family = AF_INET;
	if (inet_pton(AF_INET, "127.0.0.2", &client_addr.sin_addr) != 1
		|| bind(client2, (struct sockaddr *) &client_addr, sizeof(client_addr)) < 0
		|| connect(client2, (struct sockaddr *) &addr, sizeof(addr)) < 0
		|| fcgi_accept_conn(req2) != 1) {
		stage = 13;
		goto done;
	}
	const char *ip1 = fcgi_get_client_ip(req);
	const char *ip2 = fcgi_get_client_ip(req2);
	if (!ip1 || !ip2 || strcmp(ip1, "127.0.0.1") || strcmp(ip2, "127.0.0.2")) {
		stage = 14;
		goto done;
	}
	if (peer_ok) *peer_ok = 1;
	fcgi_request_set_log_started(req, 1);
	int independent_log_state = fcgi_request_log_started(req) && !fcgi_request_log_started(req2);
	fcgi_request_set_log_started(req2, 1);
	independent_log_state = independent_log_state && fcgi_request_log_started(req) && fcgi_request_log_started(req2);
	fcgi_request_set_log_started(req, 0);
	independent_log_state = independent_log_state && !fcgi_request_log_started(req) && fcgi_request_log_started(req2);
	if (log_state_ok) *log_state_ok = independent_log_state;
	stage = 0;

done:
	if (req2) {
		fcgi_close(req2, 1, 1);
		fcgi_destroy_request(req2);
	}
	if (req) {
		fcgi_close(req, 1, 1);
		fcgi_destroy_request(req);
	}
	if (client2 >= 0) close(client2);
	if (client >= 0) close(client);
	if (listener >= 0) close(listener);
	return stage;
}

static unsigned int php_coro_fpm_selftest_slot_transport(void)
{
	fpm_coro_slot_pool pool;
	fpm_coro_slot_token token = {0}, stale_token;
	fcgi_transport *transport = NULL, *expected_transport = NULL, *taken_transport = NULL;
	struct sockaddr_in address = {0};
	socklen_t address_length = sizeof(address);
	unsigned int result = 0;
	int listener = -1, client = -1, flags;

	fpm_coro_slot_pool_init(&pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
	listener = socket(AF_INET, SOCK_STREAM, 0);
	if (listener < 0) {
		goto done;
	}
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (bind(listener, (struct sockaddr *) &address, sizeof(address)) < 0
		|| listen(listener, 1) < 0
		|| getsockname(listener, (struct sockaddr *) &address, &address_length) < 0) {
		goto done;
	}
	flags = fcntl(listener, F_GETFL, 0);
	if (flags < 0 || fcntl(listener, F_SETFL, flags | O_NONBLOCK) < 0) {
		goto done;
	}
	client = socket(AF_INET, SOCK_STREAM, 0);
	if (client < 0 || connect(client, (struct sockaddr *) &address, sizeof(address)) < 0
		|| fcgi_accept_transport(listener, &transport) != 1 || !transport) {
		goto done;
	}
	if (!fpm_coro_slot_enqueue(&pool, &token)) {
		goto done;
	}
	expected_transport = transport;
	pool.pending_count = 0;
	if (!fpm_coro_slot_set_transport(&pool, token, expected_transport)
		&& !pool.slots[token.index].transport && pool.pending_count == 0
		&& transport == expected_transport) {
		result |= 1u << 6;
	}
	pool.pending_count = 1;
	if (!fpm_coro_slot_set_transport(&pool, token, transport)
		|| pool.slots[token.index].transport != expected_transport) {
		goto done;
	}
	result |= 1u << 0;
	transport = NULL;

	stale_token = token;
	stale_token.generation--;
	if (!fpm_coro_slot_take_transport(&pool, stale_token)
		&& pool.slots[token.index].transport == expected_transport) {
		result |= 1u << 1;
	}
	if (!fpm_coro_slot_set_transport(&pool, token, expected_transport)
		&& pool.slots[token.index].transport == expected_transport && pool.pending_count == 1) {
		result |= 1u << 2;
	}
	if (!fpm_coro_slot_release(&pool, token)
		&& pool.slots[token.index].state == FPM_CORO_SLOT_PENDING
		&& pool.slots[token.index].transport == expected_transport && pool.pending_count == 1) {
		result |= 1u << 3;
	}

	pool.pending_count = 0;
	taken_transport = fpm_coro_slot_take_transport(&pool, token);
	if (taken_transport == expected_transport && !pool.slots[token.index].transport
		&& !fpm_coro_slot_take_transport(&pool, token)) {
		result |= 1u << 4;
		result |= 1u << 7;
	}
	if (!fpm_coro_slot_release(&pool, token)
		&& pool.slots[token.index].state == FPM_CORO_SLOT_PENDING
		&& !pool.slots[token.index].transport && pool.pending_count == 0) {
		result |= 1u << 8;
	}
	pool.pending_count = 1;
	if (taken_transport) {
		fcgi_transport_close(taken_transport);
		taken_transport = NULL;
		expected_transport = NULL;
	}
	if (fpm_coro_slot_release(&pool, token)
		&& pool.slots[token.index].state == FPM_CORO_SLOT_FREE
		&& pool.pending_count == 0 && pool.active_count == 0) {
		result |= 1u << 5;
	}

done:
	if (transport) {
		fcgi_transport_close(transport);
	}
	if (token.index < FPM_CORO_CONNECTION_SLOT_COUNT && pool.slots[token.index].transport) {
		fcgi_transport_close(pool.slots[token.index].transport);
		pool.slots[token.index].transport = NULL;
	}
	if (client >= 0) {
		close(client);
	}
	if (listener >= 0) {
		close(listener);
	}
	return result;
}

static void php_coro_selftest_worker(void *arg)
{
	php_coro_selftest_job *j = arg;
	char code[64], leaf_name[64], caller_name[64];
	zend_function leaf_function = {0}, caller_function = {0};
	zend_execute_data leaf_frame = {0}, caller_frame = {0};
	zend_op leaf_op = {0}, caller_op = {0};
	zend_execute_data *saved_execute_data;
	zend_string *leaf_string, *caller_string, *filename_string;

	if (php_request_startup() == FAILURE) {
		return;
	}
	SG(headers_sent) = true;
	SG(request_info).no_headers = 1;
	int old_body_fd = request_body_fd;
	int expected_body_fd = !strcmp(j->id, "R1") ? 101 : 202;
	request_body_fd = expected_body_fd;
	snprintf(code, sizeof(code), "$who='%s';", j->id);
	zend_eval_string(code, NULL, "fpm_selftest");
	usleep(150000);

	zval *who = zend_hash_str_find(&EG(symbol_table), "who", sizeof("who") - 1);
	j->ok = who && Z_TYPE_P(who) == IS_STRING && !strcmp(Z_STRVAL_P(who), j->id);
	j->body_fd_ok = request_body_fd == expected_body_fd;

	snprintf(leaf_name, sizeof(leaf_name), "trace_leaf_%s", j->id);
	snprintf(caller_name, sizeof(caller_name), "trace_caller_%s", j->id);
	leaf_string = zend_string_init(leaf_name, strlen(leaf_name), 0);
	caller_string = zend_string_init(caller_name, strlen(caller_name), 0);
	filename_string = zend_string_init("fpm_coroutine_trace_selftest.php", sizeof("fpm_coroutine_trace_selftest.php") - 1, 0);
	leaf_function.type = ZEND_USER_FUNCTION;
	leaf_function.op_array.function_name = leaf_string;
	leaf_function.op_array.filename = filename_string;
	caller_function.type = ZEND_USER_FUNCTION;
	caller_function.op_array.function_name = caller_string;
	caller_function.op_array.filename = filename_string;
	leaf_op.lineno = expected_body_fd == 101 ? 111 : 222;
	caller_op.lineno = expected_body_fd == 101 ? 110 : 221;
	leaf_frame.func = &leaf_function;
	leaf_frame.opline = &leaf_op;
	leaf_frame.prev_execute_data = &caller_frame;
	caller_frame.func = &caller_function;
	caller_frame.opline = &caller_op;
	saved_execute_data = EG(current_execute_data);
	EG(current_execute_data) = &leaf_frame;
	int trace_result = fpm_request_capture_trace_snapshot(&j->trace_snapshot, expected_body_fd == 101 ? 101 : 202);
	EG(current_execute_data) = saved_execute_data;
	j->trace_ok = trace_result > 0 && j->trace_snapshot.frame_count == 2
		&& j->trace_snapshot.request_key == (expected_body_fd == 101 ? 101 : 202)
		&& !j->trace_snapshot.truncated
		&& !strcmp(j->trace_snapshot.frames[0].function, leaf_name)
		&& !strcmp(j->trace_snapshot.frames[1].function, caller_name)
		&& j->trace_snapshot.frames[0].line == leaf_op.lineno
		&& !strcmp(j->trace_snapshot.frames[0].filename, "fpm_coroutine_trace_selftest.php");
	zend_string_release(leaf_string);
	zend_string_release(caller_string);
	zend_string_release(filename_string);
	request_body_fd = old_body_fd;

	j->interrupt_trace_ok = fpm_request_trace_interrupt_selftest(
		&j->interrupt_snapshot, expected_body_fd == 101 ? 101 : 202);
	php_request_shutdown((void *) 0);
}

static int php_coro_fpm_selftest(void)
{
	int checks = 0, fails = 0;
	fpm_coro_slot_pool slot_pool, corrupt_slot_pool, sequence_pool, lifecycle_pool;
	fpm_coro_slot_token slot_a, slot_b, slot_c, slot_active, slot_second, corrupt_slot_token;
	fpm_coro_slot_token sequence_a, sequence_b, sequence_c, sequence_active, lifecycle_token;
	struct fpm_scoreboard_request_s trace_slots[FPM_SCOREBOARD_REQUEST_SLOTS_MIN] = {{0}};
	struct fpm_scoreboard_proc_s trace_proc = {0};
	fpm_request_trace_snapshot trace_snapshot = {0}, trace_copy = {0};
	zend_function trace_leaf_function = {0}, trace_caller_function = {0};
	zend_execute_data trace_leaf_frame = {0}, trace_caller_frame = {0};
	zend_execute_data deep_trace_frames[FPM_REQUEST_TRACE_MAX_FRAMES + 1] = {{0}};
	zend_op trace_leaf_op = {0}, trace_caller_op = {0};
	zend_execute_data *saved_execute_data;
	zend_string *trace_leaf_name, *trace_caller_name, *trace_filename;
	unsigned int trace_context_checks, trace_grace_checks, timeout_slot_checks, terminate_state_checks, snapshot_clear_checks;
	unsigned int slot_transport_checks, event_checks, connection_context_checks, status_request_checks, stage_name_checks, proc_stage_checks, connection_state_checks;
	unsigned int slowlog_state_checks;
#ifdef HAVE_FPM_TRACE
	unsigned int trace_cleanup_checks;
#endif
#ifdef HAVE_TIMES
	unsigned int request_cpu_checks;
#endif

#define SCHECK(cond, ...) do { \
		bool __ok = (cond); \
		checks++; \
		fprintf(stderr, __ok ? "  [PASS] " : "  [FAIL] "); \
		if (!__ok) { fails++; } \
		fprintf(stderr, __VA_ARGS__); \
		fprintf(stderr, "\n"); \
	} while (0)

	fpm_coro_slot_pool_init(&slot_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
	fpm_coro_slot_pool_init(&corrupt_slot_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
	fpm_coro_slot_pool_init(&sequence_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
	fpm_coro_slot_pool_init(&lifecycle_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
	trace_proc.request_slots = trace_slots;
	trace_proc.request_slot_count = FPM_SCOREBOARD_REQUEST_SLOTS_MIN;

	fprintf(stderr, "== php-fpm coroutine self-test (PHP_CORO_FPM_SELFTEST) ==\n");

	SCHECK(fpm_coro_keepalive_wait_decision(1, 0) == 1
		&& fpm_coro_keepalive_wait_decision(1, 1) == 1
		&& fpm_coro_keepalive_wait_decision(0, 1) == 0
		&& fpm_coro_keepalive_wait_decision(0, 0) == -1,
		"keepalive arbitration prefers queued connection data and only yields when a pending transport exists");
	SCHECK(!fpm_coro_listener_events_are_terminal(PHP_POLL_READ)
		&& !fpm_coro_listener_events_are_terminal(PHP_POLL_READ | PHP_POLL_WRITE)
		&& fpm_coro_listener_events_are_terminal(PHP_POLL_ERROR)
		&& fpm_coro_listener_events_are_terminal(PHP_POLL_HUP)
		&& fpm_coro_listener_events_are_terminal(PHP_POLL_RDHUP)
		&& fpm_coro_listener_events_are_terminal(PHP_POLL_READ | PHP_POLL_ERROR),
		"listener readiness distinguishes normal Read/EAGAIN races from terminal error/hangup events");

	event_checks = fpm_event_selftest();
	SCHECK(event_checks & (1u << 0), "failed FD backend registration rolls back its event queue node");
	SCHECK(event_checks & (1u << 1), "FD event can be retried and removed after backend registration failure");
	SCHECK(event_checks & (1u << 2), "deleting the last timer does not call the FD backend remove hook");
	SCHECK(event_checks & (1u << 3), "destroying timer and FD queues calls backend cleanup only for the FD queue");

	stage_name_checks = fpm_request_stage_name_selftest();
	SCHECK(stage_name_checks & (1u << 0), "valid request-stage endpoints retain their published status labels");
	SCHECK(stage_name_checks & (1u << 1), "negative request-stage values return the safe Unknown label");
	SCHECK(stage_name_checks & (1u << 2), "out-of-range request-stage values return the safe Unknown label");

	proc_stage_checks = fpm_request_proc_stage_selftest();
	SCHECK(proc_stage_checks & (1u << 0), "proc stage reducer keeps the legacy fallback when no request slots are used");
	SCHECK(proc_stage_checks & (1u << 1), "proc stage reducer mirrors the sole keyed request slot");
	SCHECK(proc_stage_checks & (1u << 2), "proc stage reducer marks simultaneous slots Unknown without modifying their stages");
	SCHECK(proc_stage_checks & (1u << 3), "finishing one slot cannot overwrite another active request's proc stage");
	SCHECK(proc_stage_checks & (1u << 4), "removing a slot restores the sole remaining request stage");
	SCHECK(proc_stage_checks & (1u << 5), "clearing the last slot restores the caller-provided legacy stage");
	SCHECK(proc_stage_checks & (1u << 6), "new connection acceptance clears stale legacy request detail when no slot is live");
	SCHECK(proc_stage_checks & (1u << 7), "new connection acceptance preserves legacy detail while any request slot is live");

	connection_state_checks = fpm_request_connection_state_selftest();
	SCHECK(connection_state_checks & (1u << 0), "two connection identities aggregate busy state without double-counting the active edge");
	SCHECK(connection_state_checks & (1u << 1), "idling one connection keeps the worker active until the last busy connection idles");
	SCHECK(connection_state_checks & (1u << 2), "closed connection remains busy while PHP shutdown is deferred");
	SCHECK(connection_state_checks & (1u << 3), "shutdown completion releases the closed connection and emits one idle edge");
	SCHECK(connection_state_checks & (1u << 4), "connection state slot is reusable after close");
	SCHECK(connection_state_checks & (1u << 5), "close accounting underflow remains latched so later completion fails closed");
	SCHECK(connection_state_checks & (1u << 6), "keepalive idle underflow remains latched and rejects later connection transitions");
	SCHECK(connection_state_checks & (1u << 7), "busy-map undercount rejects idle and subsequent close without changing entries or edge counts");
	SCHECK(connection_state_checks & (1u << 8), "busy-map overcount rejects close and subsequent idle without decrementing a false counter");
	SCHECK(connection_state_checks & (1u << 9), "busy-count mismatch rejects a new connection before allocating a tracker entry");
	SCHECK(connection_state_checks & (1u << 10), "connection accounting failure is latched for the worker owner to observe");
	SCHECK(connection_state_checks & (1u << 11), "orphaned busy/closed/error metadata in free tracker slots is rejected before registration");
	SCHECK(connection_state_checks & (1u << 12), "duplicate connection identities in the tracker are latched and rejected");
	SCHECK(connection_state_checks & (1u << 13), "closed-idle tracker entries fail closed and survive close/completion attempts");
	SCHECK(connection_state_checks & (1u << 14), "unkeyed legacy idle transition rejects a worker with a busy tracked connection");
	SCHECK(connection_state_checks & (1u << 15), "unkeyed legacy idle transition remains valid when tracked connections are idle");
	SCHECK(connection_state_checks & (1u << 16), "coroutine connection acceptance requires a tracked FastCGI request identity");
	SCHECK(fpm_request_monitor_deferred_close_selftest(), "SIGQUIT monitor deferred close rejects idle/missing trackers without mutation and preserves closed-busy handoff");
#ifdef HAVE_TIMES
	request_cpu_checks = fpm_request_cpu_slot_selftest();
	SCHECK(request_cpu_checks & (1u << 0), "request CPU ticks are stored by matching slot generation");
	SCHECK(request_cpu_checks & (1u << 1), "overlapping request slots invalidate per-request CPU attribution");
	SCHECK(request_cpu_checks & (1u << 2), "request CPU ticks are cleared when a slot is reused");
#endif

	status_request_checks = fpm_status_request_details_selftest();
	SCHECK(status_request_checks & (1u << 0), "status request-detail ambiguity is false when no request slots are used");
	SCHECK(status_request_checks & (1u << 1), "status request-detail ambiguity remains false for one used request slot");
	SCHECK(status_request_checks & (1u << 2), "status request-detail ambiguity is true for multiple used request slots");
	SCHECK(status_request_checks & (1u << 3), "status request-detail ambiguity clears when usage returns to one slot");
	SCHECK(status_request_checks & (1u << 4), "status JSON process record remains unchanged for zero/one request slot");
	SCHECK(status_request_checks & (1u << 5), "opt-in status annotation flags ambiguous process request details with multiple slots");
	SCHECK(status_request_checks & (1u << 6), "status JSON represents an unavailable request memory peak as null");
	SCHECK(status_request_checks & (1u << 7), "status JSON serializes a captured request memory peak as bytes");
	SCHECK(status_request_checks & (1u << 8), "request-slot reducer returns an empty, zeroed summary for no used slots");
	SCHECK(status_request_checks & (1u << 9), "request-slot reducer counts occupied/in-flight stages and reduces ages/durations");
	SCHECK(status_request_checks & (1u << 10), "request-slot reducer output is independent of slot ordering");
	SCHECK(status_request_checks & (1u << 11), "request-slot reducer counts invalid stage values in the safe Unknown bucket");
	SCHECK(status_request_checks & (1u << 12), "running slot details and summary clamp future accepted timestamps consistently");
	SCHECK(status_request_checks & (1u << 13), "finished slot details and summary clamp negative stored duration consistently");
	SCHECK(status_request_checks & (1u << 16), "status reports shutdown duration as null before PHP shutdown begins");
	SCHECK(status_request_checks & (1u << 17), "status shutdown elapsed time advances while a request slot remains live");
	SCHECK(status_request_checks & (1u << 18), "finished request status freezes shutdown duration at completion time");
#ifdef HAVE_TIMES
	SCHECK(status_request_checks & (1u << 14), "status JSON represents an unavailable request CPU measurement as null");
	SCHECK(status_request_checks & (1u << 15), "status JSON serializes request CPU utilization as a percentage");
#endif

	trace_grace_checks = fpm_request_trace_grace_selftest();
	SCHECK(trace_grace_checks & (1u << 0), "configured slowlog trace grace has not expired just before its deadline");
	SCHECK(trace_grace_checks & (1u << 1), "configured slowlog trace grace expires at its deadline");
	SCHECK(trace_grace_checks & (1u << 2), "zero slowlog trace grace expires immediately when checked");
	SCHECK(trace_grace_checks & (1u << 3), "slowlog trace grace does not expire before its request timestamp");
#ifdef HAVE_FPM_TRACE
	trace_cleanup_checks = fpm_php_trace_cleanup_selftest();
	SCHECK(trace_cleanup_checks & (1u << 0), "slowlog tracer resumes a worker only after successful trace detach");
	SCHECK(trace_cleanup_checks & (1u << 1), "slowlog tracer treats detach failure as a worker-recycle path rather than CONT");
#endif

	slowlog_state_checks = fpm_request_slowlog_state_selftest();
	SCHECK(slowlog_state_checks & (1u << 0), "slowlog once state is keyed and idempotent for each request generation");
	SCHECK(slowlog_state_checks & (1u << 1), "slowlog once state for a second key starts independently");
	SCHECK(slowlog_state_checks & (1u << 2), "slowlog state capacity rejects overflow without overwriting live keys");
	SCHECK(slowlog_state_checks & (1u << 3), "pruning a stale slowlog generation preserves the live sibling state");
	SCHECK(slowlog_state_checks & (1u << 4), "a reused generation slot starts with a fresh slowlog once state");
	SCHECK(slowlog_state_checks & (1u << 5), "slowlog pruning preserves every generation still present in scoreboard slots");
	SCHECK(slowlog_state_checks & (1u << 6), "slowlog state is pruned after all request slots are released");
	SCHECK(slowlog_state_checks & (1u << 7), "per-key trace grace timestamps remain independent and expire at their own deadlines");
	SCHECK(slowlog_state_checks & (1u << 8), "marking one keyed trace complete preserves sibling pending state");
	SCHECK(slowlog_state_checks & (1u << 9), "completed trace cannot be requeued and clearing sibling trace leaves it intact");
	SCHECK(slowlog_state_checks & (1u << 10), "fresh slowlog generation clears prior trace progress without resetting sibling progress");
	SCHECK(slowlog_state_checks & (1u << 11), "empty slowlog state table passes integrity validation");
	SCHECK(slowlog_state_checks & (1u << 12), "distinct keyed slowlog states pass integrity validation");
	SCHECK(slowlog_state_checks & (1u << 13), "duplicate slowlog generation keys fail integrity validation");
	SCHECK(slowlog_state_checks & (1u << 14), "empty slowlog state rejects residual flags");
	SCHECK(slowlog_state_checks & (1u << 15), "slowlog pending state requires its logged latch");
	SCHECK(slowlog_state_checks & (1u << 16), "slowlog state rejects simultaneous pending and completed flags");
	SCHECK(slowlog_state_checks & (1u << 17), "slowlog completed state requires its logged latch");
	SCHECK(slowlog_state_checks & (1u << 18), "slowlog pending state rejects malformed grace timestamps");
	timeout_slot_checks = fpm_request_timeout_slot_selftest();
	SCHECK(timeout_slot_checks & (1u << 0), "timeout selector uses legacy fallback only when no request slots are active");
	SCHECK(timeout_slot_checks & (1u << 1), "timeout selector copies the sole slot key and candidate metadata");
	SCHECK(timeout_slot_checks & (1u << 2), "timeout selector rejects mixed executing/finished slots without choosing a key");
	SCHECK(timeout_slot_checks & (1u << 3), "timeout selector rejects multiple executing slots without choosing a key");
	SCHECK(timeout_slot_checks & (1u << 4), "pure timeout slot lookup identifies the first unique slot without mutation");
	SCHECK(timeout_slot_checks & (1u << 5), "pure timeout slot lookup identifies the second unique slot without mutation");
	SCHECK(timeout_slot_checks & (1u << 6), "pure timeout slot lookup rejects ambiguity across mixed request stages");
	SCHECK(timeout_slot_checks & (1u << 7), "timeout candidate copies slot 0 metadata without mutating the proc compatibility view");
	SCHECK(timeout_slot_checks & (1u << 8), "timeout candidate independently copies slot 1 key, timing, stage, and request metadata");
	SCHECK(timeout_slot_checks & (1u << 9), "timeout candidate copy rejects unused and out-of-range request slots");
	SCHECK(timeout_slot_checks & (1u << 10), "timeout candidate copy rejects a used slot without a generation key");
	SCHECK(timeout_slot_checks & (1u << 11), "timeout eligibility excludes ended requests unless track_finished is enabled");
	SCHECK(timeout_slot_checks & (1u << 12), "timeout elapsed time is derived from the selected slot's accepted timestamp");
	SCHECK(timeout_slot_checks & (1u << 13), "timeout eligibility excludes pre-execution accepting state");
	SCHECK(timeout_slot_checks & (1u << 14), "timeout state validation runs before ambiguous early return without mutating valid state and detects corrupt state tables");
	SCHECK(timeout_slot_checks & (1u << 15), "timeout planner independently marks a keyed executing candidate due for slowlog and cooperative termination");
	SCHECK(timeout_slot_checks & (1u << 16), "timeout planner includes finished requests only when track_finished is enabled and never enables cooperative bailout for them");
	SCHECK(timeout_slot_checks & (1u << 17), "timeout planner rejects a finished candidate when track_finished is disabled");
	SCHECK(timeout_slot_checks & (1u << 18), "timeout planner is pure and worker-level fallback remains selected when cooperative cancellation is unavailable");
	SCHECK(timeout_slot_checks & (1u << 19), "bounded timeout scan creates separate decisions for executing and finished keyed slots without mutating the snapshot");
	SCHECK(timeout_slot_checks & (1u << 20), "timeout scan decisions follow request keys rather than physical slot order");
	SCHECK(timeout_slot_checks & (1u << 21), "timeout scan rejects duplicate used generation keys without returning a partial plan");
	SCHECK(timeout_slot_checks & (1u << 22), "timeout scan rejects a used slot with no generation key");
	SCHECK(timeout_slot_checks & (1u << 23), "timeout scan applies track_finished independently and keeps cooperative cancellation executing-only");
	SCHECK(timeout_slot_checks & (1u << 24), "timeout scan of an empty snapshot succeeds with no plans");
	SCHECK(timeout_slot_checks & (1u << 25), "timeout scan rejects an out-of-range request stage and preserves the output buffer");
	SCHECK(timeout_slot_checks & (1u << 26), "timeout scan rejects an unnormalized timeval and preserves the output buffer");
	SCHECK(timeout_slot_checks & (1u << 27), "timeout scan rejects a negative accepted timestamp");
	SCHECK(timeout_slot_checks & (1u << 28), "timeout scan rejects an accepted timestamp later than the heartbeat snapshot");
	SCHECK(timeout_slot_checks & (1u << 29), "timeout scan rejects a heartbeat timeval with out-of-range microseconds");
	SCHECK(timeout_slot_checks & (1u << 30), "timeout scan rejects a negative heartbeat timestamp");
	SCHECK(timeout_slot_checks & (1u << 31), "ambiguous diagnostic throttle is once per child and one child cannot suppress another");

	terminate_state_checks = fpm_request_child_terminate_state_selftest();
	SCHECK(terminate_state_checks & (1u << 0), "terminate grace begin is idempotent for the same generation");
	SCHECK(terminate_state_checks & (1u << 1), "terminate grace timestamps are isolated across request keys");
	SCHECK(terminate_state_checks & (1u << 2), "terminate grace state capacity rejects overflow without overwriting live keys");
	SCHECK(terminate_state_checks & (1u << 3), "clearing one terminate key preserves the sibling grace state");
	SCHECK(terminate_state_checks & (1u << 4), "a reused generation slot starts a fresh terminate grace timestamp");
	SCHECK(terminate_state_checks & (1u << 5), "stale terminate state is pruned while a different request key remains live");
	SCHECK(terminate_state_checks & (1u << 6), "terminate grace state is fully pruned when no request slots remain");
	SCHECK(terminate_state_checks & (1u << 7), "independent terminate grace timestamps expire against their own start times");
	SCHECK(terminate_state_checks & (1u << 8), "empty terminate state table passes integrity validation");
	SCHECK(terminate_state_checks & (1u << 9), "distinct keyed terminate states pass integrity validation");
	SCHECK(terminate_state_checks & (1u << 10), "duplicate terminate generation keys fail integrity validation");
	SCHECK(terminate_state_checks & (1u << 11), "empty terminate state rejects residual timestamp data");
	SCHECK(terminate_state_checks & (1u << 12), "terminate state rejects non-normalized grace timestamp");
	SCHECK(terminate_state_checks & (1u << 13), "terminate state rejects a negative grace timestamp");

	SCHECK(fpm_coro_slot_enqueue(&slot_pool, &slot_a)
		&& fpm_coro_slot_enqueue(&slot_pool, &slot_b)
		&& slot_pool.pending_count == FPM_CORO_MAX_PENDING_CONNECTIONS,
		"bounded connection slots admit exactly the configured pending capacity");
	SCHECK(!fpm_coro_slot_enqueue(&slot_pool, &slot_c)
		&& slot_pool.pending_count == FPM_CORO_MAX_PENDING_CONNECTIONS,
		"connection admission rejects overflow without changing slot accounting");
	corrupt_slot_pool = slot_pool;
	corrupt_slot_pool.pending_count--;
	memset(&slot_c, 0xA5, sizeof(slot_c));
	SCHECK(!fpm_coro_slot_enqueue(&corrupt_slot_pool, &slot_c)
		&& corrupt_slot_pool.pending_count == slot_pool.pending_count - 1
		&& corrupt_slot_pool.slots[0].state == slot_pool.slots[0].state
		&& corrupt_slot_pool.slots[1].state == slot_pool.slots[1].state
		&& slot_c.index == 0xA5A5A5A5u,
		"enqueue rejects inconsistent pending accounting without mutation");
	corrupt_slot_pool = slot_pool;
	corrupt_slot_pool.active_count = 1;
	memset(&slot_c, 0xA5, sizeof(slot_c));
	SCHECK(!fpm_coro_slot_activate_next(&corrupt_slot_pool, &slot_c)
		&& corrupt_slot_pool.pending_count == slot_pool.pending_count
		&& corrupt_slot_pool.active_count == 1
		&& corrupt_slot_pool.slots[0].state == slot_pool.slots[0].state
		&& slot_c.index == 0xA5A5A5A5u,
		"activation rejects active-count mismatch without mutation");
	corrupt_slot_pool = slot_pool;
	corrupt_slot_pool.pending_count--;
	memset(&slot_c, 0xA5, sizeof(slot_c));
	SCHECK(!fpm_coro_slot_activate_next(&corrupt_slot_pool, &slot_c)
		&& corrupt_slot_pool.pending_count == slot_pool.pending_count - 1
		&& corrupt_slot_pool.active_count == slot_pool.active_count
		&& corrupt_slot_pool.slots[0].state == slot_pool.slots[0].state
		&& slot_c.index == 0xA5A5A5A5u,
		"activation rejects pending-count mismatch without mutation");
	SCHECK(fpm_coro_slot_activate_next(&slot_pool, &slot_active)
		&& slot_active.index == slot_a.index && slot_active.generation == slot_a.generation
		&& slot_pool.active_count == 1 && slot_pool.pending_count == 1,
		"the FIFO head is the first connection promoted to an active slot");
	SCHECK(fpm_coro_slot_activate_next(&slot_pool, &slot_second)
		&& slot_second.index == slot_b.index && slot_second.generation == slot_b.generation
		&& slot_pool.active_count == slot_pool.max_active && slot_pool.pending_count == 0
		&& !fpm_coro_slot_activate_next(&slot_pool, &slot_c)
		&& slot_pool.active_count == slot_pool.max_active,
		"pending connections are admitted in FIFO order up to the active slot capacity");
	SCHECK(fpm_coro_slot_release(&slot_pool, slot_active)
		&& slot_pool.active_count == 1 && slot_pool.slots[slot_second.index].state == FPM_CORO_SLOT_ACTIVE
		&& !fpm_coro_slot_release(&slot_pool, slot_active)
		&& slot_pool.active_count == 1,
		"releasing one active slot leaves the sibling active and rejects duplicate release");
	SCHECK(fpm_coro_slot_enqueue(&slot_pool, &slot_c)
		&& slot_c.index == slot_a.index && slot_c.generation != slot_a.generation
		&& !fpm_coro_slot_release(&slot_pool, slot_a)
		&& fpm_coro_slot_activate_next(&slot_pool, &slot_active)
		&& slot_active.index == slot_c.index
		&& fpm_coro_slot_release(&slot_pool, slot_active)
		&& fpm_coro_slot_release(&slot_pool, slot_second)
		&& slot_pool.pending_count == 0 && slot_pool.active_count == 0,
		"slot generations reject stale tokens after reuse and drain all capacity");

	sequence_pool.next_sequence = ULONG_MAX - 2;
	SCHECK(fpm_coro_slot_enqueue(&sequence_pool, &sequence_a)
		&& sequence_pool.slots[sequence_a.index].sequence == ULONG_MAX - 1
		&& fpm_coro_slot_activate_next(&sequence_pool, &sequence_active)
		&& sequence_active.index == sequence_a.index
		&& fpm_coro_slot_enqueue(&sequence_pool, &sequence_b)
		&& sequence_pool.slots[sequence_b.index].sequence == ULONG_MAX
		&& fpm_coro_slot_enqueue(&sequence_pool, &sequence_c)
		&& sequence_pool.slots[sequence_b.index].sequence == 1
		&& sequence_pool.slots[sequence_c.index].sequence == 2
		&& sequence_pool.next_sequence == 2
		&& fpm_coro_slot_release(&sequence_pool, sequence_active)
		&& fpm_coro_slot_activate_next(&sequence_pool, &sequence_active)
		&& sequence_active.index == sequence_b.index
		&& fpm_coro_slot_release(&sequence_pool, sequence_active)
		&& fpm_coro_slot_activate_next(&sequence_pool, &sequence_active)
		&& sequence_active.index == sequence_c.index
		&& fpm_coro_slot_release(&sequence_pool, sequence_active)
		&& sequence_pool.pending_count == 0 && sequence_pool.active_count == 0,
		"pending FIFO order is preserved when sequence numbers reach ULONG_MAX");

	SCHECK(fpm_coro_slot_enqueue(&lifecycle_pool, &lifecycle_token)
		&& fpm_coro_slot_activate_next(&lifecycle_pool, &slot_active),
		"connection lifecycle fixture allocates a single active slot");
	if (lifecycle_pool.active_count == 1) {
		fpm_coro_connection_slot *lifecycle_slot = &lifecycle_pool.slots[lifecycle_token.index];
		lifecycle_slot->request = (fcgi_request *) (void *) &lifecycle_pool;
		lifecycle_slot->request_active = true;
		SCHECK(!fpm_coro_slot_release(&lifecycle_pool, lifecycle_token)
			&& lifecycle_slot->state == FPM_CORO_SLOT_ACTIVE
			&& lifecycle_slot->request != NULL && lifecycle_slot->request_active
			&& lifecycle_pool.active_count == 1,
			"slot release refuses to recycle an attached active request context");
		lifecycle_slot->request = NULL;
		lifecycle_slot->request_active = false;
		SCHECK(fpm_coro_slot_release(&lifecycle_pool, lifecycle_token)
			&& lifecycle_slot->state == FPM_CORO_SLOT_FREE && lifecycle_pool.active_count == 0,
			"slot release succeeds after request context is detached and inactive");
	}

	connection_context_checks = fpm_coro_context_slot_selftest();
	SCHECK(connection_context_checks & (1u << 0), "connection context resolves its matching active slot and request");
	SCHECK(connection_context_checks & (1u << 1), "connection context rejects stale generation and out-of-range slot tokens");
	SCHECK(connection_context_checks & (1u << 2), "connection context rejects a token rebound to another server instance");
	SCHECK(connection_context_checks & (1u << 3), "released slot context is invalidated and stale context cannot resolve after generation reuse");
	SCHECK(connection_context_checks & (1u << 4), "connection context resolves only slots that are active with their own token, never a pending sibling");
	SCHECK(connection_context_checks & (1u << 5), "active slot accepts an unbound or exactly matching embedded context token");
	SCHECK(connection_context_checks & (1u << 6), "slot validator rejects an active context token with the wrong index");
	SCHECK(connection_context_checks & (1u << 7), "slot validator rejects an active context token with the wrong generation");
	SCHECK(connection_context_checks & (1u << 8), "active request flag requires a non-NULL request pointer");

	slot_transport_checks = php_coro_fpm_selftest_slot_transport();
	SCHECK(slot_transport_checks & (1u << 0), "raw FastCGI transport is attached to its pending slot");
	SCHECK(slot_transport_checks & (1u << 1), "stale generation cannot take a slot-owned transport");
	SCHECK(slot_transport_checks & (1u << 2), "duplicate transport attachment is rejected without losing ownership");
	SCHECK(slot_transport_checks & (1u << 3), "slot release is rejected while it still owns a transport");
	SCHECK(slot_transport_checks & (1u << 4), "matching transport take transfers ownership exactly once");
	SCHECK(slot_transport_checks & (1u << 5), "slot releases cleanly after transport ownership is taken and closed");
	SCHECK(slot_transport_checks & (1u << 6), "transport attachment rejects counter mismatch without taking caller ownership");
	SCHECK(slot_transport_checks & (1u << 7), "transport take remains available to recover ownership despite corrupt counters");
	SCHECK(slot_transport_checks & (1u << 8), "slot release still fails closed after transport recovery from counter mismatch");

	fpm_coro_slot_pool_init(&corrupt_slot_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
	corrupt_slot_pool.slots[0].state = FPM_CORO_SLOT_PENDING;
	corrupt_slot_pool.slots[0].generation = 11;
	corrupt_slot_pool.slots[0].sequence = 1;
	corrupt_slot_pool.next_sequence = 1;
	corrupt_slot_token.index = 0;
	corrupt_slot_token.generation = 11;
	SCHECK(!fpm_coro_slot_release(&corrupt_slot_pool, corrupt_slot_token)
		&& corrupt_slot_pool.slots[0].state == FPM_CORO_SLOT_PENDING
		&& corrupt_slot_pool.pending_count == 0 && corrupt_slot_pool.active_count == 0,
		"pending slot release fails closed when pending accounting is inconsistent");
	corrupt_slot_pool.pending_count = 1;
	SCHECK(fpm_coro_slot_release(&corrupt_slot_pool, corrupt_slot_token)
		&& corrupt_slot_pool.slots[0].state == FPM_CORO_SLOT_FREE
		&& corrupt_slot_pool.pending_count == 0,
		"pending accounting can recover and release normally after restoring its invariant");

	fpm_coro_slot_pool_init(&corrupt_slot_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
	corrupt_slot_pool.slots[0].state = FPM_CORO_SLOT_ACTIVE;
	corrupt_slot_pool.slots[0].generation = 12;
	corrupt_slot_pool.slots[0].sequence = 1;
	corrupt_slot_pool.next_sequence = 1;
	corrupt_slot_token.generation = 12;
	SCHECK(!fpm_coro_slot_release(&corrupt_slot_pool, corrupt_slot_token)
		&& corrupt_slot_pool.slots[0].state == FPM_CORO_SLOT_ACTIVE
		&& corrupt_slot_pool.pending_count == 0 && corrupt_slot_pool.active_count == 0,
		"active slot release fails closed when active accounting is inconsistent");
	corrupt_slot_pool.active_count = 1;
	SCHECK(fpm_coro_slot_release(&corrupt_slot_pool, corrupt_slot_token)
		&& corrupt_slot_pool.slots[0].state == FPM_CORO_SLOT_FREE
		&& corrupt_slot_pool.active_count == 0,
		"active accounting can recover and release normally after restoring its invariant");

	fpm_coro_slot_pool_init(&corrupt_slot_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
	corrupt_slot_pool.slots[0].state = (fpm_coro_slot_state) 99;
	corrupt_slot_pool.slots[0].generation = 13;
	corrupt_slot_token.generation = 13;
	SCHECK(!fpm_coro_slot_release(&corrupt_slot_pool, corrupt_slot_token)
		&& corrupt_slot_pool.slots[0].state == (fpm_coro_slot_state) 99
		&& corrupt_slot_pool.pending_count == 0 && corrupt_slot_pool.active_count == 0,
		"slot release rejects unknown state values without changing accounting");
	{
		fpm_coro_connection_slot slot_before;
		fpm_coro_slot_token token_before = { UINT_MAX, ULONG_MAX };
		fpm_coro_slot_pool_init(&corrupt_slot_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
		corrupt_slot_pool.slots[0].sequence = 1;
		corrupt_slot_pool.slots[0].transport = (fcgi_transport *) (void *) &corrupt_slot_pool;
		corrupt_slot_pool.slots[0].request = (fcgi_request *) (void *) &corrupt_slot_pool;
		corrupt_slot_pool.slots[0].request_active = true;
		corrupt_slot_pool.slots[0].context.server = (fpm_coro_server *) (void *) &corrupt_slot_pool;
		corrupt_slot_pool.slots[0].context.token.index = 1;
		corrupt_slot_pool.slots[0].context.token.generation = 1;
		slot_before = corrupt_slot_pool.slots[0];
		slot_c = token_before;
		SCHECK(!fpm_coro_slot_enqueue(&corrupt_slot_pool, &slot_c)
			&& !memcmp(&corrupt_slot_pool.slots[0], &slot_before, sizeof(slot_before))
			&& slot_c.index == token_before.index && slot_c.generation == token_before.generation,
			"enqueue rejects a free slot with stale connection payload without overwriting ownership or token");
	}
	{
		fpm_coro_connection_slot slot_before;
		fpm_coro_slot_token pending_token, output_token = { UINT_MAX, ULONG_MAX };
		fpm_coro_slot_pool_init(&corrupt_slot_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
		if (fpm_coro_slot_enqueue(&corrupt_slot_pool, &pending_token)) {
			corrupt_slot_pool.slots[pending_token.index].request = (fcgi_request *) (void *) &corrupt_slot_pool;
			slot_before = corrupt_slot_pool.slots[pending_token.index];
			output_token = (fpm_coro_slot_token) { UINT_MAX, ULONG_MAX };
			SCHECK(!fpm_coro_slot_activate_next(&corrupt_slot_pool, &output_token)
				&& !memcmp(&corrupt_slot_pool.slots[pending_token.index], &slot_before, sizeof(slot_before))
				&& corrupt_slot_pool.pending_count == 1 && corrupt_slot_pool.active_count == 0
				&& output_token.index == UINT_MAX && output_token.generation == ULONG_MAX,
				"activation rejects pending slots carrying request metadata without mutating pool or token");
		} else {
			SCHECK(false, "activation rejects pending slots carrying request metadata without mutating pool or token");
		}
	}
	{
		fpm_coro_slot_pool multi_active_pool, multi_active_before;
		fpm_coro_slot_token multi_active_output = { UINT_MAX, ULONG_MAX };
		fpm_coro_slot_token output_before = multi_active_output;
		fpm_coro_slot_pool_init(&multi_active_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
		multi_active_pool.slots[0].state = FPM_CORO_SLOT_ACTIVE;
		multi_active_pool.slots[0].generation = 1;
		multi_active_pool.slots[1].state = FPM_CORO_SLOT_ACTIVE;
		multi_active_pool.slots[1].generation = 1;
		multi_active_pool.slots[2].state = FPM_CORO_SLOT_ACTIVE;
		multi_active_pool.slots[2].generation = 1;
		multi_active_pool.active_count = 3;
		multi_active_before = multi_active_pool;
		SCHECK(!fpm_coro_slot_enqueue(&multi_active_pool, &multi_active_output)
			&& !memcmp(&multi_active_pool, &multi_active_before, sizeof(multi_active_pool))
			&& multi_active_output.index == output_before.index
			&& multi_active_output.generation == output_before.generation,
			"slot pool rejects more active slots than the keyed request capacity without mutation");
	}
	{
		fpm_coro_slot_pool wide_pool;
		fpm_coro_slot_token wide_tokens[FPM_MAX_COROUTINES > 8 ? 8 : FPM_MAX_COROUTINES], wide_output = { UINT_MAX, ULONG_MAX };
		unsigned int wide_active = 0, wide_limit = sizeof(wide_tokens) / sizeof(wide_tokens[0]), wide_ok = 1, i;

		fpm_coro_slot_pool_init(&wide_pool, wide_limit);
		for (i = 0; i < wide_limit; i++) {
			if (!fpm_coro_slot_enqueue(&wide_pool, &wide_tokens[i])
				|| !fpm_coro_slot_activate_next(&wide_pool, &wide_tokens[i])
				|| wide_pool.slots[wide_tokens[i].index].state != FPM_CORO_SLOT_ACTIVE
				|| wide_pool.slots[wide_tokens[i].index].generation != wide_tokens[i].generation) {
				wide_ok = 0;
			}
		}
		if (fpm_coro_slot_enqueue(&wide_pool, &wide_output)) {
			wide_active = wide_pool.active_count;
			if (fpm_coro_slot_activate_next(&wide_pool, &wide_output)) {
				wide_ok = 0;
			}
		}
		SCHECK(wide_ok && wide_active == wide_limit && wide_pool.active_count == wide_limit
			&& wide_pool.pending_count == 1 && wide_pool.slot_count == FPM_CORO_MAX_PENDING_CONNECTIONS + wide_limit
			&& wide_pool.max_active == wide_limit,
			"a slot pool sized by a larger pm.max_coroutines holds exactly that many active connections");
		SCHECK(fpm_coro_slot_release(&wide_pool, wide_tokens[0])
			&& fpm_coro_slot_activate_next(&wide_pool, &wide_output)
			&& wide_output.index == wide_limit && wide_pool.active_count == wide_limit
			&& wide_pool.pending_count == 0,
			"releasing one of many active slots admits exactly one pending connection");
	}
	{
		fpm_coro_slot_pool corrupt_sequence_pool, sequence_before;
		fpm_coro_slot_token sequence_output = { UINT_MAX, ULONG_MAX };
		fpm_coro_slot_pool_init(&corrupt_sequence_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
		corrupt_sequence_pool.slots[0].state = FPM_CORO_SLOT_PENDING;
		corrupt_sequence_pool.slots[0].generation = 1;
		corrupt_sequence_pool.slots[0].sequence = 1;
		corrupt_sequence_pool.slots[1].state = FPM_CORO_SLOT_PENDING;
		corrupt_sequence_pool.slots[1].generation = 1;
		corrupt_sequence_pool.slots[1].sequence = 1;
		corrupt_sequence_pool.pending_count = 2;
		corrupt_sequence_pool.next_sequence = 1;
		sequence_before = corrupt_sequence_pool;
		SCHECK(!fpm_coro_slot_activate_next(&corrupt_sequence_pool, &sequence_output)
			&& !memcmp(&corrupt_sequence_pool, &sequence_before, sizeof(corrupt_sequence_pool))
			&& sequence_output.index == UINT_MAX && sequence_output.generation == ULONG_MAX,
			"activation rejects duplicate pending FIFO sequences without mutation");
	}
	{
		fpm_coro_slot_pool corrupt_sequence_pool, sequence_before;
		fpm_coro_slot_token sequence_output = { UINT_MAX, ULONG_MAX };
		fpm_coro_slot_pool_init(&corrupt_sequence_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
		corrupt_sequence_pool.slots[0].state = FPM_CORO_SLOT_PENDING;
		corrupt_sequence_pool.slots[0].generation = 1;
		corrupt_sequence_pool.slots[0].sequence = 2;
		corrupt_sequence_pool.pending_count = 1;
		corrupt_sequence_pool.next_sequence = 1;
		sequence_before = corrupt_sequence_pool;
		SCHECK(!fpm_coro_slot_activate_next(&corrupt_sequence_pool, &sequence_output)
			&& !memcmp(&corrupt_sequence_pool, &sequence_before, sizeof(corrupt_sequence_pool))
			&& sequence_output.index == UINT_MAX && sequence_output.generation == ULONG_MAX,
			"activation rejects a pending FIFO sequence newer than its sequence cursor");
	}
	{
		fpm_coro_slot_pool zero_generation_pool, pool_before;
		fpm_coro_slot_token generation_output = { UINT_MAX, ULONG_MAX };
		fpm_coro_slot_pool_init(&zero_generation_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
		zero_generation_pool.slots[0].state = FPM_CORO_SLOT_PENDING;
		zero_generation_pool.slots[0].sequence = 1;
		zero_generation_pool.pending_count = 1;
		zero_generation_pool.next_sequence = 1;
		pool_before = zero_generation_pool;
		SCHECK(!fpm_coro_slot_activate_next(&zero_generation_pool, &generation_output)
			&& !memcmp(&zero_generation_pool, &pool_before, sizeof(zero_generation_pool))
			&& generation_output.index == UINT_MAX && generation_output.generation == ULONG_MAX,
			"activation rejects a pending slot with zero generation without mutation");
	}
	{
		fpm_coro_slot_pool corrupt_active_pool, active_before;
		fpm_coro_slot_token active_output = { UINT_MAX, ULONG_MAX };
		fpm_coro_slot_pool_init(&corrupt_active_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
		corrupt_active_pool.slots[0].state = FPM_CORO_SLOT_ACTIVE;
		corrupt_active_pool.slots[0].sequence = 1;
		corrupt_active_pool.active_count = 1;
		corrupt_active_pool.next_sequence = 1;
		active_before = corrupt_active_pool;
		SCHECK(!fpm_coro_slot_enqueue(&corrupt_active_pool, &active_output)
			&& !memcmp(&corrupt_active_pool, &active_before, sizeof(corrupt_active_pool))
			&& active_output.index == UINT_MAX && active_output.generation == ULONG_MAX,
			"enqueue rejects an ACTIVE slot with zero generation without mutation");
	}
	{
		fpm_coro_slot_pool corrupt_active_pool, active_before;
		fpm_coro_slot_token active_output = { UINT_MAX, ULONG_MAX };
		fpm_coro_slot_pool_init(&corrupt_active_pool, FPM_CORO_SELFTEST_MAX_ACTIVE);
		corrupt_active_pool.slots[0].state = FPM_CORO_SLOT_ACTIVE;
		corrupt_active_pool.slots[0].generation = 1;
		corrupt_active_pool.active_count = 1;
		active_before = corrupt_active_pool;
		SCHECK(!fpm_coro_slot_enqueue(&corrupt_active_pool, &active_output)
			&& !memcmp(&corrupt_active_pool, &active_before, sizeof(corrupt_active_pool))
			&& active_output.index == UINT_MAX && active_output.generation == ULONG_MAX,
			"enqueue rejects an ACTIVE slot with zero FIFO sequence without mutation");
	}

	trace_proc.request_slots[0].used = 1;
	trace_proc.request_slots[0].key = 41;
	trace_proc.request_slots[0].request_stage = FPM_REQUEST_EXECUTING;
	SCHECK(fpm_request_trace_owner_matches(7, 7),
		"snapshot capture accepts the owning coroutine context");
	SCHECK(!fpm_request_trace_owner_matches(7, 8) && !fpm_request_trace_owner_matches(7, 0),
		"snapshot capture rejects a foreign or scheduler context");
	SCHECK(fpm_request_trace_slot_matches(&trace_proc, 41)
		&& fpm_request_trace_slot_key_matches(&trace_proc, 41),
		"single active request generation passes ptrace and keyed safe-point trace checks");
	SCHECK(!fpm_request_trace_slot_matches(&trace_proc, 42)
		&& !fpm_request_trace_slot_key_matches(&trace_proc, 42),
		"stale slowlog trace generation is rejected by both identity checks");
	trace_proc.request_slots[0].request_stage = FPM_REQUEST_FINISHED;
	SCHECK(!fpm_request_trace_slot_matches(&trace_proc, 41)
		&& !fpm_request_trace_slot_key_matches(&trace_proc, 41),
		"finished request cannot be traced as currently executing");
	trace_proc.request_slots[0].request_stage = FPM_REQUEST_EXECUTING;
	trace_proc.request_slots[1].used = 1;
	trace_proc.request_slots[1].key = 42;
	trace_proc.request_slots[1].request_stage = FPM_REQUEST_EXECUTING;
	SCHECK(!fpm_request_trace_slot_matches(&trace_proc, 41),
		"ptrace identity remains worker-singleton and fails closed with multiple active slots");
	SCHECK(fpm_request_trace_slot_key_matches(&trace_proc, 41)
		&& fpm_request_trace_slot_key_matches(&trace_proc, 42)
		&& !fpm_request_trace_slot_key_matches(&trace_proc, 43),
		"safe-point snapshot identity matches each unique executing key with siblings present");
	trace_proc.request_slots[1].key = 41;
	SCHECK(!fpm_request_trace_slot_key_matches(&trace_proc, 41),
		"safe-point snapshot identity rejects duplicate active generation keys");
	trace_proc.request_slots[1].key = 42;
	trace_proc.request_slots[1].request_stage = FPM_REQUEST_FINISHED;
	SCHECK(fpm_request_trace_slot_key_matches(&trace_proc, 41)
		&& !fpm_request_trace_slot_key_matches(&trace_proc, 42),
		"safe-point snapshot identity excludes a non-executing sibling only");

	unsigned int mailbox_checks = fpm_request_trace_pending_selftest();
	SCHECK(mailbox_checks & (1u << 0), "keyed slowlog mailbox accepts its matching executing slot idempotently");
	SCHECK(mailbox_checks & (1u << 1), "wrong key cannot overwrite a pending mailbox");
	SCHECK(mailbox_checks & (1u << 2), "wrong-key clear leaves the pending mailbox intact");
	SCHECK(mailbox_checks & (1u << 3), "slowlog mailbox publication targets its key with multiple slots used");
	SCHECK(mailbox_checks & (1u << 4), "non-executing mailbox remains pending but cannot be taken");
	SCHECK(mailbox_checks & (1u << 5), "matching request generation consumes and clears its mailbox");
	SCHECK(mailbox_checks & (1u << 6), "stale generation clear cannot erase a reused slot mailbox");
	SCHECK(mailbox_checks & (1u << 7), "matching mailbox clear resets key and pending state");
	SCHECK(mailbox_checks & (1u << 8), "wrong-key mailbox take cannot consume another request generation");
	SCHECK(mailbox_checks & (1u << 9), "terminate mailbox publish is idempotent for the matching executing key");
	SCHECK(mailbox_checks & (1u << 10), "terminate mailbox rejects a stale request key");
	SCHECK(mailbox_checks & (1u << 11), "wrong-key terminate take preserves the pending mailbox");
	SCHECK(mailbox_checks & (1u << 12), "finished request cannot consume its terminate mailbox");
	SCHECK(mailbox_checks & (1u << 13), "matching terminate take clears the mailbox");
	SCHECK(mailbox_checks & (1u << 14), "stale terminate clear cannot erase a reused generation");
	SCHECK(mailbox_checks & (1u << 15), "matching terminate clear resets key and pending state");
	SCHECK(mailbox_checks & (1u << 16), "terminate mailbox publication targets its key with multiple slots used");
	SCHECK(mailbox_checks & (1u << 17), "slowlog mailboxes remain independently pending for two executing keys");
	SCHECK(mailbox_checks & (1u << 18), "wrong-key take cannot consume either slot's slowlog mailbox");
	SCHECK(mailbox_checks & (1u << 19), "clearing one slowlog key leaves the sibling slot mailbox intact");
	SCHECK(mailbox_checks & (1u << 20), "matching sibling key consumes only its slowlog mailbox");
	SCHECK(mailbox_checks & (1u << 21), "cleared slowlog mailbox can be published again for the live key");
	SCHECK(mailbox_checks & (1u << 22), "terminate mailboxes remain independently pending for two executing keys");
	SCHECK(mailbox_checks & (1u << 23), "wrong-key take cannot consume either slot's terminate mailbox");
	SCHECK(mailbox_checks & (1u << 24), "clearing one terminate key leaves the sibling slot mailbox intact");
	SCHECK(mailbox_checks & (1u << 25), "matching sibling key consumes only its terminate mailbox");
	SCHECK(mailbox_checks & (1u << 26), "cleared terminate mailbox can be published again for the live key");
	SCHECK(mailbox_checks & (1u << 27), "slowlog publication rejects duplicate active generation keys");
	SCHECK(mailbox_checks & (1u << 28), "terminate publication rejects duplicate active generation keys");
	SCHECK(mailbox_checks & (1u << 29), "read-only mailbox peek identifies each key and both pending kinds without consuming them");
	SCHECK(mailbox_checks & (1u << 30), "read-only mailbox peek excludes a request that is no longer executing");
	SCHECK(mailbox_checks & (1u << 31), "read-only mailbox peek fails closed when generation keys are duplicated");

	SCHECK(fpm_request_context_owner_selftest(), "request admission ownership accepts only the registering coroutine");

	trace_context_checks = fpm_request_trace_context_selftest();
	SCHECK(trace_context_checks & (1u << 0), "request snapshot context stores and copies the first keyed generation");
	SCHECK(trace_context_checks & (1u << 1), "explicit request completion before context reuse advances key and clears prior snapshot");
	SCHECK(trace_context_checks & (1u << 2), "new generation has no readable snapshot until recaptured");
	SCHECK(trace_context_checks & (1u << 3), "recaptured snapshot copies only under the new generation key");
	SCHECK(trace_context_checks & (1u << 4), "request context removal clears slot and snapshot copy access");
	SCHECK(trace_context_checks & (1u << 5), "request context removal clears a pending keyed trace mailbox");
	SCHECK(trace_context_checks & (1u << 6), "two request contexts keep distinct keys/scoreboard slots and removing one preserves the other");
	SCHECK(trace_context_checks & (1u << 7), "request context capacity is reusable after request completion");
	SCHECK(trace_context_checks & (1u << 8), "lifecycle and monitor close preserve tracker state on idle/missing rejection and allow deferred closed-busy cleanup");
	SCHECK(trace_context_checks & (1u << 9), "proc-level snapshot publishes and copies the matching generation");
	SCHECK(trace_context_checks & (1u << 10), "proc-level snapshot copy rejects a stale generation key");
	SCHECK(trace_context_checks & (1u << 11), "remote Zend contexts are isolated by request key and clearing one preserves the other");
	SCHECK(trace_context_checks & (1u << 12), "safe-point snapshots are stored and cleared independently by request slot key");
	SCHECK(trace_context_checks & (1u << 13), "handler admission recognizes a matching request context in the reading-headers stage");
	SCHECK(trace_context_checks & (1u << 14), "handler admission rejects an unregistered request or a request past its admission stage");
	SCHECK(trace_context_checks & (1u << 15), "handler admission rejects a scoreboard slot whose generation key no longer matches");
	SCHECK(trace_context_checks & (1u << 16), "request memory peak is isolated by key where coroutine heaps are isolated, otherwise remains unavailable");
	SCHECK(trace_context_checks & (1u << 17), "request memory peak is invalidated before a reused generation starts");
	SCHECK(trace_context_checks & (1u << 18), "response close preserves an executing request context and marks it Ending");
	SCHECK(trace_context_checks & (1u << 19), "response close during shutdown preserves the slot until shutdown completes");
	SCHECK(trace_context_checks & (1u << 20), "PHP shutdown completion transitions the keyed slot to Finished");
	SCHECK(trace_context_checks & (1u << 21), "duplicate request registration invalidates admission without replacing the live generation");
	SCHECK(trace_context_checks & (1u << 22), "duplicate PHP shutdown completion cannot rewrite a finished slot duration");
	SCHECK(trace_context_checks & (1u << 23), "duplicate response-close notification cannot refresh the Ending slot timestamp");
	SCHECK(trace_context_checks & (1u << 24), "generation key allocation begins with a nonzero key");
	SCHECK(trace_context_checks & (1u << 25), "generation key allocator fails at ULLONG_MAX without wrapping or mutating output");
	SCHECK(trace_context_checks & (1u << 26), "exhausted generation keys reject context registration without occupying a slot");
	SCHECK(trace_context_checks & (1u << 27), "PHP shutdown start is generation-keyed and duplicate notification preserves its first timestamp");
	SCHECK(trace_context_checks & (1u << 28), "shutdown completion rejects a request that never entered PHP shutdown without mutating its slot");
	SCHECK(trace_context_checks & (1u << 29), "shutdown completion rejects a slot outside Ending without mutating its terminal metadata");
	SCHECK(trace_context_checks & (1u << 30), "failed connection completion preserves the keyed request slot, context, and trace snapshot for diagnosis");
	SCHECK(trace_context_checks & (1u << 31), "failed response-close accounting preserves keyed request metadata before worker recycle");

	snapshot_clear_checks = fpm_scoreboard_trace_snapshot_clear_fallback_selftest();
	SCHECK(snapshot_clear_checks & (1u << 0), "snapshot clear failure fixture uses a page-aligned sidecar slot and stride");
	SCHECK(snapshot_clear_checks & (1u << 1), "failed MADV_REMOVE fallback invalidates generation and zeros the entire POD payload");
	SCHECK(snapshot_clear_checks & (1u << 2), "clearing one request snapshot preserves the adjacent request slot payload and metadata");
	SCHECK(snapshot_clear_checks & (1u << 3), "snapshot fallback preserves adjacent POD padding and slot boundary sentinels");
	SCHECK(snapshot_clear_checks & (1u << 4), "snapshot fallback selftest releases its temporary shared mapping");
	SCHECK(snapshot_clear_checks & (1u << 5), "aligned MADV_REMOVE failure (or unsupported build) reaches memset fallback");

	trace_leaf_name = zend_string_init("trace_leaf", sizeof("trace_leaf") - 1, 0);
	trace_caller_name = zend_string_init("trace_caller", sizeof("trace_caller") - 1, 0);
	trace_filename = zend_string_init("trace_snapshot_selftest.php", sizeof("trace_snapshot_selftest.php") - 1, 0);
	trace_leaf_function.type = ZEND_USER_FUNCTION;
	trace_leaf_function.op_array.function_name = trace_leaf_name;
	trace_leaf_function.op_array.filename = trace_filename;
	trace_caller_function.type = ZEND_USER_FUNCTION;
	trace_caller_function.op_array.function_name = trace_caller_name;
	trace_caller_function.op_array.filename = trace_filename;
	trace_leaf_op.lineno = 37;
	trace_caller_op.lineno = 24;
	trace_leaf_frame.func = &trace_leaf_function;
	trace_leaf_frame.opline = &trace_leaf_op;
	trace_leaf_frame.prev_execute_data = &trace_caller_frame;
	trace_caller_frame.func = &trace_caller_function;
	trace_caller_frame.opline = &trace_caller_op;
	saved_execute_data = EG(current_execute_data);
	EG(current_execute_data) = &trace_leaf_frame;
	int capture_result = fpm_request_capture_trace_snapshot(&trace_snapshot, 101);
	EG(current_execute_data) = saved_execute_data;
	bool found_leaf = false, found_caller = false, found_location = false;
	unsigned int frame_index;
	for (frame_index = 0; frame_index < trace_snapshot.frame_count; frame_index++) {
		fpm_request_trace_frame *frame = &trace_snapshot.frames[frame_index];
		if (!strcmp(frame->function, "trace_leaf")) {
			found_leaf = true;
			found_location = frame->line == 37 && !strcmp(frame->filename, "trace_snapshot_selftest.php");
		}
		if (!strcmp(frame->function, "trace_caller")) {
			found_caller = true;
		}
	}
	SCHECK(capture_result > 0 && trace_snapshot.request_key == 101
		&& found_leaf && found_caller && found_location && !trace_snapshot.truncated,
		"copy Zend execute-frame metadata into an owning request-keyed POD snapshot");
	SCHECK(fpm_request_trace_snapshot_copy_keyed(&trace_snapshot, 101, &trace_copy)
		&& trace_copy.request_key == 101 && trace_copy.frame_count == trace_snapshot.frame_count,
		"request snapshot copy accepts the matching generation key");
	SCHECK(!fpm_request_trace_snapshot_copy_keyed(&trace_snapshot, 102, &trace_copy),
		"request snapshot copy rejects a stale generation key");

	for (frame_index = 0; frame_index < FPM_REQUEST_TRACE_MAX_FRAMES + 1; frame_index++) {
		deep_trace_frames[frame_index].func = &trace_leaf_function;
		deep_trace_frames[frame_index].opline = &trace_leaf_op;
		deep_trace_frames[frame_index].prev_execute_data = frame_index + 1 < FPM_REQUEST_TRACE_MAX_FRAMES + 1
			? &deep_trace_frames[frame_index + 1] : NULL;
	}
	EG(current_execute_data) = deep_trace_frames;
	capture_result = fpm_request_capture_trace_snapshot(&trace_snapshot, 102);
	EG(current_execute_data) = saved_execute_data;
	SCHECK(capture_result > 0 && trace_snapshot.request_key == 102
		&& trace_snapshot.frame_count == FPM_REQUEST_TRACE_MAX_FRAMES && trace_snapshot.truncated,
		"POD trace capture is bounded and marks stack-depth truncation");
	zend_string_release(trace_leaf_name);
	zend_string_release(trace_caller_name);
	zend_string_release(trace_filename);

	SCHECK(tsrm_ctx_tls_segment_size() == 0, "TLS 段定位是惰性的，尚未使用上下文接口前应为 0");
	(void) tsrm_ctx_current();

	size_t seg = tsrm_ctx_tls_segment_size();
	SCHECK(seg > 0, "在 php-fpm 主可执行文件里定位 TLS 段成功，每次切换交换 %zu 字节", seg);
	if (!seg) {
		fprintf(stderr, "    dl_iterate_phdr 未能在主可执行文件里找到带 modid 的 PT_TLS 段，"
			"阶段 5 的上下文切换在 php-fpm 里不可用，后面的用例全部跳过\n");
		fprintf(stderr, "\nchecks=%d fails=%d\n", checks, fails + 1);
		return 1;
	}

	void *A = tsrm_ctx_current();
	void *B = tsrm_ctx_new();

	SCHECK(B != NULL, "tsrm_ctx_new() 在 php-fpm 里新建上下文成功");
	if (B) {
		tsrm_ctx_switch(B);
		SCHECK(tsrm_ctx_current() == B && tsrm_ctx_check_consistency(),
			"切入 B 后 tsrm_ctx_current()==B 且 pthread key 一致");
		SCHECK(php_request_startup() == SUCCESS, "在 B 里 php_request_startup() 成功");
		SG(headers_sent) = true;
		SG(request_info).no_headers = 1;
		zend_eval_string("$who='B';", NULL, "fpm_selftest");

		tsrm_ctx_switch(A);
		SCHECK(tsrm_ctx_current() == A, "切回 A 后 tsrm_ctx_current()==A");

		tsrm_ctx_switch(B);
		zval *who = zend_hash_str_find(&EG(symbol_table), "who", sizeof("who") - 1);
		SCHECK(who && Z_TYPE_P(who) == IS_STRING && !strcmp(Z_STRVAL_P(who), "B"),
			"切回 B 后 $who 仍是 'B'（状态被正确保留）");
		php_request_shutdown((void *) 0);

		tsrm_ctx_switch(A);
		SCHECK(tsrm_ctx_free(B), "释放 B 成功");
	}

	int fcgi_peer_ok = 0, fcgi_log_state_ok = 0;
	int fcgi_test = php_coro_fpm_selftest_fastcgi(&fcgi_peer_ok, &fcgi_log_state_ok);
	SCHECK(fcgi_test == 0, "FastCGI 非阻塞 accept + 请求记录读取通过（失败阶段=%d）", fcgi_test);
	SCHECK(fcgi_peer_ok, "多个 fcgi_request 各自保留正确的客户端 IP（127.0.0.1 / 127.0.0.2）");
	SCHECK(fcgi_log_state_ok, "FastCGI 日志首条消息状态按 request 隔离，并可为 keepalive 下一请求重置");

	SCHECK(php_coro_init(0), "php_coro_init() 在 php-fpm 里成功（调度器 + epoll 就绪）");
	php_coro_selftest_saved_interrupt = zend_interrupt_function;
	php_coro_selftest_interrupt_chain_calls = 0;
	zend_interrupt_function = php_coro_selftest_interrupt_chain;
	SCHECK(fpm_request_trace_interrupt_activate() == SUCCESS,
		"install FPM VM interrupt wrapper while preserving the existing callback chain");

	php_coro_selftest_job j1 = {0}, j2 = {0};
	j1.id = "R1";
	j2.id = "R2";
	php_coro_hook_stats hooks_before, hooks_after;
	php_coro_hook_get_stats(&hooks_before);
	double t0 = php_coro_selftest_now_ms();
	php_coro_spawn(php_coro_selftest_worker, &j1);
	php_coro_spawn(php_coro_selftest_worker, &j2);
	php_coro_run();
	double elapsed = php_coro_selftest_now_ms() - t0;
	php_coro_hook_get_stats(&hooks_after);

	SCHECK(j1.ok && j2.ok, "2 个协程各自的 $who 在各自上下文里正确且互不串扰");
	SCHECK(j1.body_fd_ok && j2.body_fd_ok,
		"request_body_fd 作为 ZEND_TLS 随 TSRM context 隔离（R1=101/R2=202，yield 后均保持）");
	SCHECK(j1.trace_ok && j2.trace_ok,
		"在各自 coroutine TSRM/Zend context 内捕获 request-keyed POD stack snapshot");
	SCHECK(j1.trace_snapshot.request_key == 101 && j2.trace_snapshot.request_key == 202
		&& strcmp(j1.trace_snapshot.frames[0].function, j2.trace_snapshot.frames[0].function)
		&& !strcmp(j1.trace_snapshot.frames[0].filename, j2.trace_snapshot.frames[0].filename),
		"两个 coroutine 的 POD snapshots 保持各自 frame 文本、位置和 generation key");
	SCHECK(j1.interrupt_trace_ok && j2.interrupt_trace_ok
		&& j1.interrupt_snapshot.request_key == 101 && j2.interrupt_snapshot.request_key == 202,
		"keyed pending trace is captured by the chained Zend VM interrupt callback at a safe point");
	fpm_request_trace_interrupt_deactivate();
	SCHECK(zend_interrupt_function == php_coro_selftest_interrupt_chain
		&& php_coro_selftest_interrupt_chain_calls == 2,
		"FPM VM interrupt wrapper invokes the previous callback once per safe point and restores it");
	zend_interrupt_function = php_coro_selftest_saved_interrupt;
	php_coro_selftest_saved_interrupt = NULL;
	SCHECK(hooks_after.yields >= hooks_before.yields + 2,
		"php-fpm 主可执行文件内的 libc usleep hook 确实让出（yield 计数 %llu -> %llu）",
		(unsigned long long) hooks_before.yields, (unsigned long long) hooks_after.yields);
	SCHECK(elapsed < 250.0, "2 个协程各 usleep(150ms) 在 php-fpm 里并发完成，总耗时 %.1fms（串行应为 300ms）", elapsed);

	fpm_request_trace_interrupt_deactivate();
	php_coro_shutdown();

	fprintf(stderr, "\nchecks=%d fails=%d\n", checks, fails);
	return fails ? 1 : 0;
#undef SCHECK
}
#endif /* PHP_COROUTINE && ZEND_DEBUG */

#define FPM_HANDLE_REQUEST_TERMINATED 1

static int fpm_handle_request(fcgi_request *request)
{
	char *primary_script = NULL;
	zend_file_handle file_handle;
	bool file_handle_initialized = false;
	bool request_started = false;
	bool bailed_out = false;
	bool cleanup_bailed_out = false;
	zend_result startup_result = FAILURE;

#ifdef ZEND_DEBUG
	{
		const char *request_query = FCGI_GETENV(request, "QUERY_STRING");
		const char *drop_context_query = getenv("PHP_FPM_TEST_DROP_REQUEST_CONTEXT_QUERY");
		const char *duplicate_context_query = getenv("PHP_FPM_TEST_DUPLICATE_REQUEST_CONTEXT_QUERY");
#ifdef PHP_COROUTINE
		const char *legacy_begin_query = getenv("PHP_FPM_TEST_LEGACY_BEGIN_QUERY");
		const char *legacy_accept_query = getenv("PHP_FPM_TEST_LEGACY_ACCEPT_QUERY");
		const char *legacy_lifecycle_query = getenv("PHP_FPM_TEST_LEGACY_LIFECYCLE_QUERY");
		const char *tracker_admission_query = getenv("PHP_FPM_TEST_REQUEST_TRACKER_ADMISSION_QUERY");
#endif
		if (drop_context_query && request_query && !strcmp(drop_context_query, request_query)) {
			(void) fpm_request_debug_drop_context_for(request);
		}
		if (duplicate_context_query && request_query && !strcmp(duplicate_context_query, request_query)) {
			fpm_request_reading_headers_for(request);
		}
#ifdef PHP_COROUTINE
		if (legacy_begin_query && request_query && !strcmp(legacy_begin_query, request_query)) {
			fpm_request_reading_headers();
		}
		if (legacy_accept_query && request_query && !strcmp(legacy_accept_query, request_query)) {
			fpm_request_connection_accepted();
		}
		if (legacy_lifecycle_query && request_query && !strcmp(legacy_lifecycle_query, request_query)) {
			fpm_request_info();
			fpm_request_executing();
			fpm_request_end();
			fpm_request_finished();
		}
		if (tracker_admission_query && request_query && !strcmp(tracker_admission_query, request_query)) {
			(void) fpm_request_debug_corrupt_tracker_idle_for(request);
		}
#endif
	}
#endif
	if (UNEXPECTED(fpm_request_connection_accounting_has_failed()
		|| !fpm_request_context_is_valid_for(request))) {
		zlog(ZLOG_ALERT, "refusing to execute FastCGI request without valid keyed request and connection accounting");
		return -1;
	}

	request_body_fd = -1;
	fcgi_request_set_log_started(request, 0);
	SG(server_context) = (void *) request;
	init_request_info();
	fpm_request_info_for(request);
	if (UNEXPECTED(fpm_request_connection_accounting_has_failed())) {
		zlog(ZLOG_ALERT, "refusing PHP request startup after keyed request-info ownership failure");
		SG(server_context) = NULL;
		return -1;
	}

	zend_try {
		startup_result = php_request_startup();
	} zend_catch {
		bailed_out = true;
	} zend_end_try();
	if (bailed_out || UNEXPECTED(startup_result == FAILURE)) {
		fcgi_finish_request(request, 1);
		request_body_fd = -2;
		SG(server_context) = NULL;
		return -1;
	}
	request_started = true;
#ifdef PHP_COROUTINE
#ifdef ZEND_DEBUG
	{
		const char *request_query = FCGI_GETENV(request, "QUERY_STRING");
		const char *owner_mismatch_query = getenv("PHP_FPM_TEST_REQUEST_OWNER_QUERY");
		const char *slot_mismatch_query = getenv("PHP_FPM_TEST_REQUEST_SLOT_QUERY");
		const char *tracker_idle_query = getenv("PHP_FPM_TEST_REQUEST_TRACKER_QUERY");
		if (owner_mismatch_query && request_query && !strcmp(owner_mismatch_query, request_query)) {
			(void) fpm_request_debug_corrupt_owner_for(request);
		}
		if (slot_mismatch_query && request_query && !strcmp(slot_mismatch_query, request_query)) {
			(void) fpm_request_debug_corrupt_slot_key_for(request);
		}
		if (tracker_idle_query && request_query && !strcmp(tracker_idle_query, request_query)) {
			(void) fpm_request_debug_corrupt_tracker_idle_for(request);
		}
	}
#endif
#endif

	zend_try {
	if (UNEXPECTED(!SG(request_info).request_method)) {
		goto request_body_done;
	}

	if (UNEXPECTED(fpm_status_handle_request())) {
		goto request_body_done;
	}

	if (UNEXPECTED(!SG(request_info).path_translated)) {
		zend_try {
			zlog(ZLOG_DEBUG, "Primary script unknown");
			SG(sapi_headers).http_response_code = 404;
			PUTS("File not found.\n");
		} zend_catch {
		} zend_end_try();
		goto request_body_done;
	}

	if (UNEXPECTED(fpm_php_limit_extensions(SG(request_info).path_translated))) {
		SG(sapi_headers).http_response_code = 403;
		PUTS("Access denied.\n");
		goto request_body_done;
	}

	/* php_fopen_primary_script() may destroy path_translated on failure. */
	primary_script = estrdup(SG(request_info).path_translated);
	file_handle_initialized = true;
	if (UNEXPECTED(php_fopen_primary_script(&file_handle) == FAILURE)) {
		zend_try {
			zlog(ZLOG_ERROR, "Unable to open primary script: %s (%s)", primary_script, strerror(errno));
			if (errno == EACCES) {
				SG(sapi_headers).http_response_code = 403;
				PUTS("Access denied.\n");
			} else {
				SG(sapi_headers).http_response_code = 404;
				PUTS("No input file specified.\n");
			}
		} zend_catch {
		} zend_end_try();
		/* For FastCGI, serve the next request after request cleanup. */
	} else {
		fpm_request_executing_for(request);
		if (fpm_request_connection_accounting_has_failed()) {
			bailed_out = true;
			cleanup_bailed_out = true;
			goto request_body_done;
		}
#if defined(PHP_COROUTINE) && ZEND_DEBUG
		bool trace_safepoint_test = SG(request_info).query_string
			&& strstr(SG(request_info).query_string, "fpm_trace=1") != NULL;
		unsigned long long trace_safepoint_key = 0;
		if (trace_safepoint_test) {
			trace_safepoint_key = fpm_request_trace_key_for(request);
			if (!trace_safepoint_key || !fpm_request_trace_request_for(request, trace_safepoint_key)) {
				zlog(ZLOG_WARNING, "FPM trace safe-point test could not queue request key %llu", trace_safepoint_key);
			}
		}
#endif
		EG(exit_status) = 0;
		zend_try {
			php_execute_script(&file_handle);
		} zend_catch {
			bailed_out = true;
		} zend_end_try();
#if defined(PHP_COROUTINE) && ZEND_DEBUG
		if (trace_safepoint_test) {
			fpm_request_trace_snapshot snapshot;
			if (fpm_request_copy_trace_snapshot_for(request, trace_safepoint_key, &snapshot)) {
				fpm_request_trace_frame *frame = snapshot.frame_count ? &snapshot.frames[0] : NULL;
				zlog(ZLOG_NOTICE, "FPM_TRACE_SAFEPOINT key=%llu frames=%u function=%s file=%s line=%u",
					trace_safepoint_key, snapshot.frame_count,
					frame ? frame->function : "", frame ? frame->filename : "", frame ? frame->line : 0);
			} else {
				zlog(ZLOG_WARNING, "FPM trace safe-point test did not capture request key %llu", trace_safepoint_key);
			}
		}
#endif
	}

request_body_done:
	/* Opcache may leave the handle on CG(open_files), but not on later requests. */
	if (file_handle_initialized && !file_handle.in_list) {
		zend_destroy_file_handle(&file_handle);
	}
	} zend_catch {
		bailed_out = true;
	} zend_end_try();

	if (EXPECTED(primary_script)) {
		efree(primary_script);
	}

	if (UNEXPECTED(request_body_fd != -1)) {
		close(request_body_fd);
	}
	request_body_fd = -2;

	if (UNEXPECTED(EG(exit_status) == 255)) {
		if (CGIG(error_header) && *CGIG(error_header) && !SG(headers_sent)) {
			sapi_header_line ctr = {0};
			ctr.line = CGIG(error_header);
			ctr.line_len = strlen(CGIG(error_header));
			sapi_header_op(SAPI_HEADER_REPLACE, &ctr);
		}
	}

	if (request_started) {
		zend_try {
			fpm_request_end_for(request);
			if (fpm_request_connection_accounting_has_failed()) {
				zlog(ZLOG_ALERT, "request-end lifecycle ownership/accounting failed; recycling worker");
				bailed_out = true;
				cleanup_bailed_out = true;
			}
			fpm_log_write(NULL);
		} zend_catch {
			zlog(ZLOG_WARNING, "FPM request-end cleanup bailed out; recycling worker");
			bailed_out = true;
			cleanup_bailed_out = true;
		} zend_end_try();
	}

	efree(SG(request_info).path_translated);
	SG(request_info).path_translated = NULL;

	if (request_started) {
		request_started = false;
		if (!fpm_request_shutdown_started_for(request)) {
			zlog(ZLOG_ALERT, "unable to mark keyed FPM request shutdown start; recycling worker");
			bailed_out = true;
			cleanup_bailed_out = true;
		}
		zend_try {
			php_request_shutdown((void *) 0);
			if (!fpm_request_shutdown_complete_for(request)) {
				zlog(ZLOG_ALERT, "unable to complete keyed FPM request shutdown; recycling worker");
				bailed_out = true;
				cleanup_bailed_out = true;
			}
		} zend_catch {
			zlog(ZLOG_WARNING, "FPM php_request_shutdown bailed out; recycling worker");
			bailed_out = true;
			cleanup_bailed_out = true;
		} zend_end_try();
	}

	SG(server_context) = NULL;
	if (fcgi_is_closed(request) && !fpm_request_complete_for(request)) {
		zlog(ZLOG_ALERT, "failed to complete FPM request connection accounting; recycling worker");
		bailed_out = true;
		cleanup_bailed_out = true;
	}
	fpm_stdio_flush_child();
	if (bailed_out && !cleanup_bailed_out && fpm_request_terminate_was_triggered_for(request)) {
		return FPM_HANDLE_REQUEST_TERMINATED;
	}
	return bailed_out ? -1 : 0;
}

#ifdef PHP_COROUTINE
static int fpm_coro_slot_context_payload_valid(const fpm_coro_connection_slot *slot, unsigned int index)
{
	if (!slot->context.server) {
		return !slot->context.token.index && !slot->context.token.generation;
	}
	return slot->context.token.index == index
		&& slot->context.token.generation == slot->generation;
}

static int fpm_coro_slot_counts_match(const fpm_coro_slot_pool *pool,
	unsigned int *pending_count, unsigned int *active_count)
{
	unsigned int i, j, pending = 0, active = 0;

	if (!pool) {
		return 0;
	}
	for (i = 0; i < pool->slot_count; i++) {
		const fpm_coro_connection_slot *slot = &pool->slots[i];
		switch (slot->state) {
			case FPM_CORO_SLOT_FREE:
				if (slot->sequence || slot->transport || slot->request || slot->request_active
					|| slot->context.server || slot->context.token.index || slot->context.token.generation) {
					return 0;
				}
				break;
			case FPM_CORO_SLOT_PENDING:
				if (!slot->generation || !slot->sequence || slot->sequence > pool->next_sequence
					|| slot->request || slot->request_active || slot->context.server
					|| slot->context.token.index || slot->context.token.generation) {
					return 0;
				}
				for (j = 0; j < i; j++) {
					if (pool->slots[j].state == FPM_CORO_SLOT_PENDING
						&& pool->slots[j].sequence == slot->sequence) {
						return 0;
					}
				}
				pending++;
				break;
			case FPM_CORO_SLOT_ACTIVE:
				if (!slot->generation || !slot->sequence || (slot->request_active && !slot->request)
					|| !fpm_coro_slot_context_payload_valid(slot, i)) {
					return 0;
				}
				active++;
				break;
			default:
				return 0;
		}
	}
	if (pending != pool->pending_count || active != pool->active_count
		|| active > pool->max_active || pool->slot_count > FPM_CORO_CONNECTION_SLOT_COUNT) {
		return 0;
	}
	if (pending_count) {
		*pending_count = pending;
	}
	if (active_count) {
		*active_count = active;
	}
	return 1;
}

static int fpm_coro_slot_rebase_pending_sequences(fpm_coro_slot_pool *pool)
{
	unsigned int pending_indices[FPM_CORO_MAX_PENDING_CONNECTIONS];
	unsigned int pending_count = 0, i, j;

	if (!pool || pool->pending_count > FPM_CORO_MAX_PENDING_CONNECTIONS) {
		return 0;
	}
	for (i = 0; i < pool->slot_count; i++) {
		if (pool->slots[i].state == FPM_CORO_SLOT_PENDING) {
			if (!pool->slots[i].sequence || pending_count >= FPM_CORO_MAX_PENDING_CONNECTIONS) {
				return 0;
			}
			pending_indices[pending_count++] = i;
		}
	}
	if (pending_count != pool->pending_count) {
		return 0;
	}

	for (i = 1; i < pending_count; i++) {
		unsigned int index = pending_indices[i];
		j = i;
		while (j > 0 && pool->slots[pending_indices[j - 1]].sequence > pool->slots[index].sequence) {
			pending_indices[j] = pending_indices[j - 1];
			j--;
		}
		pending_indices[j] = index;
	}
	for (i = 1; i < pending_count; i++) {
		if (pool->slots[pending_indices[i - 1]].sequence == pool->slots[pending_indices[i]].sequence) {
			return 0;
		}
	}
	for (i = 0; i < pending_count; i++) {
		pool->slots[pending_indices[i]].sequence = i + 1;
	}
	pool->next_sequence = pending_count;
	return 1;
}

static int fpm_coro_slot_enqueue(fpm_coro_slot_pool *pool, fpm_coro_slot_token *token)
{
	unsigned int i, pending_count;

	if (!pool || !token || !fpm_coro_slot_counts_match(pool, &pending_count, NULL)
		|| pending_count >= FPM_CORO_MAX_PENDING_CONNECTIONS) {
		return 0;
	}
	for (i = 0; i < pool->slot_count; i++) {
		fpm_coro_connection_slot *slot = &pool->slots[i];
		if (slot->state == FPM_CORO_SLOT_FREE) {
			if (pool->next_sequence == ULONG_MAX && !fpm_coro_slot_rebase_pending_sequences(pool)) {
				return 0;
			}
			slot->generation++;
			if (slot->generation == 0) {
				slot->generation++;
			}
			slot->state = FPM_CORO_SLOT_PENDING;
			slot->sequence = ++pool->next_sequence;
			pool->pending_count++;
			token->index = i;
			token->generation = slot->generation;
			return 1;
		}
	}
	return 0;
}

static int fpm_coro_slot_activate_next(fpm_coro_slot_pool *pool, fpm_coro_slot_token *token)
{
	unsigned int i, pending_count, active_count, oldest;
	unsigned long sequence = 0;

	if (!pool || !token || !fpm_coro_slot_counts_match(pool, &pending_count, &active_count)
		|| active_count >= pool->max_active || pending_count == 0) {
		return 0;
	}
	oldest = pool->slot_count;
	for (i = 0; i < pool->slot_count; i++) {
		fpm_coro_connection_slot *slot = &pool->slots[i];
		if (slot->state == FPM_CORO_SLOT_PENDING
			&& (oldest == pool->slot_count || slot->sequence < sequence)) {
			oldest = i;
			sequence = slot->sequence;
		}
	}
	if (oldest == pool->slot_count) {
		return 0;
	}
	pool->slots[oldest].state = FPM_CORO_SLOT_ACTIVE;
	pool->pending_count--;
	pool->active_count++;
	token->index = oldest;
	token->generation = pool->slots[oldest].generation;
	return 1;
}

static int fpm_coro_slot_set_transport(fpm_coro_slot_pool *pool, fpm_coro_slot_token token, fcgi_transport *transport)
{
	fpm_coro_connection_slot *slot;

	if (!pool || !transport || token.index >= pool->slot_count
		|| !fpm_coro_slot_counts_match(pool, NULL, NULL)) {
		return 0;
	}
	slot = &pool->slots[token.index];
	if (slot->state != FPM_CORO_SLOT_PENDING || slot->generation != token.generation || slot->transport) {
		return 0;
	}
	slot->transport = transport;
	return 1;
}

static fcgi_transport *fpm_coro_slot_take_transport(fpm_coro_slot_pool *pool, fpm_coro_slot_token token)
{
	fpm_coro_connection_slot *slot;
	fcgi_transport *transport;

	if (!pool || token.index >= pool->slot_count) {
		return NULL;
	}
	slot = &pool->slots[token.index];
	if ((slot->state != FPM_CORO_SLOT_PENDING && slot->state != FPM_CORO_SLOT_ACTIVE)
		|| slot->generation != token.generation) {
		return NULL;
	}
	transport = slot->transport;
	slot->transport = NULL;
	return transport;
}

static int fpm_coro_slot_release(fpm_coro_slot_pool *pool, fpm_coro_slot_token token)
{
	fpm_coro_connection_slot *slot;
	unsigned int pending_count, active_count;

	if (!pool || token.index >= pool->slot_count) {
		return 0;
	}
	slot = &pool->slots[token.index];
	if ((slot->state != FPM_CORO_SLOT_PENDING && slot->state != FPM_CORO_SLOT_ACTIVE)
		|| slot->generation != token.generation || slot->transport || slot->request || slot->request_active
		|| !fpm_coro_slot_counts_match(pool, &pending_count, &active_count)) {
		return 0;
	}
	if (slot->state == FPM_CORO_SLOT_PENDING) {
		if (!pool->pending_count) {
			return 0;
		}
		pool->pending_count--;
	} else {
		if (!pool->active_count) {
			return 0;
		}
		pool->active_count--;
	}
	slot->state = FPM_CORO_SLOT_FREE;
	slot->sequence = 0;
	slot->context.server = NULL;
	slot->context.token.index = 0;
	slot->context.token.generation = 0;
	return 1;
}

struct fpm_coro_server_s {
	int listen_fd;
	int max_requests;
	int requests;
	int result;
	bool stopping;
	bool failed;
	bool listener_watched;
	bool cooperative_terminate;
	fpm_coro_slot_pool connection_slots;
	unsigned int max_active; /* pm.max_coroutines, clamped to FPM_CORO_MAX_ACTIVE_CONNECTIONS_BOUND */
};

static int fpm_coro_slot_is_active(const fpm_coro_slot_pool *pool, fpm_coro_slot_token token)
{
	if (!pool || token.index >= pool->slot_count
		|| !fpm_coro_slot_counts_match(pool, NULL, NULL)) {
		return 0;
	}
	return pool->slots[token.index].state == FPM_CORO_SLOT_ACTIVE
		&& pool->slots[token.index].generation == token.generation;
}

/* Ownership is decided by the slot's own (index, generation) token and the context embedded in that slot;
 * no server-wide "the one active slot" mirror is involved, so more than one active slot can be represented. */
static fpm_coro_connection_slot *fpm_coro_context_slot(fpm_coro_connection_context *context)
{
	fpm_coro_connection_slot *slot;
	fpm_coro_server *server;
	fpm_coro_slot_token token;

	if (!context || !(server = context->server)) {
		return NULL;
	}
	token = context->token;
	if (!fpm_coro_slot_is_active(&server->connection_slots, token)) {
		return NULL;
	}
	slot = &server->connection_slots.slots[token.index];
	if (slot->context.server != server || slot->context.token.index != token.index
		|| slot->context.token.generation != token.generation) {
		return NULL;
	}
	return slot;
}

#if defined(PHP_COROUTINE) && ZEND_DEBUG
static unsigned int fpm_coro_context_slot_selftest(void)
{
	fpm_coro_server server = {0}, foreign_server;
	fpm_coro_connection_slot *slot, *sibling_slot;
	fpm_coro_slot_token active_token, sibling_token, reused_token;
	fpm_coro_connection_context stale_context, wrong_generation_context, foreign_context, released_context, sibling_context;
	int sibling_rejected, sibling_payload_rejected, sibling_released;
	unsigned int result = 0;

	server.max_active = FPM_CORO_SELFTEST_MAX_ACTIVE;
	fpm_coro_slot_pool_init(&server.connection_slots, server.max_active);

	if (!fpm_coro_slot_enqueue(&server.connection_slots, &active_token)
		|| !fpm_coro_slot_activate_next(&server.connection_slots, &active_token)) {
		return 0;
	}
	slot = &server.connection_slots.slots[active_token.index];
	slot->request = (fcgi_request *) (void *) &server;
	slot->request_active = true;
	slot->context.server = &server;
	slot->context.token = active_token;
	if (fpm_coro_context_slot(&slot->context) == slot
		&& slot->request && slot->request_active) {
		result |= 1u << 0;
	}
	if (fpm_coro_slot_counts_match(&server.connection_slots, NULL, NULL)) {
		result |= 1u << 5;
	}
	fpm_coro_connection_context saved_context = slot->context;
	slot->context.token.index = (active_token.index + 1) % server.connection_slots.slot_count;
	if (!fpm_coro_slot_counts_match(&server.connection_slots, NULL, NULL)) {
		result |= 1u << 6;
	}
	slot->context = saved_context;
	slot->context.token.generation++;
	if (!fpm_coro_slot_counts_match(&server.connection_slots, NULL, NULL)) {
		result |= 1u << 7;
	}
	slot->context = saved_context;
	/* A context may only name a slot that is ACTIVE with its own generation: a pending sibling is not an owner. */
	if (fpm_coro_slot_enqueue(&server.connection_slots, &sibling_token)) {
		sibling_slot = &server.connection_slots.slots[sibling_token.index];
		sibling_context.server = &server;
		sibling_context.token = sibling_token;
		sibling_rejected = !fpm_coro_context_slot(&sibling_context);
		sibling_slot->context.server = &server;
		sibling_slot->context.token = sibling_token;
		sibling_payload_rejected = !fpm_coro_slot_counts_match(&server.connection_slots, NULL, NULL)
			&& !fpm_coro_context_slot(&sibling_context);
		sibling_slot->context.server = NULL;
		sibling_slot->context.token.index = 0;
		sibling_slot->context.token.generation = 0;
		sibling_released = fpm_coro_slot_release(&server.connection_slots, sibling_token);
		if (sibling_rejected && sibling_payload_rejected && sibling_released
			&& fpm_coro_context_slot(&slot->context) == slot) {
			result |= 1u << 4;
		}
	}

	stale_context = slot->context;
	wrong_generation_context = stale_context;
	wrong_generation_context.token.generation++;
	foreign_context = stale_context;
	foreign_context.token.index = server.connection_slots.slot_count;
	if (!fpm_coro_context_slot(&wrong_generation_context) && !fpm_coro_context_slot(&foreign_context)) {
		result |= 1u << 1;
	}

	foreign_server = server;
	foreign_context = slot->context;
	foreign_context.server = &foreign_server;
	if (!fpm_coro_context_slot(&foreign_context)) {
		result |= 1u << 2;
	}

	slot->request = NULL;
	if (!fpm_coro_slot_counts_match(&server.connection_slots, NULL, NULL)
		&& !fpm_coro_context_slot(&slot->context)) {
		result |= 1u << 8;
	}
	slot->request = (fcgi_request *) (void *) &server;

	slot->request = NULL;
	slot->request_active = false;
	if (fpm_coro_slot_release(&server.connection_slots, active_token)) {
		released_context = slot->context;
		if (!released_context.server && !fpm_coro_context_slot(&released_context)
			&& fpm_coro_slot_enqueue(&server.connection_slots, &reused_token)
			&& reused_token.index == active_token.index
			&& reused_token.generation != active_token.generation
			&& fpm_coro_slot_activate_next(&server.connection_slots, &reused_token)) {
			slot = &server.connection_slots.slots[reused_token.index];
			slot->context.server = &server;
			slot->context.token = reused_token;
			if (!fpm_coro_context_slot(&stale_context)
				&& fpm_coro_context_slot(&slot->context) == slot) {
				result |= 1u << 3;
			}
			slot->request = NULL;
			slot->request_active = false;
			(void) fpm_coro_slot_release(&server.connection_slots, reused_token);
		}
	}
	return result;
}
#endif /* PHP_COROUTINE && ZEND_DEBUG */

static zend_result fpm_coro_watch_listener(fpm_coro_server *server);
static zend_result fpm_coro_dispatch_next(fpm_coro_server *server);
static zend_result fpm_coro_dispatch_one(fpm_coro_server *server);
static void fpm_coro_drain_pending(fpm_coro_server *server);
static void fpm_coro_connection(void *arg);
static bool fpm_coro_io_terminate_pending(void *arg);
static void fpm_coro_listener_ready(int fd, uint32_t revents, void *arg);
static void fpm_coro_unwatch_listener(fpm_coro_server *server);
static unsigned int fpm_coro_server_live_requests(fpm_coro_server *server);

static int fpm_coro_keepalive_wait_decision(int connection_ready, unsigned int pending_count)
{
	if (connection_ready) {
		return 1;
	}
	if (pending_count) {
		return 0;
	}
	return -1;
}

static int fpm_coro_keepalive_remaining_ms(const struct timeval *deadline)
{
	struct timeval now, remaining;

	if (fpm_clock_get(&now) != 0) {
		return -1;
	}
	timersub(deadline, &now, &remaining);
	if (remaining.tv_sec < 0 || (remaining.tv_sec == 0 && remaining.tv_usec <= 0)) {
		return 0;
	}
	if (remaining.tv_sec >= 5) {
		return 5000;
	}
	return (int) (remaining.tv_sec * 1000 + (remaining.tv_usec + 999) / 1000);
}

/* An idle keepalive connection gives up its slot only when a queued connection cannot be admitted
 * otherwise, i.e. the worker already runs pm.max_coroutines connections. */
static int fpm_coro_keepalive_must_yield(fpm_coro_server *server)
{
	return server->connection_slots.pending_count > 0
		&& server->connection_slots.active_count >= server->max_active;
}

static int fpm_coro_wait_keepalive(fpm_coro_server *server, fcgi_request *request)
{
	php_coro_waitfd waits[2] = {
		{ fcgi_request_fd(request), PHP_POLL_READ, 0 },
		{ server->listen_fd, PHP_POLL_READ, 0 },
	};
	struct timeval deadline;
	int decision = fpm_coro_keepalive_wait_decision(
		fcgi_request_has_pending_data(request) > 0, fpm_coro_keepalive_must_yield(server));

	if (decision >= 0) {
		return decision;
	}
	if (fpm_clock_get(&deadline) != 0) {
		return -1;
	}
	deadline.tv_sec += 5;

	while (true) {
		int timeout_ms = fpm_coro_keepalive_remaining_ms(&deadline);
		if (timeout_ms <= 0) {
			return timeout_ms;
		}
		int result = php_coro_wait_fds(waits, 2, timeout_ms);
		if (result == PHP_CORO_TIMEOUT) {
			return 0;
		}
		if (result != PHP_CORO_READY) {
			return -1;
		}
		if (waits[1].revents & (PHP_POLL_ERROR | PHP_POLL_HUP | PHP_POLL_RDHUP)) {
			return -1;
		}
		decision = fpm_coro_keepalive_wait_decision(
			(waits[0].revents & (PHP_POLL_READ | PHP_POLL_ERROR | PHP_POLL_HUP | PHP_POLL_RDHUP))
				|| fcgi_request_has_pending_data(request) > 0,
			fpm_coro_keepalive_must_yield(server));
		if (decision >= 0) {
			return decision;
		}
	}
}



static void fpm_coro_drain_pending(fpm_coro_server *server)
{
	unsigned int i;

	for (i = 0; i < server->connection_slots.slot_count; i++) {
		fpm_coro_connection_slot *slot = &server->connection_slots.slots[i];
		if (slot->state == FPM_CORO_SLOT_PENDING) {
			fpm_coro_slot_token token = { i, slot->generation };
			fcgi_transport *transport = fpm_coro_slot_take_transport(&server->connection_slots, token);
			if (transport) {
				fcgi_transport_close(transport);
			}
			if (!fpm_coro_slot_release(&server->connection_slots, token)) {
				zlog(ZLOG_ALERT, "failed to release pending FPM transport slot during drain");
				server->failed = true;
			}
		}
	}
}

static void fpm_coro_cleanup_connections(fpm_coro_server *server)
{
	unsigned int i;

	fpm_coro_drain_pending(server);
	for (i = 0; i < server->connection_slots.slot_count; i++) {
		fpm_coro_connection_slot *slot = &server->connection_slots.slots[i];
		fpm_coro_slot_token token = { i, slot->generation };

		if (slot->request) {
			if (!fcgi_is_closed(slot->request)) {
				fcgi_close(slot->request, 1, 0);
			}
			fcgi_destroy_request(slot->request);
			slot->request = NULL;
			slot->request_active = false;
		}
		if (slot->transport) {
			fcgi_transport *transport = fpm_coro_slot_take_transport(&server->connection_slots, token);
			if (transport) {
				fcgi_transport_close(transport);
			}
		}
		if (slot->state != FPM_CORO_SLOT_FREE
			&& !fpm_coro_slot_release(&server->connection_slots, token)) {
			zlog(ZLOG_ALERT, "failed to release FPM connection slot during worker cleanup");
			server->failed = true;
		}
	}
}

/* Admit connections until the worker runs pm.max_coroutines active connections or the pending queue is
 * empty. Each admitted connection gets its own slot, request and coroutine. */
static zend_result fpm_coro_dispatch_next(fpm_coro_server *server)
{
	zend_result result = SUCCESS;

	do {
		result = fpm_coro_dispatch_one(server);
	} while (result == SUCCESS && !server->stopping
		&& server->connection_slots.active_count < server->max_active
		&& server->connection_slots.pending_count > 0);

	return result;
}

static zend_result fpm_coro_dispatch_one(fpm_coro_server *server)
{
	fcgi_transport *transport;
	fcgi_request *request;
	fpm_coro_connection_slot *slot;
	fpm_coro_slot_token token;

	if (server->connection_slots.active_count >= server->max_active) {
		return SUCCESS;
	}
	if (server->stopping || fcgi_in_shutdown()) {
		server->stopping = true;
		fpm_coro_drain_pending(server);
		return SUCCESS;
	}
	if (server->connection_slots.pending_count == 0) {
		return fpm_coro_watch_listener(server);
	}
	if (!fpm_coro_slot_activate_next(&server->connection_slots, &token)) {
		zlog(ZLOG_ALERT, "unable to promote pending FPM transport to active slot");
		server->failed = true;
		server->stopping = true;
		fpm_coro_drain_pending(server);
		return FAILURE;
	}
	slot = &server->connection_slots.slots[token.index];
	transport = fpm_coro_slot_take_transport(&server->connection_slots, token);
	if (!transport) {
		zlog(ZLOG_ALERT, "pending FPM connection slot has no transport");
		fpm_coro_slot_release(&server->connection_slots, token);
		server->failed = true;
		server->stopping = true;
		fpm_coro_drain_pending(server);
		return FAILURE;
	}
	request = fpm_init_request(server->listen_fd);
	if (!request) {
		fcgi_transport_close(transport);
		fpm_coro_slot_release(&server->connection_slots, token);
		zlog(ZLOG_ERROR, "unable to allocate FastCGI request state for pending transport");
		server->failed = true;
		server->stopping = true;
		fpm_coro_drain_pending(server);
		return FAILURE;
	}
	if (fcgi_request_adopt_transport(request, transport) != 0) {
		fcgi_transport_close(transport);
		fcgi_destroy_request(request);
		fpm_coro_slot_release(&server->connection_slots, token);
		zlog(ZLOG_ERROR, "unable to adopt pending FastCGI transport");
		server->failed = true;
		server->stopping = true;
		fpm_coro_drain_pending(server);
		return FAILURE;
	}
	slot->request = request;
	slot->request_active = false;
	slot->context.server = server;
	slot->context.token = token;
	if (UNEXPECTED(!fpm_request_connection_accepted_for(request))) {
		zlog(ZLOG_ERROR, "unable to account for accepted FPM connection");
		fcgi_close(request, 1, 0);
		fcgi_destroy_request(request);
		slot->request = NULL;
		memset(&slot->context, 0, sizeof(slot->context));
		fpm_coro_slot_release(&server->connection_slots, token);
		server->failed = true;
		server->stopping = true;
		fpm_coro_drain_pending(server);
		return FAILURE;
	}
	if (UNEXPECTED(!php_coro_spawn(fpm_coro_connection, &slot->context))) {
		zlog(ZLOG_ERROR, "unable to spawn FPM connection coroutine");
		fcgi_close(request, 1, 0);
		fcgi_destroy_request(request);
		slot->request = NULL;
		memset(&slot->context, 0, sizeof(slot->context));
		fpm_coro_slot_release(&server->connection_slots, token);
		server->failed = true;
		server->stopping = true;
		fpm_coro_drain_pending(server);
		return FAILURE;
	}
	if (server->connection_slots.pending_count < FPM_CORO_MAX_PENDING_CONNECTIONS) {
		fpm_coro_watch_listener(server);
	}
	return SUCCESS;
}

static bool fpm_coro_listener_events_are_terminal(uint32_t revents)
{
	return (revents & (PHP_POLL_ERROR | PHP_POLL_HUP | PHP_POLL_RDHUP)) != 0;
}

static void fpm_coro_listener_ready(int fd, uint32_t revents, void *arg)
{
	fpm_coro_server *server = arg;

	if (server->stopping || fcgi_in_shutdown()) {
		server->stopping = true;
		if (server->listener_watched) {
			php_coro_unwatch_fd(fd);
			server->listener_watched = false;
		}
		fpm_coro_drain_pending(server);
		return;
	}
	if (fpm_coro_listener_events_are_terminal(revents)) {
		server->failed = !fcgi_in_shutdown();
		server->stopping = true;
		if (server->failed) {
			zlog(ZLOG_ERROR, "FPM listener fd=%d reported terminal readiness revents=0x%x; recycling worker", fd, revents);
		}
		if (server->listener_watched) {
			php_coro_unwatch_fd(fd);
			server->listener_watched = false;
		}
		fpm_coro_drain_pending(server);
		return;
	}
	if (!(revents & PHP_POLL_READ)) {
		return;
	}

	/* Like a stock worker: take only what this worker can run itself (running requests plus what is already
	 * queued here; an idle keepalive connection gives up its slot). The rest stays in the listen backlog for
	 * idle workers instead of waiting behind a long request here. */
	while (server->connection_slots.pending_count < FPM_CORO_MAX_PENDING_CONNECTIONS
			&& fpm_coro_server_live_requests(server) + server->connection_slots.pending_count < server->max_active) {
		fcgi_transport *transport = NULL;
		fpm_coro_slot_token token;
		int accepted = fcgi_accept_transport(server->listen_fd, &transport);

		if (accepted == 0 || accepted == FCGI_ACCEPT_REJECTED) {
			break;
		}
		if (accepted < 0) {
			server->failed = !fcgi_in_shutdown();
			server->stopping = true;
			break;
		}
		if (!fpm_coro_slot_enqueue(&server->connection_slots, &token)) {
			zlog(ZLOG_ALERT, "FPM pending transport queue capacity invariant failed");
			fcgi_transport_close(transport);
			server->failed = true;
			server->stopping = true;
			break;
		}
		if (!fpm_coro_slot_set_transport(&server->connection_slots, token, transport)) {
			zlog(ZLOG_ALERT, "FPM pending transport slot ownership invariant failed");
			fcgi_transport_close(transport);
			fpm_coro_slot_release(&server->connection_slots, token);
			server->failed = true;
			server->stopping = true;
			break;
		}
		if (server->connection_slots.active_count < server->max_active
			&& fpm_coro_dispatch_next(server) == FAILURE) {
			break;
		}
	}

	if (server->stopping || server->connection_slots.pending_count >= FPM_CORO_MAX_PENDING_CONNECTIONS
			|| fpm_coro_server_live_requests(server) + server->connection_slots.pending_count >= server->max_active) {
		fpm_coro_unwatch_listener(server);	/* watched again when a request ends or a pending transport is dispatched */
	}
	if (server->stopping) {
		fpm_coro_drain_pending(server);
	}
}

static void fpm_coro_unwatch_listener(fpm_coro_server *server)
{
	if (server->listener_watched) {
		php_coro_unwatch_fd(server->listen_fd);
		server->listener_watched = false;
	}
}

static zend_result fpm_coro_watch_listener(fpm_coro_server *server)
{
	if (server->stopping || fcgi_in_shutdown()) {
		return FAILURE;
	}
	if (server->connection_slots.active_count == 0
		&& server->connection_slots.pending_count == 0) {
		fpm_request_accepting();
		if (fpm_request_connection_accounting_has_failed()) {
			zlog(ZLOG_ALERT, "legacy FPM accepting transition failed connection accounting validation");
			server->failed = true;
			server->stopping = true;
			fpm_coro_drain_pending(server);
			return FAILURE;
		}
		if (fcgi_in_shutdown()) {
			server->stopping = true;
			fpm_coro_drain_pending(server);
			return FAILURE;
		}
	}
	if (server->listener_watched
		|| server->connection_slots.pending_count >= FPM_CORO_MAX_PENDING_CONNECTIONS) {
		return SUCCESS;
	}
	if (php_coro_watch_fd(server->listen_fd, PHP_POLL_READ, fpm_coro_listener_ready, server) == FAILURE) {
		zlog(ZLOG_ERROR, "unable to watch FPM listener fd=%d", server->listen_fd);
		server->failed = true;
		server->stopping = true;
		return FAILURE;
	}
	server->listener_watched = true;
	return SUCCESS;
}

static bool fpm_coro_io_terminate_pending(void *arg)
{
	fpm_coro_connection_context *context = arg;
	fpm_coro_connection_slot *slot = fpm_coro_context_slot(context);
	unsigned long long key;
	unsigned int pending;

	if (!slot || !slot->request || !slot->request_active) {
		return false;
	}
	if (fpm_request_terminate_interrupt_pending_for(slot->request)) {
		return true;
	}
	key = fpm_request_trace_key_for(slot->request);
	if (!key) {
		return false;
	}
	pending = fpm_request_pending_mailbox_peek_for(slot->request, key);
	if (pending & FPM_REQUEST_MAILBOX_TERMINATE) {
		(void) fpm_request_terminate_pending_take_for(slot->request, key);
	}
	return fpm_request_terminate_interrupt_pending_for(slot->request);
}

static void fpm_coro_connection(void *arg)
{
	fpm_coro_connection_context *context = arg;
	fpm_coro_server *server = context ? context->server : NULL;
	fpm_coro_connection_slot *slot = fpm_coro_context_slot(context);
	fcgi_request *request;
	bool keepalive_idle = false;
	unsigned int management_records_since_yield = 0;
	unsigned int keepalive_requests_since_yield = 0;

	if (!slot || !slot->request) {
		if (server) {
			server->failed = true;
			server->stopping = true;
		}
		return;
	}
	request = slot->request;

	while (!server->stopping && !fcgi_in_shutdown()) {
		if (!keepalive_idle) {
			if (fcgi_request_set_read_timeout_ms(request, 5000) != 0) {
				server->failed = true;
				server->stopping = true;
				break;
			}
			int ready = php_coro_wait_fd(fcgi_request_fd(request), PHP_POLL_READ, 5000);
			if (ready == PHP_CORO_TIMEOUT || ready == PHP_CORO_CANCEL) {
				break;
			}
			if (ready != PHP_CORO_READY) {
				server->failed = !fcgi_in_shutdown();
				server->stopping = server->failed;
				break;
			}
		}
		if (keepalive_idle) {
			int ready = fpm_coro_wait_keepalive(server, request);
			if (ready == 0) {
				break;
			}
			if (ready < 0) {
				server->failed = !fcgi_in_shutdown();
				server->stopping = server->failed;
				break;
			}
			if (fcgi_request_set_read_timeout_ms(request, 5000) != 0) {
				server->failed = true;
				server->stopping = true;
				break;
			}
			int skipped_stdin = fcgi_request_skip_empty_stdin(request);
			if (skipped_stdin == FCGI_REQUEST_SKIP_CLOSED) {
				break;
			}
			if (skipped_stdin == FCGI_REQUEST_SKIP_INCOMPLETE) {
				if (fpm_coro_keepalive_must_yield(server)) {
					break;
				}
			} else if (skipped_stdin < 0) {
				server->failed = true;
				server->stopping = true;
				break;
			}
			if (skipped_stdin > 0) {
				(void) fcgi_request_set_read_timeout_ms(request, 0);
				continue;
			}
		}
		int read_result = fcgi_read_request(request);
		(void) fcgi_request_set_read_timeout_ms(request, 0);
		if (read_result == 2) {
			if (!keepalive_idle) {
				fcgi_request_on_accept(request);
				if (fpm_request_connection_accounting_has_failed()) {
					zlog(ZLOG_ALERT, "connection accounting failed while entering keepalive; recycling worker");
					server->failed = true;
					server->stopping = true;
					break;
				}
				keepalive_idle = true;
			}
			if (++management_records_since_yield >= FPM_CORO_MANAGEMENT_RECORD_YIELD_BUDGET) {
				management_records_since_yield = 0;
				if (php_coro_sleep_ms(1) == PHP_CORO_ERROR) {
					server->failed = true;
					server->stopping = true;
					break;
				}
				if (fpm_coro_keepalive_must_yield(server)) {
					break;
				}
			}
			continue;
		}
		if (read_result != 1) {
			break;
		}
		keepalive_idle = false;
		management_records_since_yield = 0;

		slot->request_active = true;
		if (fpm_coro_server_live_requests(server) >= server->max_active) {
			fpm_coro_unwatch_listener(server);	/* busy like a stock worker that is running a request */
		}
		bool io_cancel_callback_set = !server->cooperative_terminate
			|| php_coro_set_io_cancel_callback(fpm_coro_io_terminate_pending, context);
		int request_result = io_cancel_callback_set ? fpm_handle_request(request) : -1;
		if (server->cooperative_terminate && io_cancel_callback_set
			&& !php_coro_set_io_cancel_callback(NULL, NULL)) {
			zlog(ZLOG_ALERT, "unable to clear FPM cooperative I/O cancellation callback");
			request_result = -1;
		}
		if (!io_cancel_callback_set) {
			zlog(ZLOG_ALERT, "unable to enable FPM cooperative I/O cancellation callback");
		}
		if (UNEXPECTED(SG(server_context) != NULL)) {
			zlog(ZLOG_ALERT, "FPM request context was not cleared after request shutdown");
			SG(server_context) = NULL;
			request_result = -1;
		}
		server->requests++;
		if (request_result < 0) {
			(void) fpm_request_complete_for(request);
			slot->request_active = false;
			server->failed = true;
			server->stopping = true;
			break;
		}
		if (server->max_requests && server->requests >= server->max_requests) {
			fcgi_request_set_keep(request, 0);
			server->stopping = true;
			fcgi_terminate();
		}
		if (request_result == FPM_HANDLE_REQUEST_TERMINATED) {
			if (!fpm_request_complete_for(request)) {
				server->failed = true;
				server->stopping = true;
			}
			slot->request_active = false;
			fcgi_close(request, 1, 0);
			break;
		}

		fcgi_finish_request(request, 0);
		if (!fpm_request_complete_for(request)) {
			zlog(ZLOG_ALERT, "unable to reconcile FPM connection state after request completion; recycling worker");
			server->failed = true;
			server->stopping = true;
		}
		slot->request_active = false;
		if (fcgi_is_closed(request) || server->stopping || fcgi_in_shutdown()) {
			break;
		}
		if (server->connection_slots.pending_count > 0) {
			fpm_coro_dispatch_next(server);
		}
		(void) fpm_coro_watch_listener(server);
		fcgi_request_on_accept(request);
		if (fpm_request_connection_accounting_has_failed()) {
			zlog(ZLOG_ALERT, "connection accounting failed while entering keepalive; recycling worker");
			server->failed = true;
			server->stopping = true;
			break;
		}
		keepalive_idle = true;
		if (++keepalive_requests_since_yield >= FPM_CORO_KEEPALIVE_REQUEST_YIELD_BUDGET) {
			keepalive_requests_since_yield = 0;
			if (php_coro_sleep_ms(1) == PHP_CORO_ERROR) {
				server->failed = true;
				server->stopping = true;
				break;
			}
			if (fpm_coro_keepalive_must_yield(server)) {
				break;
			}
		}
	}

	if (!fcgi_is_closed(request)) {
		fcgi_close(request, 1, 0);
	}
	if (fcgi_is_closed(request) && !fpm_request_complete_for(request)) {
		zlog(ZLOG_ALERT, "unable to reconcile FPM connection state during coroutine teardown");
		server->failed = true;
		server->stopping = true;
	}
	fcgi_destroy_request(request);
	slot->request = NULL;
	slot->request_active = false;
	if (!fpm_coro_slot_release(&server->connection_slots, context->token)) {
		zlog(ZLOG_ALERT, "FPM connection admission slot release failed");
		server->failed = true;
		server->stopping = true;
	}

	if (fcgi_in_shutdown()) {
		server->stopping = true;
	}
	if (server->stopping || server->failed || fcgi_in_shutdown()) {
		server->stopping = true;
		fpm_coro_drain_pending(server);
	} else {
		fpm_coro_dispatch_next(server);
	}
}

static void fpm_coro_trace_mailbox_poll(fpm_coro_server *server)
{
	fpm_coro_slot_pool *pool = &server->connection_slots;
	unsigned long long key;
	unsigned int pending, i;

	if (!php_coro_current_id() || !fpm_coro_slot_counts_match(pool, NULL, NULL)) {
		return;
	}
	for (i = 0; i < server->connection_slots.slot_count; i++) {
		fpm_coro_connection_slot *slot = &pool->slots[i];
		fcgi_request *request = slot->request;

		/* Every active request is visited; a corrupt pool is not allowed to hide or redirect a mailbox. */
		if (slot->state != FPM_CORO_SLOT_ACTIVE || !request || !slot->request_active) {
			continue;
		}
		key = fpm_request_trace_key_for(request);
		if (!key) {
			continue;
		}
		pending = fpm_request_pending_mailbox_peek_for(request, key);
		if ((pending & FPM_REQUEST_MAILBOX_TERMINATE)
			&& fpm_request_terminate_pending_take_for(request, key)) {
			zlog(ZLOG_DEBUG, "dispatched worker cooperative terminate mailbox to owner VM interrupt key %llu", key);
			continue;
		}
		if ((pending & FPM_REQUEST_MAILBOX_TRACE)
			&& fpm_request_trace_pending_take_for(request, key)) {
			zlog(ZLOG_DEBUG, "dispatched worker slowlog mailbox to owner VM interrupt key %llu", key);
		}
	}
}

/* The monitor is the only consumer of keyed slowlog/terminate mailboxes. A worker-level stop requested by
 * one request must not cut it off while sibling requests are still in flight; idle keepalive connections
 * do not count, since the monitor itself closes those after the loop. */
static unsigned int fpm_coro_server_live_requests(fpm_coro_server *server)
{
	unsigned int count = 0, i;

	for (i = 0; i < server->connection_slots.slot_count; i++) {
		fpm_coro_connection_slot *slot = &server->connection_slots.slots[i];

		/* Same definition of an active request as fpm_coro_trace_mailbox_poll(): an idle keepalive
		 * still owns its slot, but has no request to receive a mailbox or to drain. */
		if (slot->state == FPM_CORO_SLOT_ACTIVE && slot->request && slot->request_active) {
			count++;
		}
	}
	return count;
}

static void fpm_coro_shutdown_monitor(void *arg)
{
	fpm_coro_server *server = arg;
	unsigned int i;

	while ((!server->stopping && !fcgi_in_shutdown())
		|| fpm_coro_server_live_requests(server) > 0) {
		if (php_coro_sleep_ms(20) == PHP_CORO_ERROR) {
			server->failed = true;
			server->stopping = true;
		}
		fpm_coro_trace_mailbox_poll(server);
	}
	server->stopping = true;

	if (server->listener_watched) {
		php_coro_unwatch_fd(server->listen_fd);
		server->listener_watched = false;
	}
	fpm_coro_drain_pending(server);
	for (i = 0; i < server->connection_slots.slot_count; i++) {
		fpm_coro_connection_slot *slot = &server->connection_slots.slots[i];

		if (slot->state == FPM_CORO_SLOT_ACTIVE && slot->request && !slot->request_active
			&& !fcgi_is_closed(slot->request)) {
			fcgi_close(slot->request, 1, 0);
		}
	}
}
#endif

/* {{{ main */
int main(int argc, char *argv[])
{
	int exit_status = FPM_EXIT_OK;
	int c, use_extended_info = 0;

	/* temporary locals */
	int orig_optind = php_optind;
	char *orig_optarg = php_optarg;
	struct php_ini_builder ini_builder;
	/* end of temporary locals */

	int max_requests = 0;
#ifdef PHP_COROUTINE
	int fcgi_fd = 0;
	fpm_coro_server coro_server = {0};
#else
	int requests = 0;
	int fcgi_fd = 0;
	fcgi_request *request;
#endif
	char *fpm_config = NULL;
	char *fpm_prefix = NULL;
	char *fpm_pid = NULL;
	int test_conf = 0;
	int force_daemon = -1;
	int force_stderr = 0;
	int php_information = 0;
	int php_allow_to_run_as_root = 0;
#ifdef PHP_COROUTINE
	bool coro_initialized = false;
#endif
#if ZEND_RC_DEBUG
	bool old_rc_debug;
#endif

#if defined(SIGPIPE) && defined(SIG_IGN)
	signal(SIGPIPE, SIG_IGN); /* ignore SIGPIPE in standalone mode so
								that sockets created via fsockopen()
								don't kill PHP if the remote site
								closes it.  in apache|apxs mode apache
								does that for us!  thies@thieso.net
								20000419 */

	if (0 > fpm_signals_init_mask() || 0 > fpm_signals_block()) {
		zlog(ZLOG_WARNING, "Could die in the case of too early reload signal");
	}
	zlog(ZLOG_DEBUG, "Blocked some signals");
#endif

#ifdef ZTS
	php_tsrm_startup();
#endif

	zend_signal_startup();

	sapi_startup(&cgi_sapi_module);
	cgi_sapi_module.php_ini_path_override = NULL;
	cgi_sapi_module.php_ini_ignore_cwd = 1;
	cgi_sapi_module.pre_request_init = sapi_cgi_pre_request_init;

#ifndef HAVE_ATTRIBUTE_WEAK
	fcgi_set_logger(fpm_fcgi_log);
#endif

	fcgi_init();

	php_ini_builder_init(&ini_builder);

	while ((c = php_getopt(argc, argv, OPTIONS, &php_optarg, &php_optind, 0, 2)) != -1) {
		switch (c) {
			case 'c':
				if (cgi_sapi_module.php_ini_path_override) {
					free(cgi_sapi_module.php_ini_path_override);
				}
				cgi_sapi_module.php_ini_path_override = strdup(php_optarg);
				break;

			case 'n':
				cgi_sapi_module.php_ini_ignore = 1;
				break;

			case 'd':
				/* define ini entries on command line */
				php_ini_builder_define(&ini_builder, php_optarg);
				/* main can terminate without finishing or deiniting the ini builder, call finish each iteration to avoid leaking the buffer */
				cgi_sapi_module.ini_entries = php_ini_builder_finish(&ini_builder);
				break;

			case 'y':
				fpm_config = php_optarg;
				break;

			case 'p':
				fpm_prefix = php_optarg;
				break;

			case 'g':
				fpm_pid = php_optarg;
				break;

			case 'e': /* enable extended info output */
				use_extended_info = 1;
				break;

			case 't':
				test_conf++;
				break;

			case 'm': /* list compiled in modules */
				cgi_sapi_module.startup(&cgi_sapi_module);
				php_output_activate();
				SG(headers_sent) = true;
				php_printf("[PHP Modules]\n");
				print_modules();
				php_printf("\n[Zend Modules]\n");
				print_extensions();
				php_printf("\n");
				php_output_end_all();
				php_output_deactivate();
				fcgi_shutdown();
				exit_status = FPM_EXIT_OK;
				goto out;

			case 'i': /* php info & quit */
				php_information = 1;
				break;

			case 'R': /* allow to run as root */
				php_allow_to_run_as_root = 1;
				break;

			case 'D': /* daemonize */
				force_daemon = 1;
				break;

			case 'F': /* nodaemonize */
				force_daemon = 0;
				break;

			case 'O': /* force stderr even on non tty */
				force_stderr = 1;
				break;

			default:
			case 'h':
			case '?':
			case PHP_GETOPT_INVALID_ARG:
				cgi_sapi_module.startup(&cgi_sapi_module);
				php_output_activate();
				SG(headers_sent) = true;
				php_cgi_usage(argv[0]);
				php_output_end_all();
				php_output_deactivate();
				fcgi_shutdown();
				exit_status = (c != PHP_GETOPT_INVALID_ARG) ? FPM_EXIT_OK : FPM_EXIT_USAGE;
				goto out;

			case 'v': /* show php version & quit */
				cgi_sapi_module.startup(&cgi_sapi_module);
				if (php_request_startup() == FAILURE) {
					SG(server_context) = NULL;
					php_module_shutdown();
					return FPM_EXIT_SOFTWARE;
				}
				SG(headers_sent) = true;
				SG(request_info).no_headers = 1;

				php_print_version(&sapi_module);
				php_request_shutdown((void *) 0);
				fcgi_shutdown();
				exit_status = FPM_EXIT_OK;
				goto out;
		}
	}

	cgi_sapi_module.ini_entries = php_ini_builder_finish(&ini_builder);

	if (php_information) {
		cgi_sapi_module.phpinfo_as_text = 1;
		cgi_sapi_module.startup(&cgi_sapi_module);
		if (php_request_startup() == FAILURE) {
			SG(server_context) = NULL;
			php_module_shutdown();
			return FPM_EXIT_SOFTWARE;
		}
		SG(headers_sent) = true;
		SG(request_info).no_headers = 1;
		php_print_info(0xFFFFFFFF);
		php_request_shutdown((void *) 0);
		fcgi_shutdown();
		exit_status = FPM_EXIT_OK;
		goto out;
	}

	/* No other args are permitted here as there is no interactive mode */
	if (argc != php_optind) {
		cgi_sapi_module.startup(&cgi_sapi_module);
		php_output_activate();
		SG(headers_sent) = true;
		php_cgi_usage(argv[0]);
		php_output_end_all();
		php_output_deactivate();
		fcgi_shutdown();
		exit_status = FPM_EXIT_USAGE;
		goto out;
	}

	php_optind = orig_optind;
	php_optarg = orig_optarg;

#ifdef ZTS
	SG(request_info).path_translated = NULL;
#endif

	cgi_sapi_module.additional_functions = NULL;
	cgi_sapi_module.executable_location = argv[0];

	/* startup after we get the above ini override se we get things right */
	if (cgi_sapi_module.startup(&cgi_sapi_module) == FAILURE) {
#ifdef ZTS
		tsrm_shutdown();
#endif
		return FPM_EXIT_SOFTWARE;
	}

#ifdef ZEND_DEBUG
	if (getenv("PHP_FPM_SNAPSHOT_CLEAR_SELFTEST")) {
		unsigned int checks = fpm_scoreboard_trace_snapshot_clear_fallback_selftest();
		unsigned int expected = (1u << 6) - 1;
		unsigned int i;
		for (i = 0; i < 6; i++) {
			fprintf(stderr, checks & (1u << i) ? "  [PASS] " : "  [FAIL] ");
			fprintf(stderr, "snapshot clear failure fallback check %u\n", i + 1);
		}
		fprintf(stderr, "snapshot_clear_checks=%u fails=%u\n", 6, checks == expected ? 0 : 1);
		SG(server_context) = NULL;
		php_module_shutdown();
#ifdef ZTS
		tsrm_shutdown();
#endif
		return checks == expected ? FPM_EXIT_OK : FPM_EXIT_SOFTWARE;
	}
#endif

#if defined(PHP_COROUTINE) && ZEND_DEBUG
	if (getenv("PHP_CORO_FPM_SELFTEST")) {
		int rc = php_coro_fpm_selftest();
		SG(server_context) = NULL;
		php_module_shutdown();
#ifdef ZTS
		tsrm_shutdown();
#endif
		return rc ? FPM_EXIT_SOFTWARE : FPM_EXIT_OK;
	}
#endif

	if (use_extended_info) {
		CG(compiler_options) |= ZEND_COMPILE_EXTENDED_INFO;
	}

#if ZEND_RC_DEBUG
	old_rc_debug = zend_rc_debug;
	zend_rc_debug = 0;
#endif

	enum fpm_init_return_status ret = fpm_init(argc, argv, fpm_config ? fpm_config : CGIG(fpm_config), fpm_prefix, fpm_pid, test_conf, php_allow_to_run_as_root, force_daemon, force_stderr);

#if ZEND_RC_DEBUG
	zend_rc_debug = old_rc_debug;
#endif

	if (ret == FPM_INIT_ERROR) {
		if (fpm_globals.send_config_pipe[1]) {
			int writeval = 0;
			zlog(ZLOG_DEBUG, "Sending \"0\" (error) to parent via fd=%d", fpm_globals.send_config_pipe[1]);
			zend_quiet_write(fpm_globals.send_config_pipe[1], &writeval, sizeof(writeval));
			close(fpm_globals.send_config_pipe[1]);
		}
		exit_status = FPM_EXIT_CONFIG;
		goto out;
	} else if (ret == FPM_INIT_EXIT_OK) {
		exit_status = FPM_EXIT_OK;
		goto out;
	}

	if (fpm_globals.send_config_pipe[1]) {
		int writeval = 1;
		zlog(ZLOG_DEBUG, "Sending \"1\" (OK) to parent via fd=%d", fpm_globals.send_config_pipe[1]);
		zend_quiet_write(fpm_globals.send_config_pipe[1], &writeval, sizeof(writeval));
		close(fpm_globals.send_config_pipe[1]);
	}
	fpm_is_running = 1;

	fcgi_fd = fpm_run(&max_requests);
	parent = 0;

#ifdef PHP_COROUTINE
	/* Seed the scheduler's primary TSRM context with the FPM signal handlers.
	 * Request coroutines have their own Zend signal globals; without this seed,
	 * SIGQUIT delivered while the scheduler is current can be mistaken for the
	 * default handler by Zend's deferred signal trampoline. */
	zend_signal_activate();
	zend_signal_deactivate();
#endif

	/* onced forked tell zlog to also send messages through sapi_cgi_log_fastcgi() */
	zlog_set_external_logger(sapi_cgi_log_fastcgi);

	/* make php call us to get _ENV vars */
	php_php_import_environment_variables = php_import_environment_variables;
	php_import_environment_variables = cgi_php_import_environment_variables;
	php_load_environment_variables = cgi_php_load_environment_variables;

	zend_first_try {
#ifdef PHP_COROUTINE
		coro_server.listen_fd = fcgi_fd;
		coro_server.max_requests = max_requests;
		coro_server.cooperative_terminate = fpm_globals.request_terminate_timeout_cooperative;
		coro_server.max_active = fpm_globals.max_coroutines > 0
			? (unsigned int) fpm_globals.max_coroutines : 1;
		if (coro_server.max_active > FPM_CORO_MAX_ACTIVE_CONNECTIONS_BOUND) {
			coro_server.max_active = FPM_CORO_MAX_ACTIVE_CONNECTIONS_BOUND;
		}
		fpm_coro_slot_pool_init(&coro_server.connection_slots, coro_server.max_active);
		if (UNEXPECTED(fpm_request_connections_prepare(coro_server.max_active) != 0)) {
			zlog(ZLOG_ERROR, "unable to allocate the FPM connection tracker for %u concurrent connections", coro_server.max_active);
			exit_status = FPM_EXIT_SOFTWARE;
		} else if (UNEXPECTED(!php_coro_init(0))) {
			zlog(ZLOG_ERROR, "unable to initialize coroutine scheduler in FPM worker");
			exit_status = FPM_EXIT_SOFTWARE;
		} else {
			coro_initialized = true;
			if (fcgi_in_shutdown()) {
				coro_server.stopping = true;
			} else {
				fpm_coro_watch_listener(&coro_server);
			}
			if (UNEXPECTED(!php_coro_spawn(fpm_coro_shutdown_monitor, &coro_server))) {
				zlog(ZLOG_ERROR, "unable to spawn FPM shutdown monitor coroutine");
				coro_server.failed = true;
				coro_server.stopping = true;
				if (coro_server.listener_watched) {
					php_coro_unwatch_fd(coro_server.listen_fd);
					coro_server.listener_watched = false;
				}
			} else {
				php_coro_run();
			}

			php_coro_stats coro_stats;
			php_coro_get_stats(&coro_stats);
			if (UNEXPECTED(coro_stats.live != 0)) {
				zlog(ZLOG_ALERT, "FPM worker scheduler returned with %zu live coroutine(s)", coro_stats.live);
				exit_status = FPM_EXIT_SOFTWARE;
			} else {
				if (coro_server.listener_watched) {
					php_coro_unwatch_fd(coro_server.listen_fd);
					coro_server.listener_watched = false;
				}
				fpm_coro_cleanup_connections(&coro_server);
				/* The sticky worker-level connection accounting latch is also checked on the non-coroutine
				 * teardown path; map it to a software exit so such a worker is recycled, not just retired. */
				if (coro_server.failed || fpm_request_connection_accounting_has_failed()) {
					if (!coro_server.failed) {
						zlog(ZLOG_ALERT, "connection accounting failed in coroutine worker; recycling worker");
					}
					exit_status = FPM_EXIT_SOFTWARE;
				}
				fcgi_shutdown();
			}
		}
#else
		request = fpm_init_request(fcgi_fd);
		if (UNEXPECTED(!request)) {
			zlog(ZLOG_ERROR, "unable to allocate FastCGI request state");
			exit_status = FPM_EXIT_SOFTWARE;
		} else {
			while (EXPECTED(fcgi_accept_request(request) >= 0)) {
				if (fpm_handle_request(request) < 0) {
					exit_status = FPM_EXIT_SOFTWARE;
					break;
				}
				requests++;
				if (UNEXPECTED(max_requests && (requests == max_requests))) {
					fcgi_request_set_keep(request, 0);
					fcgi_finish_request(request, 0);
					break;
				}
			}
			if (fpm_request_connection_accounting_has_failed()) {
				zlog(ZLOG_ALERT, "connection accounting failed in FastCGI accept loop; recycling worker");
				exit_status = FPM_EXIT_SOFTWARE;
			}
			if (fcgi_is_closed(request) && !fpm_request_complete_for(request)) {
				zlog(ZLOG_ALERT, "unable to reconcile FPM connection state during worker teardown");
				exit_status = FPM_EXIT_SOFTWARE;
			}
			fcgi_destroy_request(request);
		}
		fcgi_shutdown();
#endif

		if (cgi_sapi_module.php_ini_path_override) {
			free(cgi_sapi_module.php_ini_path_override);
		}
		php_ini_builder_deinit(&ini_builder);
	} zend_catch {
		exit_status = FPM_EXIT_SOFTWARE;
	} zend_end_try();

#ifdef PHP_COROUTINE
	if (coro_initialized) {
		php_coro_stats coro_stats;
		php_coro_get_stats(&coro_stats);
		if (UNEXPECTED(coro_stats.live != 0)) {
			zlog(ZLOG_ALERT, "FPM worker exiting with %zu live coroutine(s); skipping unsafe PHP/TSRM teardown", coro_stats.live);
			return FPM_EXIT_SOFTWARE;
		}
		php_coro_shutdown();
	}
#endif

out:

	fpm_request_trace_interrupt_deactivate();
	SG(server_context) = NULL;
	php_module_shutdown();

	if (parent) {
		sapi_shutdown();
	}

#ifdef ZTS
	tsrm_shutdown();
#endif

	return exit_status;
}
/* }}} */
