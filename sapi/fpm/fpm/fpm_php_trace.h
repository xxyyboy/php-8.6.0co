	/* (c) 2007,2008 Andrei Nigmatulin */

#ifndef FPM_PHP_TRACE_H
#define FPM_PHP_TRACE_H 1

#include "fpm_request.h"

struct fpm_child_s;

void fpm_php_trace(struct fpm_child_s *);
int fpm_php_trace_snapshot(struct fpm_child_s *child, const fpm_request_trace_snapshot *snapshot);
#ifdef ZEND_DEBUG
unsigned int fpm_php_trace_cleanup_selftest(void);
#endif

#endif
