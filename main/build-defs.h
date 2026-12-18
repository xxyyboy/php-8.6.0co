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
   | Author: Stig Sæther Bakken <ssb@php.net>                             |
   +----------------------------------------------------------------------+
*/

#define CONFIGURE_COMMAND " '/sddata/DEV/php/php-8.6.0co/configure'  '--prefix=/data/app/php86co' '--enable-fpm' '--enable-shared' '--enable-static' '--with-pdo_mysql' '--enable-cli' '--enable-sockets' '--enable-dom' '--enable-fileinfo' '--enable-xml' '--enable-calendar' '--with-openssl' '--enable-mbstring' '--with-curl' '--with-zlib' 'CURL_CFLAGS=-I/usr/include' 'CURL_LIBS=-L/sddata/DEV/php/build-deps/lib -lcurl' '--enable-zts' '--enable-coroutine' '--enable-soap' '--enable-ftp' 'PKG_CONFIG_PATH=/sddata/DEV/php/build-deps/pkgconfig:/lib64/pkgconfig'"
#define PHP_PROG_SENDMAIL	"/usr/sbin/sendmail"
#define PEAR_INSTALLDIR         ""
#define PHP_INCLUDE_PATH	".:"
#define PHP_EXTENSION_DIR       "/data/app/php86co/lib/php/extensions/no-debug-zts-20261112"
#define PHP_PREFIX              "/data/app/php86co"
#define PHP_BINDIR              "/data/app/php86co/bin"
#define PHP_SBINDIR             "/data/app/php86co/sbin"
#define PHP_MANDIR              "/data/app/php86co/php/man"
#define PHP_LIBDIR              "/data/app/php86co/lib/php"
#define PHP_DATADIR             "/data/app/php86co/share/php"
#define PHP_SYSCONFDIR          "/data/app/php86co/etc"
#define PHP_LOCALSTATEDIR       "/data/app/php86co/var"
#define PHP_CONFIG_FILE_PATH    "/data/app/php86co/lib"
#define PHP_CONFIG_FILE_SCAN_DIR    ""
#define PHP_SHLIB_SUFFIX        "so"
#define PHP_SHLIB_EXT_PREFIX    ""
