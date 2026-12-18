srcdir = /sddata/DEV/php/php-8.6.0co
builddir = /sddata/DEV/php/php-8.6.0co
top_srcdir = /sddata/DEV/php/php-8.6.0co
top_builddir = /sddata/DEV/php/php-8.6.0co
EGREP = /usr/bin/grep -E
SED = /usr/bin/sed
PHP_MAJOR_VERSION = 8
PHP_MINOR_VERSION = 6
PHP_RELEASE_VERSION = 0
PHP_EXTRA_VERSION =
AWK = gawk
YFLAGS = -Wall
YACC = bison
RE2C = exit 0;
RE2C_FLAGS = --no-generation-date -W
PHP =
SHLIB_SUFFIX_NAME = so
SHLIB_DL_SUFFIX_NAME = so
PHP_CLI_OBJS = sapi/cli/php_cli_main.lo sapi/cli/php_cli.lo sapi/cli/php_http_parser.lo sapi/cli/php_cli_server.lo sapi/cli/ps_title.lo sapi/cli/php_cli_process_title.lo
PHP_EXECUTABLE = $(top_builddir)/$(SAPI_CLI_PATH)
SAPI_CLI_PATH = sapi/cli/php
BUILD_CLI = $(LIBTOOL) --tag=CC --mode=link $(CC) -export-dynamic $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) $(EXTRA_LDFLAGS_PROGRAM) $(LDFLAGS) $(PHP_RPATHS) $(PHP_GLOBAL_OBJS:.lo=.o) $(PHP_BINARY_OBJS:.lo=.o) $(PHP_CLI_OBJS:.lo=.o) $(EXTRA_LIBS) $(ZEND_EXTRA_LIBS) -o $(SAPI_CLI_PATH)
PHP_FPM_OBJS = sapi/fpm/fpm/fpm.lo sapi/fpm/fpm/fpm_children.lo sapi/fpm/fpm/fpm_cleanup.lo sapi/fpm/fpm/fpm_clock.lo sapi/fpm/fpm/fpm_conf.lo sapi/fpm/fpm/fpm_env.lo sapi/fpm/fpm/fpm_events.lo sapi/fpm/fpm/fpm_log.lo sapi/fpm/fpm/fpm_main.lo sapi/fpm/fpm/fpm_php.lo sapi/fpm/fpm/fpm_php_trace.lo sapi/fpm/fpm/fpm_process_ctl.lo sapi/fpm/fpm/fpm_request.lo sapi/fpm/fpm/fpm_shm.lo sapi/fpm/fpm/fpm_scoreboard.lo sapi/fpm/fpm/fpm_signals.lo sapi/fpm/fpm/fpm_sockets.lo sapi/fpm/fpm/fpm_status.lo sapi/fpm/fpm/fpm_stdio.lo sapi/fpm/fpm/fpm_unix.lo sapi/fpm/fpm/fpm_worker_pool.lo sapi/fpm/fpm/zlog.lo sapi/fpm/fpm/events/select.lo sapi/fpm/fpm/events/poll.lo sapi/fpm/fpm/events/epoll.lo sapi/fpm/fpm/events/kqueue.lo sapi/fpm/fpm/events/port.lo sapi/fpm/fpm/fpm_trace.lo sapi/fpm/fpm/fpm_trace_ptrace.lo
SAPI_FPM_PATH = sapi/fpm/php-fpm
BUILD_FPM = $(LIBTOOL) --tag=CC --mode=link $(CC) -export-dynamic $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) $(EXTRA_LDFLAGS_PROGRAM) $(LDFLAGS) $(PHP_RPATHS) $(PHP_GLOBAL_OBJS:.lo=.o) $(PHP_BINARY_OBJS:.lo=.o) $(PHP_FASTCGI_OBJS:.lo=.o) $(PHP_FPM_OBJS:.lo=.o) $(EXTRA_LIBS) $(FPM_EXTRA_LIBS) $(ZEND_EXTRA_LIBS) -o $(SAPI_FPM_PATH)
FPM_EXTRA_LIBS =
PHP_PHPDBG_OBJS = sapi/phpdbg/phpdbg_bp.lo sapi/phpdbg/phpdbg_break.lo sapi/phpdbg/phpdbg_btree.lo sapi/phpdbg/phpdbg_cmd.lo sapi/phpdbg/phpdbg_frame.lo sapi/phpdbg/phpdbg_help.lo sapi/phpdbg/phpdbg_info.lo sapi/phpdbg/phpdbg_io.lo sapi/phpdbg/phpdbg_lexer.lo sapi/phpdbg/phpdbg_list.lo sapi/phpdbg/phpdbg_out.lo sapi/phpdbg/phpdbg_parser.lo sapi/phpdbg/phpdbg_print.lo sapi/phpdbg/phpdbg_prompt.lo sapi/phpdbg/phpdbg_set.lo sapi/phpdbg/phpdbg_sigsafe.lo sapi/phpdbg/phpdbg_utils.lo sapi/phpdbg/phpdbg_watch.lo sapi/phpdbg/phpdbg.lo
PHPDBG_EXTRA_LIBS =
SAPI_PHPDBG_PATH = sapi/phpdbg/phpdbg
SAPI_PHPDBG_SHARED_PATH = sapi/phpdbg/libphpdbg.la
BUILD_PHPDBG = $(LIBTOOL) --tag=CC --mode=link $(CC) -export-dynamic $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) $(EXTRA_LDFLAGS_PROGRAM) $(LDFLAGS) $(PHP_RPATHS) $(PHP_GLOBAL_OBJS:.lo=.o) $(PHP_BINARY_OBJS:.lo=.o) $(PHP_PHPDBG_OBJS:.lo=.o) $(EXTRA_LIBS) $(PHPDBG_EXTRA_LIBS) $(ZEND_EXTRA_LIBS) $(PHP_FRAMEWORKS) -o $(SAPI_PHPDBG_PATH)
BUILD_PHPDBG_SHARED = $(LIBTOOL) --tag=CC --mode=link $(CC) -shared -Wl,-soname,libphpdbg.so -export-dynamic $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) $(EXTRA_LDFLAGS_PROGRAM) $(LDFLAGS) $(PHP_RPATHS) $(PHP_GLOBAL_OBJS) $(PHP_BINARY_OBJS) $(PHP_PHPDBG_OBJS) $(EXTRA_LIBS) $(PHPDBG_EXTRA_LIBS) $(ZEND_EXTRA_LIBS) -o $(SAPI_PHPDBG_SHARED_PATH)
PHP_CGI_OBJS = sapi/cgi/cgi_main.lo
SAPI_CGI_PATH = sapi/cgi/php-cgi
BUILD_CGI = $(LIBTOOL) --tag=CC --mode=link $(CC) -export-dynamic $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) $(EXTRA_LDFLAGS_PROGRAM) $(LDFLAGS) $(PHP_RPATHS) $(PHP_GLOBAL_OBJS:.lo=.o) $(PHP_BINARY_OBJS:.lo=.o) $(PHP_FASTCGI_OBJS:.lo=.o) $(PHP_CGI_OBJS:.lo=.o) $(EXTRA_LIBS) $(ZEND_EXTRA_LIBS) -o $(SAPI_CGI_PATH)
OPENSSL_SHARED_LIBADD =
SQLITE3_SHARED_LIBADD =
ZLIB_SHARED_LIBADD =
CURL_SHARED_LIBADD =
DOM_SHARED_LIBADD =
FTP_SHARED_LIBADD =
ICONV_SHARED_LIBADD =
LEXBOR_SHARED_LIBADD =
MBSTRING_SHARED_LIBADD =
IR_TARGET = IR_TARGET_X64
DASM_FLAGS = -D X64=1
DASM_ARCH = x86
PDO_MYSQL_SHARED_LIBADD =
PDO_SQLITE_SHARED_LIBADD =
SESSION_SHARED_LIBADD =
SIMPLEXML_SHARED_LIBADD =
SOAP_SHARED_LIBADD =
XML_SHARED_LIBADD =
XMLREADER_SHARED_LIBADD =
XMLWRITER_SHARED_LIBADD =
MYSQLND_SHARED_LIBADD =
PHP_FASTCGI_OBJS = main/fastcgi.lo
PHP_SAPI_OBJS = main/internal_functions.lo
PHP_BINARY_OBJS = main/internal_functions_cli.lo
PHP_GLOBAL_OBJS = ext/date/php_date.lo ext/date/php_time.lo ext/date/time_duration.lo ext/date/lib/astro.lo ext/date/lib/dow.lo ext/date/lib/duration.lo ext/date/lib/parse_date.lo ext/date/lib/parse_tz.lo ext/date/lib/parse_posix.lo ext/date/lib/timelib.lo ext/date/lib/tm2unixtime.lo ext/date/lib/unixtime2tm.lo ext/date/lib/parse_iso_intervals.lo ext/date/lib/interval.lo ext/libxml/libxml.lo ext/libxml/mime_sniff.lo ext/libxml/image_svg.lo ext/openssl/openssl.lo ext/openssl/openssl_pwhash.lo ext/openssl/openssl_backend_common.lo ext/openssl/openssl_backend_v1.lo ext/openssl/openssl_backend_v3.lo ext/openssl/xp_ssl.lo ext/pcre/pcre2lib/pcre2_auto_possess.lo ext/pcre/pcre2lib/pcre2_chartables.lo ext/pcre/pcre2lib/pcre2_chkdint.lo ext/pcre/pcre2lib/pcre2_compile.lo ext/pcre/pcre2lib/pcre2_config.lo ext/pcre/pcre2lib/pcre2_context.lo ext/pcre/pcre2lib/pcre2_convert.lo ext/pcre/pcre2lib/pcre2_dfa_match.lo ext/pcre/pcre2lib/pcre2_error.lo ext/pcre/pcre2lib/pcre2_extuni.lo ext/pcre/pcre2lib/pcre2_find_bracket.lo ext/pcre/pcre2lib/pcre2_jit_compile.lo ext/pcre/pcre2lib/pcre2_maketables.lo ext/pcre/pcre2lib/pcre2_match_data.lo ext/pcre/pcre2lib/pcre2_match.lo ext/pcre/pcre2lib/pcre2_newline.lo ext/pcre/pcre2lib/pcre2_ord2utf.lo ext/pcre/pcre2lib/pcre2_pattern_info.lo ext/pcre/pcre2lib/pcre2_script_run.lo ext/pcre/pcre2lib/pcre2_serialize.lo ext/pcre/pcre2lib/pcre2_string_utils.lo ext/pcre/pcre2lib/pcre2_study.lo ext/pcre/pcre2lib/pcre2_substitute.lo ext/pcre/pcre2lib/pcre2_substring.lo ext/pcre/pcre2lib/pcre2_tables.lo ext/pcre/pcre2lib/pcre2_ucd.lo ext/pcre/pcre2lib/pcre2_valid_utf.lo ext/pcre/pcre2lib/pcre2_xclass.lo ext/pcre/php_pcre.lo ext/sqlite3/sqlite3.lo ext/zlib/zlib.lo ext/zlib/zlib_fopen_wrapper.lo ext/zlib/zlib_filter.lo ext/calendar/calendar.lo ext/calendar/dow.lo ext/calendar/french.lo ext/calendar/gregor.lo ext/calendar/jewish.lo ext/calendar/julian.lo ext/calendar/easter.lo ext/calendar/cal_unix.lo ext/ctype/ctype.lo ext/curl/interface.lo ext/curl/multi.lo ext/curl/share.lo ext/curl/curl_file.lo ext/dom/attr.lo ext/dom/cdatasection.lo ext/dom/characterdata.lo ext/dom/comment.lo ext/dom/document.lo ext/dom/documentfragment.lo ext/dom/documenttype.lo ext/dom/dom_iterators.lo ext/dom/domexception.lo ext/dom/domimplementation.lo ext/dom/element.lo ext/dom/entity.lo ext/dom/entityreference.lo ext/dom/html_collection.lo ext/dom/html_document.lo ext/dom/html5_parser.lo ext/dom/html5_serializer.lo ext/dom/infra.lo ext/dom/inner_outer_html_mixin.lo ext/dom/namednodemap.lo ext/dom/namespace_compat.lo ext/dom/node.lo ext/dom/nodelist.lo ext/dom/notation.lo ext/dom/obj_map.lo ext/dom/parentnode/css_selectors.lo ext/dom/parentnode/tree.lo ext/dom/php_dom.lo ext/dom/private_data.lo ext/dom/processinginstruction.lo ext/dom/text.lo ext/dom/token_list.lo ext/dom/xml_document.lo ext/dom/xml_serializer.lo ext/dom/xpath_callbacks.lo ext/dom/xpath.lo ext/dom/lexbor/selectors-adapted/selectors.lo ext/fileinfo/fileinfo.lo ext/fileinfo/php_libmagic.lo ext/fileinfo/libmagic/apprentice.lo ext/fileinfo/libmagic/apptype.lo ext/fileinfo/libmagic/ascmagic.lo ext/fileinfo/libmagic/buffer.lo ext/fileinfo/libmagic/cdf_time.lo ext/fileinfo/libmagic/cdf.lo ext/fileinfo/libmagic/compress.lo ext/fileinfo/libmagic/der.lo ext/fileinfo/libmagic/encoding.lo ext/fileinfo/libmagic/fsmagic.lo ext/fileinfo/libmagic/funcs.lo ext/fileinfo/libmagic/is_csv.lo ext/fileinfo/libmagic/is_json.lo ext/fileinfo/libmagic/is_simh.lo ext/fileinfo/libmagic/is_tar.lo ext/fileinfo/libmagic/magic.lo ext/fileinfo/libmagic/print.lo ext/fileinfo/libmagic/readcdf.lo ext/fileinfo/libmagic/softmagic.lo ext/fileinfo/libmagic/swap.lo ext/filter/filter.lo ext/filter/sanitizing_filters.lo ext/filter/logical_filters.lo ext/filter/callback_filter.lo ext/ftp/php_ftp.lo ext/ftp/ftp.lo ext/hash/sha3/generic64lc/KeccakP-1600-opt64.lo ext/hash/sha3/generic64lc/KeccakHash.lo ext/hash/sha3/generic64lc/KeccakSponge.lo ext/hash/hash_adler32.lo ext/hash/hash_crc32.lo ext/hash/hash_fnv.lo ext/hash/hash_gost.lo ext/hash/hash_haval.lo ext/hash/hash_joaat.lo ext/hash/hash_md.lo ext/hash/hash_murmur.lo ext/hash/hash_ripemd.lo ext/hash/hash_sha_ni.lo ext/hash/hash_sha_sse2.lo ext/hash/hash_sha.lo ext/hash/hash_sha3.lo ext/hash/hash_snefru.lo ext/hash/hash_tiger.lo ext/hash/hash_whirlpool.lo ext/hash/hash_xxhash.lo ext/hash/hash.lo ext/hash/murmur/PMurHash.lo ext/hash/murmur/PMurHash128.lo ext/iconv/iconv.lo ext/json/json_encoder.lo ext/json/json_parser.lo ext/json/json_scanner.lo ext/json/json.lo ext/lexbor/php_lexbor.lo ext/lexbor/lexbor/core/array_obj.lo ext/lexbor/lexbor/core/array.lo ext/lexbor/lexbor/core/avl.lo ext/lexbor/lexbor/core/bst.lo ext/lexbor/lexbor/core/conv.lo ext/lexbor/lexbor/core/diyfp.lo ext/lexbor/lexbor/core/dobject.lo ext/lexbor/lexbor/core/dtoa.lo ext/lexbor/lexbor/core/hash.lo ext/lexbor/lexbor/core/mem.lo ext/lexbor/lexbor/core/mraw.lo ext/lexbor/lexbor/core/plog.lo ext/lexbor/lexbor/core/print.lo ext/lexbor/lexbor/core/serialize.lo ext/lexbor/lexbor/core/shs.lo ext/lexbor/lexbor/core/str.lo ext/lexbor/lexbor/core/strtod.lo ext/lexbor/lexbor/css/at_rule.lo ext/lexbor/lexbor/css/at_rule/state.lo ext/lexbor/lexbor/css/blank.lo ext/lexbor/lexbor/css/css.lo ext/lexbor/lexbor/css/declaration.lo ext/lexbor/lexbor/css/log.lo ext/lexbor/lexbor/css/parser.lo ext/lexbor/lexbor/css/property.lo ext/lexbor/lexbor/css/property/state.lo ext/lexbor/lexbor/css/rule.lo ext/lexbor/lexbor/css/selectors/pseudo_state.lo ext/lexbor/lexbor/css/selectors/pseudo.lo ext/lexbor/lexbor/css/selectors/selector.lo ext/lexbor/lexbor/css/selectors/selectors.lo ext/lexbor/lexbor/css/selectors/state.lo ext/lexbor/lexbor/css/state.lo ext/lexbor/lexbor/css/stylesheet.lo ext/lexbor/lexbor/css/syntax/anb.lo ext/lexbor/lexbor/css/syntax/parser.lo ext/lexbor/lexbor/css/syntax/state.lo ext/lexbor/lexbor/css/syntax/syntax.lo ext/lexbor/lexbor/css/syntax/token.lo ext/lexbor/lexbor/css/syntax/tokenizer.lo ext/lexbor/lexbor/css/syntax/tokenizer/error.lo ext/lexbor/lexbor/css/unit.lo ext/lexbor/lexbor/css/value.lo ext/lexbor/lexbor/dom/interface.lo ext/lexbor/lexbor/dom/interfaces/attr.lo ext/lexbor/lexbor/dom/interfaces/cdata_section.lo ext/lexbor/lexbor/dom/interfaces/character_data.lo ext/lexbor/lexbor/dom/interfaces/comment.lo ext/lexbor/lexbor/dom/interfaces/document_fragment.lo ext/lexbor/lexbor/dom/interfaces/document_type.lo ext/lexbor/lexbor/dom/interfaces/document.lo ext/lexbor/lexbor/dom/interfaces/element.lo ext/lexbor/lexbor/dom/interfaces/node.lo ext/lexbor/lexbor/dom/interfaces/processing_instruction.lo ext/lexbor/lexbor/dom/interfaces/shadow_root.lo ext/lexbor/lexbor/dom/interfaces/text.lo ext/lexbor/lexbor/encoding/decode.lo ext/lexbor/lexbor/encoding/encode.lo ext/lexbor/lexbor/encoding/encoding.lo ext/lexbor/lexbor/encoding/multi.lo ext/lexbor/lexbor/encoding/range.lo ext/lexbor/lexbor/encoding/res.lo ext/lexbor/lexbor/encoding/single.lo ext/lexbor/lexbor/html/encoding.lo ext/lexbor/lexbor/html/interface.lo ext/lexbor/lexbor/html/interfaces/anchor_element.lo ext/lexbor/lexbor/html/interfaces/area_element.lo ext/lexbor/lexbor/html/interfaces/audio_element.lo ext/lexbor/lexbor/html/interfaces/base_element.lo ext/lexbor/lexbor/html/interfaces/body_element.lo ext/lexbor/lexbor/html/interfaces/br_element.lo ext/lexbor/lexbor/html/interfaces/button_element.lo ext/lexbor/lexbor/html/interfaces/canvas_element.lo ext/lexbor/lexbor/html/interfaces/d_list_element.lo ext/lexbor/lexbor/html/interfaces/data_element.lo ext/lexbor/lexbor/html/interfaces/data_list_element.lo ext/lexbor/lexbor/html/interfaces/details_element.lo ext/lexbor/lexbor/html/interfaces/dialog_element.lo ext/lexbor/lexbor/html/interfaces/directory_element.lo ext/lexbor/lexbor/html/interfaces/div_element.lo ext/lexbor/lexbor/html/interfaces/document.lo ext/lexbor/lexbor/html/interfaces/element.lo ext/lexbor/lexbor/html/interfaces/embed_element.lo ext/lexbor/lexbor/html/interfaces/field_set_element.lo ext/lexbor/lexbor/html/interfaces/font_element.lo ext/lexbor/lexbor/html/interfaces/form_element.lo ext/lexbor/lexbor/html/interfaces/frame_element.lo ext/lexbor/lexbor/html/interfaces/frame_set_element.lo ext/lexbor/lexbor/html/interfaces/head_element.lo ext/lexbor/lexbor/html/interfaces/heading_element.lo ext/lexbor/lexbor/html/interfaces/hr_element.lo ext/lexbor/lexbor/html/interfaces/html_element.lo ext/lexbor/lexbor/html/interfaces/iframe_element.lo ext/lexbor/lexbor/html/interfaces/image_element.lo ext/lexbor/lexbor/html/interfaces/input_element.lo ext/lexbor/lexbor/html/interfaces/label_element.lo ext/lexbor/lexbor/html/interfaces/legend_element.lo ext/lexbor/lexbor/html/interfaces/li_element.lo ext/lexbor/lexbor/html/interfaces/link_element.lo ext/lexbor/lexbor/html/interfaces/map_element.lo ext/lexbor/lexbor/html/interfaces/marquee_element.lo ext/lexbor/lexbor/html/interfaces/media_element.lo ext/lexbor/lexbor/html/interfaces/menu_element.lo ext/lexbor/lexbor/html/interfaces/meta_element.lo ext/lexbor/lexbor/html/interfaces/meter_element.lo ext/lexbor/lexbor/html/interfaces/mod_element.lo ext/lexbor/lexbor/html/interfaces/o_list_element.lo ext/lexbor/lexbor/html/interfaces/object_element.lo ext/lexbor/lexbor/html/interfaces/opt_group_element.lo ext/lexbor/lexbor/html/interfaces/option_element.lo ext/lexbor/lexbor/html/interfaces/output_element.lo ext/lexbor/lexbor/html/interfaces/paragraph_element.lo ext/lexbor/lexbor/html/interfaces/param_element.lo ext/lexbor/lexbor/html/interfaces/picture_element.lo ext/lexbor/lexbor/html/interfaces/pre_element.lo ext/lexbor/lexbor/html/interfaces/progress_element.lo ext/lexbor/lexbor/html/interfaces/quote_element.lo ext/lexbor/lexbor/html/interfaces/script_element.lo ext/lexbor/lexbor/html/interfaces/search_element.lo ext/lexbor/lexbor/html/interfaces/select_element.lo ext/lexbor/lexbor/html/interfaces/selectedcontent_element.lo ext/lexbor/lexbor/html/interfaces/slot_element.lo ext/lexbor/lexbor/html/interfaces/source_element.lo ext/lexbor/lexbor/html/interfaces/span_element.lo ext/lexbor/lexbor/html/interfaces/style_element.lo ext/lexbor/lexbor/html/interfaces/table_caption_element.lo ext/lexbor/lexbor/html/interfaces/table_cell_element.lo ext/lexbor/lexbor/html/interfaces/table_col_element.lo ext/lexbor/lexbor/html/interfaces/table_element.lo ext/lexbor/lexbor/html/interfaces/table_row_element.lo ext/lexbor/lexbor/html/interfaces/table_section_element.lo ext/lexbor/lexbor/html/interfaces/template_element.lo ext/lexbor/lexbor/html/interfaces/text_area_element.lo ext/lexbor/lexbor/html/interfaces/time_element.lo ext/lexbor/lexbor/html/interfaces/title_element.lo ext/lexbor/lexbor/html/interfaces/track_element.lo ext/lexbor/lexbor/html/interfaces/u_list_element.lo ext/lexbor/lexbor/html/interfaces/unknown_element.lo ext/lexbor/lexbor/html/interfaces/video_element.lo ext/lexbor/lexbor/html/interfaces/window.lo ext/lexbor/lexbor/html/parser.lo ext/lexbor/lexbor/html/tag.lo ext/lexbor/lexbor/html/token_attr.lo ext/lexbor/lexbor/html/token.lo ext/lexbor/lexbor/html/tokenizer.lo ext/lexbor/lexbor/html/tokenizer/error.lo ext/lexbor/lexbor/html/tokenizer/state_comment.lo ext/lexbor/lexbor/html/tokenizer/state_doctype.lo ext/lexbor/lexbor/html/tokenizer/state_rawtext.lo ext/lexbor/lexbor/html/tokenizer/state_rcdata.lo ext/lexbor/lexbor/html/tokenizer/state_script.lo ext/lexbor/lexbor/html/tokenizer/state.lo ext/lexbor/lexbor/html/tree.lo ext/lexbor/lexbor/html/tree/active_formatting.lo ext/lexbor/lexbor/html/tree/error.lo ext/lexbor/lexbor/html/tree/insertion_mode/after_after_body.lo ext/lexbor/lexbor/html/tree/insertion_mode/after_after_frameset.lo ext/lexbor/lexbor/html/tree/insertion_mode/after_body.lo ext/lexbor/lexbor/html/tree/insertion_mode/after_frameset.lo ext/lexbor/lexbor/html/tree/insertion_mode/after_head.lo ext/lexbor/lexbor/html/tree/insertion_mode/before_head.lo ext/lexbor/lexbor/html/tree/insertion_mode/before_html.lo ext/lexbor/lexbor/html/tree/insertion_mode/foreign_content.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_body.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_caption.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_cell.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_column_group.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_frameset.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_head_noscript.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_head.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_row.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_table_body.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_table_text.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_table.lo ext/lexbor/lexbor/html/tree/insertion_mode/in_template.lo ext/lexbor/lexbor/html/tree/insertion_mode/initial.lo ext/lexbor/lexbor/html/tree/insertion_mode/text.lo ext/lexbor/lexbor/html/tree/open_elements.lo ext/lexbor/lexbor/ns/ns.lo ext/lexbor/lexbor/ports/posix/lexbor/core/memory.lo ext/lexbor/lexbor/punycode/punycode.lo ext/lexbor/lexbor/tag/tag.lo ext/lexbor/lexbor/unicode/idna.lo ext/lexbor/lexbor/unicode/unicode.lo ext/lexbor/lexbor/url/url.lo ext/mbstring/mbstring.lo ext/mbstring/php_unicode.lo ext/mbstring/mb_gpc.lo ext/mbstring/php_mbregex.lo ext/mbstring/libmbfl/filters/html_entities.lo ext/mbstring/libmbfl/filters/mbfilter_7bit.lo ext/mbstring/libmbfl/filters/mbfilter_base64.lo ext/mbstring/libmbfl/filters/mbfilter_cjk.lo ext/mbstring/libmbfl/filters/mbfilter_htmlent.lo ext/mbstring/libmbfl/filters/mbfilter_qprint.lo ext/mbstring/libmbfl/filters/mbfilter_singlebyte.lo ext/mbstring/libmbfl/filters/mbfilter_ucs2.lo ext/mbstring/libmbfl/filters/mbfilter_ucs4.lo ext/mbstring/libmbfl/filters/mbfilter_utf16.lo ext/mbstring/libmbfl/filters/mbfilter_utf32.lo ext/mbstring/libmbfl/filters/mbfilter_utf7.lo ext/mbstring/libmbfl/filters/mbfilter_utf7imap.lo ext/mbstring/libmbfl/filters/mbfilter_utf8.lo ext/mbstring/libmbfl/filters/mbfilter_uuencode.lo ext/mbstring/libmbfl/mbfl/mbfilter.lo ext/mbstring/libmbfl/mbfl/mbfilter_8bit.lo ext/mbstring/libmbfl/mbfl/mbfilter_pass.lo ext/mbstring/libmbfl/mbfl/mbfilter_wchar.lo ext/mbstring/libmbfl/mbfl/mbfl_convert.lo ext/mbstring/libmbfl/mbfl/mbfl_encoding.lo ext/mbstring/libmbfl/mbfl/mbfl_filter_output.lo ext/mbstring/libmbfl/mbfl/mbfl_language.lo ext/mbstring/libmbfl/mbfl/mbfl_memory_device.lo ext/mbstring/libmbfl/mbfl/mbfl_string.lo ext/mbstring/libmbfl/nls/nls_de.lo ext/mbstring/libmbfl/nls/nls_en.lo ext/mbstring/libmbfl/nls/nls_ja.lo ext/mbstring/libmbfl/nls/nls_kr.lo ext/mbstring/libmbfl/nls/nls_neutral.lo ext/mbstring/libmbfl/nls/nls_ru.lo ext/mbstring/libmbfl/nls/nls_uni.lo ext/mbstring/libmbfl/nls/nls_zh.lo ext/mbstring/libmbfl/nls/nls_hy.lo ext/mbstring/libmbfl/nls/nls_tr.lo ext/mbstring/libmbfl/nls/nls_ua.lo ext/opcache/shared_alloc_mmap.lo ext/opcache/shared_alloc_posix.lo ext/opcache/shared_alloc_shm.lo ext/opcache/zend_accelerator_api.lo ext/opcache/zend_accelerator_blacklist.lo ext/opcache/zend_accelerator_debug.lo ext/opcache/zend_accelerator_hash.lo ext/opcache/zend_accelerator_module.lo ext/opcache/zend_accelerator_util_funcs.lo ext/opcache/zend_file_cache.lo ext/opcache/zend_persist_calc.lo ext/opcache/zend_persist.lo ext/opcache/zend_shared_alloc.lo ext/opcache/ZendAccelerator.lo ext/opcache/jit/ir/ir_cfg.lo ext/opcache/jit/ir/ir_check.lo ext/opcache/jit/ir/ir_dump.lo ext/opcache/jit/ir/ir_emit.lo ext/opcache/jit/ir/ir_gcm.lo ext/opcache/jit/ir/ir_gdb.lo ext/opcache/jit/ir/ir_patch.lo ext/opcache/jit/ir/ir_perf.lo ext/opcache/jit/ir/ir_ra.lo ext/opcache/jit/ir/ir_save.lo ext/opcache/jit/ir/ir_sccp.lo ext/opcache/jit/ir/ir_strtab.lo ext/opcache/jit/ir/ir.lo ext/opcache/jit/zend_jit_vm_helpers.lo ext/opcache/jit/zend_jit.lo ext/opcache/jit/tls/zend_jit_tls_x86_64.lo ext/pdo/pdo.lo ext/pdo/pdo_dbh.lo ext/pdo/pdo_stmt.lo ext/pdo/pdo_sql_parser.lo ext/pdo/pdo_sqlstate.lo ext/pdo_mysql/pdo_mysql.lo ext/pdo_mysql/mysql_driver.lo ext/pdo_mysql/mysql_statement.lo ext/pdo_mysql/mysql_sql_parser.lo ext/pdo_sqlite/pdo_sqlite.lo ext/pdo_sqlite/sqlite_driver.lo ext/pdo_sqlite/sqlite_statement.lo ext/pdo_sqlite/sqlite_sql_parser.lo ext/phar/dirstream.lo ext/phar/func_interceptors.lo ext/phar/phar_object.lo ext/phar/phar_path_check.lo ext/phar/phar.lo ext/phar/stream.lo ext/phar/tar.lo ext/phar/util.lo ext/phar/zip.lo ext/posix/posix.lo ext/random/csprng.lo ext/random/engine_mt19937.lo ext/random/engine_pcgoneseq128xslrr64.lo ext/random/engine_secure.lo ext/random/engine_user.lo ext/random/engine_xoshiro256starstar.lo ext/random/gammasection.lo ext/random/random.lo ext/random/randomizer.lo ext/random/zend_utils.lo ext/reflection/php_reflection.lo ext/session/mod_user_class.lo ext/session/session.lo ext/session/mod_files.lo ext/session/mod_mm.lo ext/session/mod_user.lo ext/simplexml/simplexml.lo ext/soap/php_encoding.lo ext/soap/php_http.lo ext/soap/php_packet_soap.lo ext/soap/php_schema.lo ext/soap/php_sdl.lo ext/soap/php_xml.lo ext/soap/soap.lo ext/sockets/sockets.lo ext/sockets/multicast.lo ext/sockets/conversions.lo ext/sockets/sockaddr_conv.lo ext/sockets/sendrecvmsg.lo ext/spl/php_spl.lo ext/spl/spl_array.lo ext/spl/spl_directory.lo ext/spl/spl_dllist.lo ext/spl/spl_exceptions.lo ext/spl/spl_fixedarray.lo ext/spl/spl_functions.lo ext/spl/spl_heap.lo ext/spl/spl_iterators.lo ext/spl/spl_observer.lo ext/standard/array.lo ext/standard/assert.lo ext/standard/base64.lo ext/standard/basic_functions.lo ext/standard/browscap.lo ext/standard/crc32_x86.lo ext/standard/crc32.lo ext/standard/credits.lo ext/standard/crypt.lo ext/standard/css.lo ext/standard/datetime.lo ext/standard/dir.lo ext/standard/dl.lo ext/standard/dns.lo ext/standard/exec.lo ext/standard/file.lo ext/standard/filestat.lo ext/standard/filters.lo ext/standard/flock_compat.lo ext/standard/formatted_print.lo ext/standard/fsock.lo ext/standard/ftok.lo ext/standard/ftp_fopen_wrapper.lo ext/standard/head.lo ext/standard/hrtime.lo ext/standard/html.lo ext/standard/http_fopen_wrapper.lo ext/standard/http.lo ext/standard/image.lo ext/standard/incomplete_class.lo ext/standard/info.lo ext/standard/io_poll.lo ext/standard/iptc.lo ext/standard/levenshtein.lo ext/standard/libavifinfo/avifinfo.lo ext/standard/link.lo ext/standard/mail.lo ext/standard/math.lo ext/standard/md5.lo ext/standard/metaphone.lo ext/standard/microtime.lo ext/standard/net.lo ext/standard/pack.lo ext/standard/pageinfo.lo ext/standard/password.lo ext/standard/php_fopen_wrapper.lo ext/standard/proc_open.lo ext/standard/quot_print.lo ext/standard/scanf.lo ext/standard/sha1.lo ext/standard/soundex.lo ext/standard/streamsfuncs.lo ext/standard/string.lo ext/standard/strnatcmp.lo ext/standard/syslog.lo ext/standard/type.lo ext/standard/uniqid.lo ext/standard/url_scanner_ex.lo ext/standard/url.lo ext/standard/user_filters.lo ext/standard/uuencode.lo ext/standard/var_unserializer.lo ext/standard/var.lo ext/standard/versioning.lo ext/standard/crypt_blowfish.lo ext/standard/crypt_freesec.lo ext/standard/crypt_sha256.lo ext/standard/crypt_sha512.lo ext/standard/php_crypt_r.lo ext/tokenizer/tokenizer.lo ext/tokenizer/tokenizer_data.lo ext/uri/php_uri.lo ext/uri/php_uri_common.lo ext/uri/uri_parser_rfc3986.lo ext/uri/uri_parser_whatwg.lo ext/uri/uri_parser_php_parse_url.lo ext/uri/uriparser/src/UriCommon.lo ext/uri/uriparser/src/UriCompare.lo ext/uri/uriparser/src/UriCopy.lo ext/uri/uriparser/src/UriEscape.lo ext/uri/uriparser/src/UriFile.lo ext/uri/uriparser/src/UriIp4.lo ext/uri/uriparser/src/UriIp4Base.lo ext/uri/uriparser/src/UriMemory.lo ext/uri/uriparser/src/UriNormalize.lo ext/uri/uriparser/src/UriNormalizeBase.lo ext/uri/uriparser/src/UriParse.lo ext/uri/uriparser/src/UriParseBase.lo ext/uri/uriparser/src/UriQuery.lo ext/uri/uriparser/src/UriRecompose.lo ext/uri/uriparser/src/UriResolve.lo ext/uri/uriparser/src/UriSetFragment.lo ext/uri/uriparser/src/UriSetHostAuto.lo ext/uri/uriparser/src/UriSetHostCommon.lo ext/uri/uriparser/src/UriSetHostIp4.lo ext/uri/uriparser/src/UriSetHostIp6.lo ext/uri/uriparser/src/UriSetHostIpFuture.lo ext/uri/uriparser/src/UriSetHostRegName.lo ext/uri/uriparser/src/UriSetPath.lo ext/uri/uriparser/src/UriSetPort.lo ext/uri/uriparser/src/UriSetQuery.lo ext/uri/uriparser/src/UriSetScheme.lo ext/uri/uriparser/src/UriSetUserInfo.lo ext/uri/uriparser/src/UriShorten.lo ext/uri/uriparser/src/UriVersion.lo ext/xml/xml.lo ext/xml/compat.lo ext/xmlreader/php_xmlreader.lo ext/xmlwriter/php_xmlwriter.lo ext/mysqlnd/mysqlnd_alloc.lo ext/mysqlnd/mysqlnd_auth.lo ext/mysqlnd/mysqlnd_block_alloc.lo ext/mysqlnd/mysqlnd_charset.lo ext/mysqlnd/mysqlnd_commands.lo ext/mysqlnd/mysqlnd_connection.lo ext/mysqlnd/mysqlnd_debug.lo ext/mysqlnd/mysqlnd_driver.lo ext/mysqlnd/mysqlnd_ext_plugin.lo ext/mysqlnd/mysqlnd_loaddata.lo ext/mysqlnd/mysqlnd_plugin.lo ext/mysqlnd/mysqlnd_protocol_frame_codec.lo ext/mysqlnd/mysqlnd_ps_codec.lo ext/mysqlnd/mysqlnd_ps.lo ext/mysqlnd/mysqlnd_read_buffer.lo ext/mysqlnd/mysqlnd_result_meta.lo ext/mysqlnd/mysqlnd_result.lo ext/mysqlnd/mysqlnd_reverse_api.lo ext/mysqlnd/mysqlnd_statistics.lo ext/mysqlnd/mysqlnd_vio.lo ext/mysqlnd/mysqlnd_wireprotocol.lo ext/mysqlnd/php_mysqlnd.lo Zend/asm/make_x86_64_sysv_elf_gas.lo Zend/asm/jump_x86_64_sysv_elf_gas.lo TSRM/TSRM.lo main/explicit_bzero.lo main/fopen_wrappers.lo main/getopt.lo main/main.lo main/network.lo main/output.lo main/php_content_types.lo main/php_ini_builder.lo main/php_ini.lo main/php_glob.lo main/php_odbc_utils.lo main/php_open_temporary_file.lo main/php_scandir.lo main/php_syslog.lo main/php_ticks.lo main/php_variables.lo main/reentrancy.lo main/rfc1867.lo main/safe_bcmp.lo main/SAPI.lo main/snprintf.lo main/spprintf.lo main/strlcat.lo main/strlcpy.lo main/debug_gdb_scripts.lo main/io/php_io.lo main/io/php_io_copy_linux.lo main/io/php_io_copy_freebsd.lo main/io/php_io_copy_solaris.lo main/io/php_io_copy_macos.lo main/poll/poll_backend_epoll.lo main/poll/poll_backend_eventport.lo main/poll/poll_backend_kqueue.lo main/poll/poll_backend_poll.lo main/poll/poll_core.lo main/poll/poll_fd_table.lo main/poll/poll_handle.lo main/coro/coro_core.lo main/coro/coro_hook.lo main/coro/coro_debug.lo main/streams/cast.lo main/streams/filter.lo main/streams/glob_wrapper.lo main/streams/memory.lo main/streams/mmap.lo main/streams/plain_wrapper.lo main/streams/stream_errors.lo main/streams/streams.lo main/streams/transports.lo main/streams/userspace.lo main/streams/xp_socket.lo Zend/Optimizer/block_pass.lo Zend/Optimizer/compact_literals.lo Zend/Optimizer/compact_vars.lo Zend/Optimizer/dce.lo Zend/Optimizer/dfa_pass.lo Zend/Optimizer/escape_analysis.lo Zend/Optimizer/nop_removal.lo Zend/Optimizer/optimize_func_calls.lo Zend/Optimizer/optimize_temp_vars_5.lo Zend/Optimizer/pass1.lo Zend/Optimizer/pass3.lo Zend/Optimizer/sccp.lo Zend/Optimizer/scdf.lo Zend/Optimizer/zend_call_graph.lo Zend/Optimizer/zend_cfg.lo Zend/Optimizer/zend_dfg.lo Zend/Optimizer/zend_dump.lo Zend/Optimizer/zend_func_info.lo Zend/Optimizer/zend_inference.lo Zend/Optimizer/zend_optimizer.lo Zend/Optimizer/zend_ssa.lo Zend/zend_alloc.lo Zend/zend_API.lo Zend/zend_ast.lo Zend/zend_atomic.lo Zend/zend_attributes.lo Zend/zend_autoload.lo Zend/zend_builtin_functions.lo Zend/zend_call_stack.lo Zend/zend_closures.lo Zend/zend_compile.lo Zend/zend_constants.lo Zend/zend_cpuinfo.lo Zend/zend_default_classes.lo Zend/zend_dtrace.lo Zend/zend_enum.lo Zend/zend_exceptions.lo Zend/zend_execute_API.lo Zend/zend_execute.lo Zend/zend_extensions.lo Zend/zend_fibers.lo Zend/zend_float.lo Zend/zend_frameless_function.lo Zend/zend_gc.lo Zend/zend_gdb.lo Zend/zend_generators.lo Zend/zend_hash.lo Zend/zend_highlight.lo Zend/zend_hrtime.lo Zend/zend_inheritance.lo Zend/zend_ini_parser.lo Zend/zend_ini_scanner.lo Zend/zend_ini.lo Zend/zend_interfaces.lo Zend/zend_iterators.lo Zend/zend_language_parser.lo Zend/zend_language_scanner.lo Zend/zend_lazy_objects.lo Zend/zend_list.lo Zend/zend_llist.lo Zend/zend_max_execution_timer.lo Zend/zend_multibyte.lo Zend/zend_object_handlers.lo Zend/zend_objects_API.lo Zend/zend_objects.lo Zend/zend_observer.lo Zend/zend_opcode.lo Zend/zend_operators.lo Zend/zend_partial.lo Zend/zend_property_hooks.lo Zend/zend_ptr_stack.lo Zend/zend_signal.lo Zend/zend_smart_str.lo Zend/zend_sort.lo Zend/zend_stack.lo Zend/zend_stream.lo Zend/zend_string.lo Zend/zend_strtod.lo Zend/zend_system_id.lo Zend/zend_variables.lo Zend/zend_virtual_cwd.lo Zend/zend_vm_opcodes.lo Zend/zend_weakrefs.lo Zend/zend.lo
PHP_BINARIES = cli fpm phpdbg cgi
PHP_MODULES =
PHP_ZEND_EX =
bindir = ${exec_prefix}/bin
sbindir = ${exec_prefix}/sbin
exec_prefix = ${prefix}
program_prefix =
program_suffix =
includedir = ${prefix}/include
orig_libdir = ${exec_prefix}/lib
libdir = ${exec_prefix}/lib/php
mandir = ${datarootdir}/man
phptempdir = /sddata/DEV/php/php-8.6.0co/libs
prefix = /data/app/php86co
localstatedir = ${prefix}/var
datadir = ${datarootdir}/php
datarootdir = /data/app/php86co/php
sysconfdir = ${prefix}/etc
EXEEXT =
CC = cc -fPIC
BUILD_CC = cc -fPIC
CFLAGS = $(CFLAGS_CLEAN) -prefer-non-pic -static
CFLAGS_CLEAN = -fno-common -Wformat-truncation -Wlogical-op -Wduplicated-cond -Wno-clobbered -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -fPIE -O2 -ffp-contract=off -fvisibility=hidden -pthread -DNDEBUG -DZTS -Wimplicit-fallthrough=1 -DZEND_SIGNALS -DZEND_MAX_EXECUTION_TIMERS $(PROF_FLAGS)
CPP = cc -E
CPPFLAGS = -D_GNU_SOURCE -D_REENTRANT -pthread
CXX =
CXXFLAGS = -DNDEBUG -pthread -prefer-non-pic -static $(PROF_FLAGS)
CXXFLAGS_CLEAN = -DNDEBUG -pthread
EXTENSION_DIR = /data/app/php86co/lib/php/extensions/no-debug-zts-20261112
EXTRA_LDFLAGS = -pie -Wl,-rpath,/sddata/DEV/php/build-deps/lib -L/sddata/DEV/php/build-deps/lib -L/sddata/DEV/php/build-deps/lib
EXTRA_LDFLAGS_PROGRAM = -Wl,-zcommon-page-size=2097152 -Wl,-zmax-page-size=2097152 -pie -Wl,-rpath,/sddata/DEV/php/build-deps/lib -L/sddata/DEV/php/build-deps/lib -L/sddata/DEV/php/build-deps/lib
EXTRA_LIBS = -lresolv -lutil -lm -ldl -lpthread -lxml2 -lssl -lcrypto -lsqlite3 -lz -lcurl -lxml2 -lssl -lcrypto -lonig -lrt -lsqlite3 -lxml2 -lxml2 -lxml2 -lxml2 -lxml2 -lz -lssl -lcrypto
ZEND_EXTRA_LIBS = -lrt
INCLUDES = -I/sddata/DEV/php/php-8.6.0co/main -I/sddata/DEV/php/php-8.6.0co -I/sddata/DEV/php/php-8.6.0co/ext/date/lib -I/usr/local/include/libxml2 -I/sddata/DEV/php/build-deps/include -I/sddata/DEV/php/php-8.6.0co/ext/lexbor -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl -I/sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/include -I/sddata/DEV/php/php-8.6.0co/TSRM -I/sddata/DEV/php/php-8.6.0co/Zend
EXTRA_INCLUDES =
INSTALL_IT =
LIBTOOL = $(SHELL) $(top_builddir)/libtool --silent --preserve-dup-deps
LN_S = ln -s
NATIVE_RPATHS = -Wl,-rpath,/sddata/DEV/php/build-deps/lib
OVERALL_TARGET =
PHP_RPATHS = -R /sddata/DEV/php/build-deps/lib
PHP_SAPI = none
SHELL = /bin/sh
PHP_FRAMEWORKS =
PHP_FRAMEWORKPATH =
INSTALL_HEADERS = sapi/cli/cli.h ext/date/php_date.h ext/date/lib/timelib.h ext/date/lib/timelib_config.h ext/libxml/php_libxml.h ext/pcre/php_pcre.h ext/pcre/pcre2lib/ ext/curl/php_curl.h ext/dom/dom_ce.h ext/dom/namespace_compat.h ext/dom/xml_common.h ext/dom/xpath_callbacks.h ext/filter/php_filter.h ext/hash/php_hash_adler32.h ext/hash/php_hash_crc32.h ext/hash/php_hash_fnv.h ext/hash/php_hash_gost.h ext/hash/php_hash_haval.h ext/hash/php_hash_joaat.h ext/hash/php_hash_md.h ext/hash/php_hash_murmur.h ext/hash/php_hash_ripemd.h ext/hash/php_hash_sha.h ext/hash/php_hash_sha3.h ext/hash/php_hash_snefru.h ext/hash/php_hash_tiger.h ext/hash/php_hash_whirlpool.h ext/hash/php_hash_xxhash.h ext/hash/php_hash.h ext/hash/xxhash/xxhash.h ext/iconv/php_iconv.h ext/json/php_json_parser.h ext/json/php_json_scanner.h ext/json/php_json.h ext/lexbor/php_lexbor.h ext/mbstring/php_mbregex.h ext/mbstring/php_onig_compat.h ext/mbstring/libmbfl/config.h ext/mbstring/libmbfl/mbfl/eaw_table.h ext/mbstring/libmbfl/mbfl/mbfilter_8bit.h ext/mbstring/libmbfl/mbfl/mbfilter_pass.h ext/mbstring/libmbfl/mbfl/mbfilter_wchar.h ext/mbstring/libmbfl/mbfl/mbfilter.h ext/mbstring/libmbfl/mbfl/mbfl_consts.h ext/mbstring/libmbfl/mbfl/mbfl_convert.h ext/mbstring/libmbfl/mbfl/mbfl_defs.h ext/mbstring/libmbfl/mbfl/mbfl_encoding.h ext/mbstring/libmbfl/mbfl/mbfl_filter_output.h ext/mbstring/libmbfl/mbfl/mbfl_language.h ext/mbstring/libmbfl/mbfl/mbfl_memory_device.h ext/mbstring/libmbfl/mbfl/mbfl_string.h ext/mbstring/mbstring.h ext/opcache/zend_accelerator_api.h ext/pdo/pdo_sql_parser.h ext/pdo/php_pdo_driver.h ext/pdo/php_pdo_error.h ext/pdo/php_pdo.h ext/random/php_random_csprng.h ext/random/php_random_uint128.h ext/random/php_random.h ext/random/random_decl.h ext/session/php_session.h ext/session/mod_files.h ext/session/mod_user.h ext/simplexml/php_simplexml_exports.h ext/simplexml/php_simplexml.h ext/sockets/php_sockets.h ext/spl/php_spl.h ext/spl/spl_array.h ext/spl/spl_directory.h ext/spl/spl_dllist.h ext/spl/spl_exceptions.h ext/spl/spl_fixedarray.h ext/spl/spl_functions.h ext/spl/spl_heap.h ext/spl/spl_iterators.h ext/spl/spl_observer.h ext/standard/ ext/uri/php_uri.h ext/uri/php_uri_common.h ext/uri/php_uri_decl.h ext/uri/uri_parser_rfc3986.h ext/uri/uri_parser_whatwg.h ext/uri/uri_parser_php_parse_url.h ext/xml/expat_compat.h ext/xml/php_xml.h ext/mysqlnd/ Zend/ TSRM/ main/ main/streams/ Zend/Optimizer/zend_call_graph.h Zend/Optimizer/zend_cfg.h Zend/Optimizer/zend_dfg.h Zend/Optimizer/zend_dump.h Zend/Optimizer/zend_func_info.h Zend/Optimizer/zend_inference.h Zend/Optimizer/zend_optimizer.h Zend/Optimizer/zend_ssa.h Zend/Optimizer/zend_worklist.h main/coro/php_coro.h
all_targets = $(OVERALL_TARGET) $(PHP_MODULES) $(PHP_ZEND_EX) $(PHP_BINARIES) pharcmd
install_targets = install-binaries install-build install-headers install-programs install-pharcmd
install_binary_targets = install-cli install-fpm install-phpdbg install-cgi
phplibdir = /sddata/DEV/php/php-8.6.0co/modules
mkinstalldirs = $(top_srcdir)/build/shtool mkdir -p
INSTALL = $(top_srcdir)/build/shtool install -c
INSTALL_DATA = $(INSTALL) -m 644

COMMON_FLAGS = $(INCLUDES) $(EXTRA_INCLUDES) $(CPPFLAGS) $(PHP_FRAMEWORKPATH)

all: $(all_targets)
	@echo
	@echo "Build complete."
	@echo "Don't forget to run 'make test'."
	@echo

build-modules: $(PHP_MODULES) $(PHP_ZEND_EX)

build-binaries: $(PHP_BINARIES)

libphp.la: $(PHP_GLOBAL_OBJS) $(PHP_SAPI_OBJS)
	$(LIBTOOL) --tag=CC --mode=link $(CC) $(LIBPHP_CFLAGS) $(CFLAGS) $(EXTRA_CFLAGS) -rpath $(phptempdir) $(EXTRA_LDFLAGS) $(LDFLAGS) $(PHP_RPATHS) $(PHP_GLOBAL_OBJS) $(PHP_SAPI_OBJS) $(EXTRA_LIBS) $(ZEND_EXTRA_LIBS) -o $@
	-@$(LIBTOOL) --tag=CC --mode=install cp $@ $(phptempdir)/$@ >/dev/null 2>&1

libphp.dylib: libphp.la
	$(LIBTOOL) --tag=CC --mode=link $(CC) -dynamiclib $(LIBPHP_CFLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -rpath $(phptempdir) -install_name @rpath/$@ $(EXTRA_LDFLAGS) $(LDFLAGS) $(PHP_RPATHS) $(PHP_GLOBAL_OBJS) $(PHP_SAPI_OBJS) $(EXTRA_LIBS) $(ZEND_EXTRA_LIBS) -o $@
	-@$(LIBTOOL) --silent --tag=CC --mode=install cp $@ $(phptempdir)/$@ >/dev/null 2>&1

libs/libphp.bundle: $(PHP_GLOBAL_OBJS) $(PHP_SAPI_OBJS)
	$(CC) $(MH_BUNDLE_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) $(LDFLAGS) $(EXTRA_LDFLAGS) $(PHP_GLOBAL_OBJS:.lo=.o) $(PHP_SAPI_OBJS:.lo=.o) $(PHP_FRAMEWORKS) $(EXTRA_LIBS) $(ZEND_EXTRA_LIBS) -o $@ && cp $@ libs/libphp.so

install: $(all_targets) $(install_targets)

install-sapi: $(OVERALL_TARGET)
	@echo "Installing PHP SAPI module:       $(PHP_SAPI)"
	-@$(mkinstalldirs) $(INSTALL_ROOT)$(bindir)
	-@if test ! -r $(phptempdir)/libphp.$(SHLIB_DL_SUFFIX_NAME); then \
		for i in 0.0.0 0.0 0; do \
			if test -r $(phptempdir)/libphp.$(SHLIB_DL_SUFFIX_NAME).$$i; then \
				$(LN_S) $(phptempdir)/libphp.$(SHLIB_DL_SUFFIX_NAME).$$i $(phptempdir)/libphp.$(SHLIB_DL_SUFFIX_NAME); \
				break; \
			fi; \
		done; \
	fi
	@$(INSTALL_IT)

install-binaries: build-binaries $(install_binary_targets)

install-modules: build-modules
	@test -d modules && \
	$(mkinstalldirs) $(INSTALL_ROOT)$(EXTENSION_DIR)
	@echo "Installing shared extensions:     $(INSTALL_ROOT)$(EXTENSION_DIR)/"
	@rm -f modules/*.la >/dev/null 2>&1
	@$(INSTALL) modules/* $(INSTALL_ROOT)$(EXTENSION_DIR)

install-headers:
	-@if test "$(INSTALL_HEADERS)"; then \
		for i in `echo $(INSTALL_HEADERS)`; do \
			i=`$(top_srcdir)/build/shtool path -d $$i`; \
			paths="$$paths $(INSTALL_ROOT)$(phpincludedir)/$$i"; \
		done; \
		$(mkinstalldirs) $$paths && \
		echo "Installing header files:          $(INSTALL_ROOT)$(phpincludedir)/" && \
		for i in `echo $(INSTALL_HEADERS)`; do \
			if test "$(PHP_PECL_EXTENSION)"; then \
				src=`echo $$i | $(SED) -e "s#ext/$(PHP_PECL_EXTENSION)/##g"`; \
			else \
				src=$$i; \
			fi; \
			if test -f "$(top_srcdir)/$$src"; then \
				$(INSTALL_DATA) $(top_srcdir)/$$src $(INSTALL_ROOT)$(phpincludedir)/$$i; \
			elif test -f "$(top_builddir)/$$src"; then \
				$(INSTALL_DATA) $(top_builddir)/$$src $(INSTALL_ROOT)$(phpincludedir)/$$i; \
			else \
				(cd $(top_srcdir)/$$src && $(INSTALL_DATA) *.h $(INSTALL_ROOT)$(phpincludedir)/$$i; \
				cd $(top_builddir)/$$src && $(INSTALL_DATA) *.h $(INSTALL_ROOT)$(phpincludedir)/$$i) 2>/dev/null || true; \
			fi \
		done; \
	fi

PHP_TEST_SETTINGS = -d 'open_basedir=' -d 'output_buffering=0' -d 'memory_limit=-1'
PHP_TEST_SHARED_EXTENSIONS =  ` \
	if test "x$(PHP_MODULES)" != "x"; then \
		for i in $(PHP_MODULES)""; do \
			. $$i; \
			if test "x$$dlname" != "xdl_test.so"; then \
				$(top_srcdir)/build/shtool echo -n -- " -d extension=$$dlname"; \
			fi; \
		done; \
	fi; \
	if test "x$(PHP_ZEND_EX)" != "x"; then \
		for i in $(PHP_ZEND_EX)""; do \
			. $$i; $(top_srcdir)/build/shtool echo -n -- " -d zend_extension=$(top_builddir)/modules/$$dlname"; \
		done; \
	fi`
PHP_DEPRECATED_DIRECTIVES_REGEX = '^[\t\ ]*(magic_quotes_(gpc|runtime|sybase)?|(zend_)?extension(_debug)?(_ts)?|session\.sid_(length|bits_per_character))[\t\ ]*='

test: all
	@if test ! -z "$(PHP_EXECUTABLE)" && test -x "$(PHP_EXECUTABLE)"; then \
		INI_FILE=`$(PHP_EXECUTABLE) -d 'display_errors=stderr' -r 'echo php_ini_loaded_file();' 2> /dev/null`; \
		if test "$$INI_FILE"; then \
			$(EGREP) -h -v $(PHP_DEPRECATED_DIRECTIVES_REGEX) "$$INI_FILE" > $(top_builddir)/tmp-php.ini; \
		else \
			echo > $(top_builddir)/tmp-php.ini; \
		fi; \
		INI_SCANNED_PATH=`$(PHP_EXECUTABLE) -d 'display_errors=stderr' -r '$$a = explode(",\n", trim(php_ini_scanned_files())); echo $$a[0];' 2> /dev/null`; \
		if test "$$INI_SCANNED_PATH"; then \
			INI_SCANNED_PATH=`$(top_srcdir)/build/shtool path -d $$INI_SCANNED_PATH`; \
			$(EGREP) -h -v $(PHP_DEPRECATED_DIRECTIVES_REGEX) "$$INI_SCANNED_PATH"/*.ini >> $(top_builddir)/tmp-php.ini; \
		fi; \
		TEST_PHP_EXECUTABLE=$(PHP_EXECUTABLE) \
		TEST_PHP_SRCDIR=$(top_srcdir) \
		CC="$(CC)" \
			$(PHP_EXECUTABLE) -n -c $(top_builddir)/tmp-php.ini $(PHP_TEST_SETTINGS) $(top_srcdir)/run-tests.php -n -c $(top_builddir)/tmp-php.ini -d extension_dir=$(top_builddir)/modules/ $(PHP_TEST_SHARED_EXTENSIONS) $(TESTS); \
		TEST_RESULT_EXIT_CODE=$$?; \
		rm $(top_builddir)/tmp-php.ini; \
		exit $$TEST_RESULT_EXIT_CODE; \
	else \
		echo "ERROR: Cannot run tests without CLI sapi."; \
	fi

clean:
	find . -name \*.gcno -o -name \*.gcda | xargs rm -f
	find . -name \*.lo -o -name \*.o -o -name \*.dep | xargs rm -f
	find . -name \*.la -o -name \*.a | xargs rm -f
	find . -name \*.so | xargs rm -f
	find . -name .libs -a -type d|xargs rm -rf
	rm -f libphp.la $(SAPI_CLI_PATH) $(SAPI_CGI_PATH) $(SAPI_LITESPEED_PATH) $(SAPI_FPM_PATH) $(SAPI_PHPDBG_PATH) $(SAPI_PHPDBG_SHARED_PATH) $(OVERALL_TARGET) modules/* libs/*
	rm -f ext/opcache/jit/ir/gen_ir_fold_hash
	rm -f ext/opcache/jit/ir/minilua
	rm -f ext/opcache/jit/ir/ir_fold_hash.h
	rm -f ext/opcache/jit/ir/ir_emit_x86.h
	rm -f ext/opcache/jit/ir/ir_emit_aarch64.h

distclean: clean
	rm -f Makefile config.cache config.log config.status Makefile.objects Makefile.fragments libtool main/php_config.h main/internal_functions_cli.c main/internal_functions.c Zend/zend_dtrace_gen.h Zend/zend_dtrace_gen.h.bak Zend/zend_config.h
	rm -f main/build-defs.h scripts/phpize
	rm -f ext/date/lib/timelib_config.h ext/mbstring/libmbfl/config.h
	rm -f scripts/man1/phpize.1 scripts/php-config scripts/man1/php-config.1 sapi/cli/php.1 sapi/cgi/php-cgi.1 sapi/phpdbg/phpdbg.1 ext/phar/phar.1 ext/phar/phar.phar.1
	rm -f sapi/fpm/php-fpm.conf sapi/fpm/init.d.php-fpm sapi/fpm/php-fpm.service sapi/fpm/php-fpm.8 sapi/fpm/status.html
	rm -f ext/phar/phar.phar ext/phar/phar.php
	if test "$(srcdir)" != "$(builddir)"; then \
		rm -f ext/phar/phar/phar.inc; \
	fi

prof-gen:
	CCACHE_DISABLE=1 $(MAKE) PROF_FLAGS=-fprofile-generate all
	find . -name \*.gcda | xargs rm -f

prof-clean:
	find . -name \*.lo -o -name \*.o | xargs rm -f
	find . -name \*.la -o -name \*.a | xargs rm -f
	find . -name \*.so | xargs rm -f
	rm -f libphp.la $(SAPI_CLI_PATH) $(SAPI_CGI_PATH) $(SAPI_LITESPEED_PATH) $(SAPI_FPM_PATH) $(SAPI_PHPDBG_PATH) $(SAPI_PHPDBG_SHARED_PATH) $(OVERALL_TARGET) modules/* libs/*

prof-use:
	CCACHE_DISABLE=1 $(MAKE) PROF_FLAGS=-fprofile-use all

%_arginfo.h: %.stub.php
	@if test -e "$(top_srcdir)/build/gen_stub.php"; then \
		if test ! -z "$(PHP)"; then \
			echo Parse $< to generate $@;\
			$(PHP) $(top_srcdir)/build/gen_stub.php $<; \
		elif test ! -z "$(PHP_EXECUTABLE)" && test -x "$(PHP_EXECUTABLE)"; then \
			echo Parse $< to generate $@;\
			$(PHP_EXECUTABLE) $(top_srcdir)/build/gen_stub.php $<; \
		fi; \
	fi;

.PHONY: all clean install distclean test prof-gen prof-clean prof-use
cli: $(SAPI_CLI_PATH)

$(SAPI_CLI_PATH): $(PHP_GLOBAL_OBJS) $(PHP_BINARY_OBJS) $(PHP_CLI_OBJS)
	$(BUILD_CLI)

install-cli: $(SAPI_CLI_PATH)
	@echo "Installing PHP CLI binary:        $(INSTALL_ROOT)$(bindir)/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(bindir)
	@$(LIBTOOL) --mode=install $(INSTALL) -m 0755 $(SAPI_CLI_PATH) $(INSTALL_ROOT)$(bindir)/$(program_prefix)php$(program_suffix)$(EXEEXT)
	@echo "Installing PHP CLI man page:      $(INSTALL_ROOT)$(mandir)/man1/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(mandir)/man1
	@$(INSTALL_DATA) sapi/cli/php.1 $(INSTALL_ROOT)$(mandir)/man1/$(program_prefix)php$(program_suffix).1
fpm: $(SAPI_FPM_PATH)

$(SAPI_FPM_PATH): $(PHP_GLOBAL_OBJS) $(PHP_BINARY_OBJS) $(PHP_FASTCGI_OBJS) $(PHP_FPM_OBJS)
	$(BUILD_FPM)

install-fpm: $(SAPI_FPM_PATH)
	@echo "Installing PHP FPM binary:        $(INSTALL_ROOT)$(sbindir)/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(sbindir)
	@$(mkinstalldirs) $(INSTALL_ROOT)$(localstatedir)/log
	@$(mkinstalldirs) $(INSTALL_ROOT)$(localstatedir)/run
	@$(LIBTOOL) --mode=install $(INSTALL) -m 0755 $(SAPI_FPM_PATH) $(INSTALL_ROOT)$(sbindir)/$(program_prefix)php-fpm$(program_suffix)$(EXEEXT)

	@if test -f "$(INSTALL_ROOT)$(sysconfdir)/php-fpm.conf"; then \
		echo "Installing PHP FPM defconfig:     skipping"; \
	else \
		echo "Installing PHP FPM defconfig:     $(INSTALL_ROOT)$(sysconfdir)/" && \
		$(mkinstalldirs) $(INSTALL_ROOT)$(sysconfdir)/php-fpm.d; \
		$(INSTALL_DATA) sapi/fpm/php-fpm.conf $(INSTALL_ROOT)$(sysconfdir)/php-fpm.conf.default; \
		$(INSTALL_DATA) sapi/fpm/www.conf $(INSTALL_ROOT)$(sysconfdir)/php-fpm.d/www.conf.default; \
	fi

	@echo "Installing PHP FPM man page:      $(INSTALL_ROOT)$(mandir)/man8/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(mandir)/man8
	@$(INSTALL_DATA) sapi/fpm/php-fpm.8 $(INSTALL_ROOT)$(mandir)/man8/php-fpm$(program_suffix).8

	@echo "Installing PHP FPM status page:   $(INSTALL_ROOT)$(datadir)/fpm/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(datadir)/fpm
	@$(INSTALL_DATA) sapi/fpm/status.html $(INSTALL_ROOT)$(datadir)/fpm/status.html
phpdbg: $(SAPI_PHPDBG_PATH)

phpdbg-shared: $(SAPI_PHPDBG_SHARED_PATH)

$(SAPI_PHPDBG_SHARED_PATH): $(PHP_GLOBAL_OBJS) $(PHP_BINARY_OBJS) $(PHP_PHPDBG_OBJS)
	$(BUILD_PHPDBG_SHARED)

$(SAPI_PHPDBG_PATH): $(PHP_GLOBAL_OBJS) $(PHP_BINARY_OBJS) $(PHP_PHPDBG_OBJS)
	$(BUILD_PHPDBG)

%.c: %.y
%.c: %.l

sapi/phpdbg/phpdbg_lexer.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_parser.h

/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_lexer.c: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_lexer.l
	@(cd $(top_srcdir); $(RE2C) $(RE2C_FLAGS) -cbdFo sapi/phpdbg/phpdbg_lexer.c sapi/phpdbg/phpdbg_lexer.l)

/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_parser.h: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_parser.c
/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_parser.c: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_parser.y
	@$(YACC) $(YFLAGS) -v -d /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_parser.y -o $@

install-phpdbg: $(SAPI_PHPDBG_PATH)
	@echo "Installing phpdbg binary:         $(INSTALL_ROOT)$(bindir)/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(bindir)
	@$(mkinstalldirs) $(INSTALL_ROOT)$(localstatedir)/log
	@$(mkinstalldirs) $(INSTALL_ROOT)$(localstatedir)/run
	@$(LIBTOOL) --mode=install $(INSTALL) -m 0755 $(SAPI_PHPDBG_PATH) $(INSTALL_ROOT)$(bindir)/$(program_prefix)phpdbg$(program_suffix)$(EXEEXT)
	@echo "Installing phpdbg man page:       $(INSTALL_ROOT)$(mandir)/man1/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(mandir)/man1
	@$(INSTALL_DATA) sapi/phpdbg/phpdbg.1 $(INSTALL_ROOT)$(mandir)/man1/$(program_prefix)phpdbg$(program_suffix).1
cgi: $(SAPI_CGI_PATH)

$(SAPI_CGI_PATH): $(PHP_GLOBAL_OBJS) $(PHP_BINARY_OBJS) $(PHP_FASTCGI_OBJS) $(PHP_CGI_OBJS)
	$(BUILD_CGI)

install-cgi: $(SAPI_CGI_PATH)
	@echo "Installing PHP CGI binary:        $(INSTALL_ROOT)$(bindir)/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(bindir)
	@$(LIBTOOL) --mode=install $(INSTALL) -m 0755 $(SAPI_CGI_PATH) $(INSTALL_ROOT)$(bindir)/$(program_prefix)php-cgi$(program_suffix)$(EXEEXT)
	@echo "Installing PHP CGI man page:      $(INSTALL_ROOT)$(mandir)/man1/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(mandir)/man1
	@$(INSTALL_DATA) sapi/cgi/php-cgi.1 $(INSTALL_ROOT)$(mandir)/man1/$(program_prefix)php-cgi$(program_suffix).1
ext/fileinfo/libmagic/apprentice.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/data_file.c
/sddata/DEV/php/php-8.6.0co/ext/json/json_scanner.c /sddata/DEV/php/php-8.6.0co/ext/json/php_json_scanner_defs.h: /sddata/DEV/php/php-8.6.0co/ext/json/json_scanner.re /sddata/DEV/php/php-8.6.0co/ext/json/json_parser.tab.h
	@$(RE2C) $(RE2C_FLAGS) -t /sddata/DEV/php/php-8.6.0co/ext/json/php_json_scanner_defs.h -bci -o /sddata/DEV/php/php-8.6.0co/ext/json/json_scanner.c /sddata/DEV/php/php-8.6.0co/ext/json/json_scanner.re

/sddata/DEV/php/php-8.6.0co/ext/json/json_parser.tab.c /sddata/DEV/php/php-8.6.0co/ext/json/json_parser.tab.h: /sddata/DEV/php/php-8.6.0co/ext/json/json_parser.y
	@$(YACC) $(YFLAGS) --defines -l /sddata/DEV/php/php-8.6.0co/ext/json/json_parser.y -o /sddata/DEV/php/php-8.6.0co/ext/json/json_parser.tab.c
ext/opcache/jit/ir/minilua: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/dynasm/minilua.c
	$(BUILD_CC) /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/dynasm/minilua.c -lm -o $@

ext/opcache/jit/ir/ir_emit_$(DASM_ARCH).h: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_$(DASM_ARCH).dasc /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/dynasm/*.lua ext/opcache/jit/ir/minilua
	ext/opcache/jit/ir/minilua /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/dynasm/dynasm.lua  $(DASM_FLAGS) -o $@ /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_$(DASM_ARCH).dasc

ext/opcache/jit/ir/ir_emit.lo: \
	/sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_emit.c ext/opcache/jit/ir/ir_emit_$(DASM_ARCH).h

ext/opcache/jit/ir/gen_ir_fold_hash: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/gen_ir_fold_hash.c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_strtab.c
	$(BUILD_CC) -D${IR_TARGET} -DIR_PHP -DIR_PHP_MM=0 -o $@ /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/gen_ir_fold_hash.c

ext/opcache/jit/ir/ir_fold_hash.h: ext/opcache/jit/ir/gen_ir_fold_hash /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_fold.h /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir.h
	ext/opcache/jit/ir/gen_ir_fold_hash < /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_fold.h > ext/opcache/jit/ir/ir_fold_hash.h

ext/opcache/jit/ir/ir.lo: \
	ext/opcache/jit/ir/ir_fold_hash.h

ext/opcache/jit/zend_jit.lo: \
	/sddata/DEV/php/php-8.6.0co/ext/opcache/jit/zend_jit_helpers.c \
	/sddata/DEV/php/php-8.6.0co/ext/opcache/jit/zend_jit_ir.c

# For non-GNU make, jit/zend_jit.lo and ./jit/zend_jit.lo are considered distinct targets.
# Use this workaround to allow building from inside ext/opcache.
jit/zend_jit.lo: ext/opcache/jit/zend_jit.lo
/sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_sql_parser.c: /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_sql_parser.re
	@(cd $(top_srcdir); \
	if test -f ./pdo_sql_parser.re; then \
		$(RE2C) $(RE2C_FLAGS) -o pdo_sql_parser.c pdo_sql_parser.re; \
	else \
		$(RE2C) $(RE2C_FLAGS) -o ext/pdo/pdo_sql_parser.c ext/pdo/pdo_sql_parser.re; \
	fi)
/sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/mysql_sql_parser.c: /sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/mysql_sql_parser.re
	@(cd $(top_srcdir); \
	if test -f ./mysql_sql_parser.re; then \
		$(RE2C) $(RE2C_FLAGS) -o mysql_sql_parser.c mysql_sql_parser.re; \
	else \
		$(RE2C) $(RE2C_FLAGS) -o ext/pdo_mysql/mysql_sql_parser.c ext/pdo_mysql/mysql_sql_parser.re; \
	fi)
/sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/sqlite_sql_parser.c: /sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/sqlite_sql_parser.re
	@(cd $(top_srcdir); \
	if test -f ./sqlite_sql_parser.re; then \
		$(RE2C) $(RE2C_FLAGS) -o sqlite_sql_parser.c sqlite_sql_parser.re; \
	else \
		$(RE2C) $(RE2C_FLAGS) -o ext/pdo_sqlite/sqlite_sql_parser.c ext/pdo_sqlite/sqlite_sql_parser.re; \
	fi)
/sddata/DEV/php/php-8.6.0co/ext/phar/phar_path_check.c: /sddata/DEV/php/php-8.6.0co/ext/phar/phar_path_check.re
	@(cd $(top_srcdir); \
	if test -f ./php_phar.h; then \
		$(RE2C) $(RE2C_FLAGS) -b -o phar_path_check.c phar_path_check.re; \
	else \
		$(RE2C) $(RE2C_FLAGS) -b -o ext/phar/phar_path_check.c ext/phar/phar_path_check.re; \
	fi)

pharcmd: ext/phar/phar.php ext/phar/phar.phar

PHP_PHARCMD_SETTINGS = -n -d 'open_basedir=' -d 'output_buffering=0' -d 'memory_limit=-1' -d phar.readonly=0
PHP_PHARCMD_EXECUTABLE = ` \
	if test -x "$(top_builddir)/$(SAPI_CLI_PATH)"; then \
		$(top_srcdir)/build/shtool echo -n -- "$(top_builddir)/$(SAPI_CLI_PATH) -n"; \
		if test "x$(PHP_MODULES)" != "x"; then \
		$(top_srcdir)/build/shtool echo -n -- " -d extension_dir=$(top_builddir)/modules"; \
		for i in bz2 zlib phar; do \
			if test -f "$(top_builddir)/modules/$$i.la"; then \
				. $(top_builddir)/modules/$$i.la; $(top_srcdir)/build/shtool echo -n -- " -d extension=$$dlname"; \
			fi; \
		done; \
		fi; \
	else \
		$(top_srcdir)/build/shtool echo -n -- "$(PHP_EXECUTABLE)"; \
	fi;`
PHP_PHARCMD_BANG = `$(top_srcdir)/build/shtool echo -n -- "$(INSTALL_ROOT)$(bindir)/$(program_prefix)php$(program_suffix)$(EXEEXT)";`

ext/phar/phar/phar.inc: /sddata/DEV/php/php-8.6.0co/ext/phar/phar/phar.inc
	-@test -d ext/phar/phar || mkdir ext/phar/phar
	-@test -f ext/phar/phar/phar.inc || cp /sddata/DEV/php/php-8.6.0co/ext/phar/phar/phar.inc ext/phar/phar/phar.inc

TEST_PHP_EXECUTABLE = $(shell $(PHP_EXECUTABLE) -v 2>&1)
TEST_PHP_EXECUTABLE_RES = $(shell echo "$(TEST_PHP_EXECUTABLE)" | grep -c 'Exec format error')

ext/phar/phar.php: /sddata/DEV/php/php-8.6.0co/ext/phar/build_precommand.php /sddata/DEV/php/php-8.6.0co/ext/phar/phar/*.inc /sddata/DEV/php/php-8.6.0co/ext/phar/phar/*.php $(SAPI_CLI_PATH)
	-@(echo "Generating phar.php"; \
	if [ "$(TEST_PHP_EXECUTABLE_RES)" != 1 ]; then \
		$(PHP_PHARCMD_EXECUTABLE) $(PHP_PHARCMD_SETTINGS) /sddata/DEV/php/php-8.6.0co/ext/phar/build_precommand.php > ext/phar/phar.php; \
	else \
		echo "Skipping phar.php generating during cross compilation"; \
	fi)

ext/phar/phar.phar: ext/phar/phar.php ext/phar/phar/phar.inc /sddata/DEV/php/php-8.6.0co/ext/phar/phar/*.inc /sddata/DEV/php/php-8.6.0co/ext/phar/phar/*.php $(SAPI_CLI_PATH)
	-@(echo "Generating phar.phar"; \
	if [ "$(TEST_PHP_EXECUTABLE_RES)" != 1 ]; then \
		rm -f ext/phar/phar.phar; \
		rm -f /sddata/DEV/php/php-8.6.0co/ext/phar/phar.phar; \
		$(PHP_PHARCMD_EXECUTABLE) $(PHP_PHARCMD_SETTINGS) ext/phar/phar.php pack -f ext/phar/phar.phar -a pharcommand -c auto -p 0 -s /sddata/DEV/php/php-8.6.0co/ext/phar/phar/phar.php -h sha1 -b "$(PHP_PHARCMD_BANG)"  /sddata/DEV/php/php-8.6.0co/ext/phar/phar/; \
		chmod +x ext/phar/phar.phar; \
	else \
		echo "Skipping phar.phar generating during cross compilation"; \
	fi)

install-pharcmd: pharcmd
	@(if [ "$(TEST_PHP_EXECUTABLE_RES)" != 1 ]; then \
		$(mkinstalldirs) $(INSTALL_ROOT)$(bindir); \
		$(INSTALL) ext/phar/phar.phar $(INSTALL_ROOT)$(bindir)/$(program_prefix)phar$(program_suffix).phar; \
		rm -f $(INSTALL_ROOT)$(bindir)/$(program_prefix)phar$(program_suffix); \
		$(LN_S) -f $(program_prefix)phar$(program_suffix).phar $(INSTALL_ROOT)$(bindir)/$(program_prefix)phar$(program_suffix); \
		$(mkinstalldirs) $(INSTALL_ROOT)$(mandir)/man1; \
		$(INSTALL_DATA) ext/phar/phar.1 $(INSTALL_ROOT)$(mandir)/man1/$(program_prefix)phar$(program_suffix).1; \
		$(INSTALL_DATA) ext/phar/phar.phar.1 $(INSTALL_ROOT)$(mandir)/man1/$(program_prefix)phar$(program_suffix).phar.1; \
	else \
		echo "Skipping install-pharcmd during cross compilation"; \
	fi)
/sddata/DEV/php/php-8.6.0co/ext/standard/var_unserializer.c: /sddata/DEV/php/php-8.6.0co/ext/standard/var_unserializer.re
	@(cd $(top_srcdir); $(RE2C) $(RE2C_FLAGS) -b -o ext/standard/var_unserializer.c ext/standard/var_unserializer.re)

/sddata/DEV/php/php-8.6.0co/ext/standard/url_scanner_ex.c: /sddata/DEV/php/php-8.6.0co/ext/standard/url_scanner_ex.re
	@(cd $(top_srcdir); $(RE2C) $(RE2C_FLAGS) -b -o ext/standard/url_scanner_ex.c	ext/standard/url_scanner_ex.re)

ext/standard/info.lo: ext/standard/../../main/build-defs.h

ext/standard/basic_functions.lo: $(top_srcdir)/Zend/zend_language_parser.h
$(top_srcdir)/ext/tokenizer/tokenizer_data.c: $(top_srcdir)/Zend/zend_language_parser.y
	@if test ! -z "$(PHP)"; then \
		$(PHP) /sddata/DEV/php/php-8.6.0co/ext/tokenizer/tokenizer_data_gen.php; \
	fi;
ext/tokenizer/tokenizer.lo: $(top_srcdir)/Zend/zend_language_parser.c $(top_srcdir)/Zend/zend_language_scanner.c
#
# Build environment install
#

phpincludedir = $(includedir)/php
phpbuilddir = $(libdir)/build

BUILD_FILES = \
	scripts/phpize.m4 \
	build/libtool.m4 \
	build/ltmain.sh \
	build/lt~obsolete.m4 \
	build/ltoptions.m4 \
	build/ltsugar.m4 \
	build/ltversion.m4 \
	build/ax_check_compile_flag.m4 \
	build/ax_gcc_func_attribute.m4 \
	build/php_cxx_compile_stdcxx.m4 \
	build/pkg.m4 \
	build/Makefile.global \
	build/php.m4 \
	build/gen_stub.php \
	run-tests.php

BUILD_FILES_EXEC = \
	build/shtool \
	build/config.guess \
	build/config.sub

bin_SCRIPTS = phpize php-config
man_PAGES = phpize php-config

install-build:
	@echo "Installing build environment:     $(INSTALL_ROOT)$(phpbuilddir)/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(phpbuilddir) $(INSTALL_ROOT)$(bindir) && \
	(cd $(top_srcdir) && \
	$(INSTALL) $(BUILD_FILES_EXEC) $(INSTALL_ROOT)$(phpbuilddir) && \
	$(INSTALL_DATA) $(BUILD_FILES) $(INSTALL_ROOT)$(phpbuilddir))

install-programs:
	@echo "Installing helper programs:       $(INSTALL_ROOT)$(bindir)/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(bindir)
	@for prog in $(bin_SCRIPTS); do \
		echo "  program: $(program_prefix)$${prog}$(program_suffix)"; \
		$(INSTALL) -m 755 scripts/$${prog} $(INSTALL_ROOT)$(bindir)/$(program_prefix)$${prog}$(program_suffix); \
	done
	@echo "Installing man pages:             $(INSTALL_ROOT)$(mandir)/man1/"
	@$(mkinstalldirs) $(INSTALL_ROOT)$(mandir)/man1
	@for page in $(man_PAGES); do \
		echo "  page: $(program_prefix)$${page}$(program_suffix).1"; \
		$(INSTALL_DATA) scripts/man1/$${page}.1 $(INSTALL_ROOT)$(mandir)/man1/$(program_prefix)$${page}$(program_suffix).1; \
	done
#
# Zend
#

Zend/zend_language_scanner.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.h
Zend/zend_ini_scanner.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_ini_parser.h

/sddata/DEV/php/php-8.6.0co/Zend/zend_language_scanner.c /sddata/DEV/php/php-8.6.0co/Zend/zend_language_scanner_defs.h: /sddata/DEV/php/php-8.6.0co/Zend/zend_language_scanner.l
	@(cd $(top_srcdir); $(RE2C) $(RE2C_FLAGS) --case-inverted -cbdFt Zend/zend_language_scanner_defs.h -oZend/zend_language_scanner.c Zend/zend_language_scanner.l)

/sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.h: /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.c
/sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.c: /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.y
# Tweak zendparse to be exported through ZEND_API. This has to be revisited once
# bison supports foreign skeletons and that bison version is used. Read
# https://git.savannah.gnu.org/cgit/bison.git/tree/data/README.md for more.
	@$(YACC) $(YFLAGS) -v -d /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.y -o $@
	@$(SED) -e 's,^int zendparse\(.*\),ZEND_API int zendparse\1,g' < $@ \
	> $@.tmp && \
	mv $@.tmp $@
	@$(SED) -e 's,^int zendparse\(.*\),ZEND_API int zendparse\1,g' < /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.h \
	> /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.h.tmp && \
	mv /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.h.tmp /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.h

/sddata/DEV/php/php-8.6.0co/Zend/zend_ini_parser.h: /sddata/DEV/php/php-8.6.0co/Zend/zend_ini_parser.c
/sddata/DEV/php/php-8.6.0co/Zend/zend_ini_parser.c: /sddata/DEV/php/php-8.6.0co/Zend/zend_ini_parser.y
	@$(YACC) $(YFLAGS) -v -d /sddata/DEV/php/php-8.6.0co/Zend/zend_ini_parser.y -o $@

/sddata/DEV/php/php-8.6.0co/Zend/zend_ini_scanner.c: /sddata/DEV/php/php-8.6.0co/Zend/zend_ini_scanner.l
	@(cd $(top_srcdir); $(RE2C) $(RE2C_FLAGS) --case-inverted -cbdFt Zend/zend_ini_scanner_defs.h -oZend/zend_ini_scanner.c Zend/zend_ini_scanner.l)

# Use an intermediate target to indicate that zend_vm_gen.php produces both files
# at the same time, rather than the same recipe applying for two different targets.
# The "grouped targets" feature, which would solve this directly, is only available
# since GNU Make 4.3.
/sddata/DEV/php/php-8.6.0co/Zend/zend_vm_execute.h /sddata/DEV/php/php-8.6.0co/Zend/zend_vm_opcodes.c: vm.gen.intermediate ;
.INTERMEDIATE: vm.gen.intermediate
vm.gen.intermediate: /sddata/DEV/php/php-8.6.0co/Zend/zend_vm_def.h /sddata/DEV/php/php-8.6.0co/Zend/zend_vm_execute.skl /sddata/DEV/php/php-8.6.0co/Zend/zend_vm_gen.php
	@if test ! -z "$(PHP)"; then \
		$(PHP) /sddata/DEV/php/php-8.6.0co/Zend/zend_vm_gen.php; \
	fi;

Zend/zend_highlight.lo Zend/zend_compile.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.h

Zend/zend_execute.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_vm_execute.h /sddata/DEV/php/php-8.6.0co/Zend/zend_vm_opcodes.h
-include sapi/cli/php_cli_main.dep
sapi/cli/php_cli_main.lo: /sddata/DEV/php/php-8.6.0co/sapi/cli/php_cli_main.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/cli/ -I/sddata/DEV/php/php-8.6.0co/sapi/cli/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/cli/php_cli_main.c -o sapi/cli/php_cli_main.lo  -MMD -MF sapi/cli/php_cli_main.dep -MT sapi/cli/php_cli_main.lo
-include sapi/cli/php_cli.dep
sapi/cli/php_cli.lo: /sddata/DEV/php/php-8.6.0co/sapi/cli/php_cli.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/cli/ -I/sddata/DEV/php/php-8.6.0co/sapi/cli/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/cli/php_cli.c -o sapi/cli/php_cli.lo  -MMD -MF sapi/cli/php_cli.dep -MT sapi/cli/php_cli.lo
-include sapi/cli/php_http_parser.dep
sapi/cli/php_http_parser.lo: /sddata/DEV/php/php-8.6.0co/sapi/cli/php_http_parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/cli/ -I/sddata/DEV/php/php-8.6.0co/sapi/cli/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/cli/php_http_parser.c -o sapi/cli/php_http_parser.lo  -MMD -MF sapi/cli/php_http_parser.dep -MT sapi/cli/php_http_parser.lo
-include sapi/cli/php_cli_server.dep
sapi/cli/php_cli_server.lo: /sddata/DEV/php/php-8.6.0co/sapi/cli/php_cli_server.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/cli/ -I/sddata/DEV/php/php-8.6.0co/sapi/cli/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/cli/php_cli_server.c -o sapi/cli/php_cli_server.lo  -MMD -MF sapi/cli/php_cli_server.dep -MT sapi/cli/php_cli_server.lo
-include sapi/cli/ps_title.dep
sapi/cli/ps_title.lo: /sddata/DEV/php/php-8.6.0co/sapi/cli/ps_title.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/cli/ -I/sddata/DEV/php/php-8.6.0co/sapi/cli/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/cli/ps_title.c -o sapi/cli/ps_title.lo  -MMD -MF sapi/cli/ps_title.dep -MT sapi/cli/ps_title.lo
-include sapi/cli/php_cli_process_title.dep
sapi/cli/php_cli_process_title.lo: /sddata/DEV/php/php-8.6.0co/sapi/cli/php_cli_process_title.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/cli/ -I/sddata/DEV/php/php-8.6.0co/sapi/cli/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/cli/php_cli_process_title.c -o sapi/cli/php_cli_process_title.lo  -MMD -MF sapi/cli/php_cli_process_title.dep -MT sapi/cli/php_cli_process_title.lo
-include sapi/fpm/fpm/fpm.dep
sapi/fpm/fpm/fpm.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm.c -o sapi/fpm/fpm/fpm.lo  -MMD -MF sapi/fpm/fpm/fpm.dep -MT sapi/fpm/fpm/fpm.lo
-include sapi/fpm/fpm/fpm_children.dep
sapi/fpm/fpm/fpm_children.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_children.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_children.c -o sapi/fpm/fpm/fpm_children.lo  -MMD -MF sapi/fpm/fpm/fpm_children.dep -MT sapi/fpm/fpm/fpm_children.lo
-include sapi/fpm/fpm/fpm_cleanup.dep
sapi/fpm/fpm/fpm_cleanup.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_cleanup.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_cleanup.c -o sapi/fpm/fpm/fpm_cleanup.lo  -MMD -MF sapi/fpm/fpm/fpm_cleanup.dep -MT sapi/fpm/fpm/fpm_cleanup.lo
-include sapi/fpm/fpm/fpm_clock.dep
sapi/fpm/fpm/fpm_clock.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_clock.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_clock.c -o sapi/fpm/fpm/fpm_clock.lo  -MMD -MF sapi/fpm/fpm/fpm_clock.dep -MT sapi/fpm/fpm/fpm_clock.lo
-include sapi/fpm/fpm/fpm_conf.dep
sapi/fpm/fpm/fpm_conf.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_conf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_conf.c -o sapi/fpm/fpm/fpm_conf.lo  -MMD -MF sapi/fpm/fpm/fpm_conf.dep -MT sapi/fpm/fpm/fpm_conf.lo
-include sapi/fpm/fpm/fpm_env.dep
sapi/fpm/fpm/fpm_env.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_env.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_env.c -o sapi/fpm/fpm/fpm_env.lo  -MMD -MF sapi/fpm/fpm/fpm_env.dep -MT sapi/fpm/fpm/fpm_env.lo
-include sapi/fpm/fpm/fpm_events.dep
sapi/fpm/fpm/fpm_events.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_events.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_events.c -o sapi/fpm/fpm/fpm_events.lo  -MMD -MF sapi/fpm/fpm/fpm_events.dep -MT sapi/fpm/fpm/fpm_events.lo
-include sapi/fpm/fpm/fpm_log.dep
sapi/fpm/fpm/fpm_log.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_log.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_log.c -o sapi/fpm/fpm/fpm_log.lo  -MMD -MF sapi/fpm/fpm/fpm_log.dep -MT sapi/fpm/fpm/fpm_log.lo
-include sapi/fpm/fpm/fpm_main.dep
sapi/fpm/fpm/fpm_main.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_main.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_main.c -o sapi/fpm/fpm/fpm_main.lo  -MMD -MF sapi/fpm/fpm/fpm_main.dep -MT sapi/fpm/fpm/fpm_main.lo
-include sapi/fpm/fpm/fpm_php.dep
sapi/fpm/fpm/fpm_php.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_php.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_php.c -o sapi/fpm/fpm/fpm_php.lo  -MMD -MF sapi/fpm/fpm/fpm_php.dep -MT sapi/fpm/fpm/fpm_php.lo
-include sapi/fpm/fpm/fpm_php_trace.dep
sapi/fpm/fpm/fpm_php_trace.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_php_trace.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_php_trace.c -o sapi/fpm/fpm/fpm_php_trace.lo  -MMD -MF sapi/fpm/fpm/fpm_php_trace.dep -MT sapi/fpm/fpm/fpm_php_trace.lo
-include sapi/fpm/fpm/fpm_process_ctl.dep
sapi/fpm/fpm/fpm_process_ctl.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_process_ctl.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_process_ctl.c -o sapi/fpm/fpm/fpm_process_ctl.lo  -MMD -MF sapi/fpm/fpm/fpm_process_ctl.dep -MT sapi/fpm/fpm/fpm_process_ctl.lo
-include sapi/fpm/fpm/fpm_request.dep
sapi/fpm/fpm/fpm_request.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_request.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_request.c -o sapi/fpm/fpm/fpm_request.lo  -MMD -MF sapi/fpm/fpm/fpm_request.dep -MT sapi/fpm/fpm/fpm_request.lo
-include sapi/fpm/fpm/fpm_shm.dep
sapi/fpm/fpm/fpm_shm.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_shm.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_shm.c -o sapi/fpm/fpm/fpm_shm.lo  -MMD -MF sapi/fpm/fpm/fpm_shm.dep -MT sapi/fpm/fpm/fpm_shm.lo
-include sapi/fpm/fpm/fpm_scoreboard.dep
sapi/fpm/fpm/fpm_scoreboard.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_scoreboard.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_scoreboard.c -o sapi/fpm/fpm/fpm_scoreboard.lo  -MMD -MF sapi/fpm/fpm/fpm_scoreboard.dep -MT sapi/fpm/fpm/fpm_scoreboard.lo
-include sapi/fpm/fpm/fpm_signals.dep
sapi/fpm/fpm/fpm_signals.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_signals.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_signals.c -o sapi/fpm/fpm/fpm_signals.lo  -MMD -MF sapi/fpm/fpm/fpm_signals.dep -MT sapi/fpm/fpm/fpm_signals.lo
-include sapi/fpm/fpm/fpm_sockets.dep
sapi/fpm/fpm/fpm_sockets.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_sockets.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_sockets.c -o sapi/fpm/fpm/fpm_sockets.lo  -MMD -MF sapi/fpm/fpm/fpm_sockets.dep -MT sapi/fpm/fpm/fpm_sockets.lo
-include sapi/fpm/fpm/fpm_status.dep
sapi/fpm/fpm/fpm_status.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_status.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_status.c -o sapi/fpm/fpm/fpm_status.lo  -MMD -MF sapi/fpm/fpm/fpm_status.dep -MT sapi/fpm/fpm/fpm_status.lo
-include sapi/fpm/fpm/fpm_stdio.dep
sapi/fpm/fpm/fpm_stdio.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_stdio.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_stdio.c -o sapi/fpm/fpm/fpm_stdio.lo  -MMD -MF sapi/fpm/fpm/fpm_stdio.dep -MT sapi/fpm/fpm/fpm_stdio.lo
-include sapi/fpm/fpm/fpm_unix.dep
sapi/fpm/fpm/fpm_unix.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_unix.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_unix.c -o sapi/fpm/fpm/fpm_unix.lo  -MMD -MF sapi/fpm/fpm/fpm_unix.dep -MT sapi/fpm/fpm/fpm_unix.lo
-include sapi/fpm/fpm/fpm_worker_pool.dep
sapi/fpm/fpm/fpm_worker_pool.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_worker_pool.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_worker_pool.c -o sapi/fpm/fpm/fpm_worker_pool.lo  -MMD -MF sapi/fpm/fpm/fpm_worker_pool.dep -MT sapi/fpm/fpm/fpm_worker_pool.lo
-include sapi/fpm/fpm/zlog.dep
sapi/fpm/fpm/zlog.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/zlog.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/zlog.c -o sapi/fpm/fpm/zlog.lo  -MMD -MF sapi/fpm/fpm/zlog.dep -MT sapi/fpm/fpm/zlog.lo
-include sapi/fpm/fpm/events/select.dep
sapi/fpm/fpm/events/select.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/select.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/select.c -o sapi/fpm/fpm/events/select.lo  -MMD -MF sapi/fpm/fpm/events/select.dep -MT sapi/fpm/fpm/events/select.lo
-include sapi/fpm/fpm/events/poll.dep
sapi/fpm/fpm/events/poll.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/poll.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/poll.c -o sapi/fpm/fpm/events/poll.lo  -MMD -MF sapi/fpm/fpm/events/poll.dep -MT sapi/fpm/fpm/events/poll.lo
-include sapi/fpm/fpm/events/epoll.dep
sapi/fpm/fpm/events/epoll.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/epoll.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/epoll.c -o sapi/fpm/fpm/events/epoll.lo  -MMD -MF sapi/fpm/fpm/events/epoll.dep -MT sapi/fpm/fpm/events/epoll.lo
-include sapi/fpm/fpm/events/kqueue.dep
sapi/fpm/fpm/events/kqueue.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/kqueue.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/kqueue.c -o sapi/fpm/fpm/events/kqueue.lo  -MMD -MF sapi/fpm/fpm/events/kqueue.dep -MT sapi/fpm/fpm/events/kqueue.lo
-include sapi/fpm/fpm/events/port.dep
sapi/fpm/fpm/events/port.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/port.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/events/port.c -o sapi/fpm/fpm/events/port.lo  -MMD -MF sapi/fpm/fpm/events/port.dep -MT sapi/fpm/fpm/events/port.lo
-include sapi/fpm/fpm/fpm_trace.dep
sapi/fpm/fpm/fpm_trace.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_trace.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_trace.c -o sapi/fpm/fpm/fpm_trace.lo  -MMD -MF sapi/fpm/fpm/fpm_trace.dep -MT sapi/fpm/fpm/fpm_trace.lo
-include sapi/fpm/fpm/fpm_trace_ptrace.dep
sapi/fpm/fpm/fpm_trace_ptrace.lo: /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_trace_ptrace.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/fpm/ -I/sddata/DEV/php/php-8.6.0co/sapi/fpm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/sapi/fpm -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/fpm/fpm/fpm_trace_ptrace.c -o sapi/fpm/fpm/fpm_trace_ptrace.lo  -MMD -MF sapi/fpm/fpm/fpm_trace_ptrace.dep -MT sapi/fpm/fpm/fpm_trace_ptrace.lo
-include sapi/phpdbg/phpdbg_bp.dep
sapi/phpdbg/phpdbg_bp.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_bp.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_bp.c -o sapi/phpdbg/phpdbg_bp.lo  -MMD -MF sapi/phpdbg/phpdbg_bp.dep -MT sapi/phpdbg/phpdbg_bp.lo
-include sapi/phpdbg/phpdbg_break.dep
sapi/phpdbg/phpdbg_break.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_break.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_break.c -o sapi/phpdbg/phpdbg_break.lo  -MMD -MF sapi/phpdbg/phpdbg_break.dep -MT sapi/phpdbg/phpdbg_break.lo
-include sapi/phpdbg/phpdbg_btree.dep
sapi/phpdbg/phpdbg_btree.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_btree.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_btree.c -o sapi/phpdbg/phpdbg_btree.lo  -MMD -MF sapi/phpdbg/phpdbg_btree.dep -MT sapi/phpdbg/phpdbg_btree.lo
-include sapi/phpdbg/phpdbg_cmd.dep
sapi/phpdbg/phpdbg_cmd.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_cmd.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_cmd.c -o sapi/phpdbg/phpdbg_cmd.lo  -MMD -MF sapi/phpdbg/phpdbg_cmd.dep -MT sapi/phpdbg/phpdbg_cmd.lo
-include sapi/phpdbg/phpdbg_frame.dep
sapi/phpdbg/phpdbg_frame.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_frame.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_frame.c -o sapi/phpdbg/phpdbg_frame.lo  -MMD -MF sapi/phpdbg/phpdbg_frame.dep -MT sapi/phpdbg/phpdbg_frame.lo
-include sapi/phpdbg/phpdbg_help.dep
sapi/phpdbg/phpdbg_help.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_help.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_help.c -o sapi/phpdbg/phpdbg_help.lo  -MMD -MF sapi/phpdbg/phpdbg_help.dep -MT sapi/phpdbg/phpdbg_help.lo
-include sapi/phpdbg/phpdbg_info.dep
sapi/phpdbg/phpdbg_info.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_info.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_info.c -o sapi/phpdbg/phpdbg_info.lo  -MMD -MF sapi/phpdbg/phpdbg_info.dep -MT sapi/phpdbg/phpdbg_info.lo
-include sapi/phpdbg/phpdbg_io.dep
sapi/phpdbg/phpdbg_io.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_io.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_io.c -o sapi/phpdbg/phpdbg_io.lo  -MMD -MF sapi/phpdbg/phpdbg_io.dep -MT sapi/phpdbg/phpdbg_io.lo
-include sapi/phpdbg/phpdbg_lexer.dep
sapi/phpdbg/phpdbg_lexer.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_lexer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_lexer.c -o sapi/phpdbg/phpdbg_lexer.lo  -MMD -MF sapi/phpdbg/phpdbg_lexer.dep -MT sapi/phpdbg/phpdbg_lexer.lo
-include sapi/phpdbg/phpdbg_list.dep
sapi/phpdbg/phpdbg_list.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_list.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_list.c -o sapi/phpdbg/phpdbg_list.lo  -MMD -MF sapi/phpdbg/phpdbg_list.dep -MT sapi/phpdbg/phpdbg_list.lo
-include sapi/phpdbg/phpdbg_out.dep
sapi/phpdbg/phpdbg_out.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_out.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_out.c -o sapi/phpdbg/phpdbg_out.lo  -MMD -MF sapi/phpdbg/phpdbg_out.dep -MT sapi/phpdbg/phpdbg_out.lo
-include sapi/phpdbg/phpdbg_parser.dep
sapi/phpdbg/phpdbg_parser.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_parser.c -o sapi/phpdbg/phpdbg_parser.lo  -MMD -MF sapi/phpdbg/phpdbg_parser.dep -MT sapi/phpdbg/phpdbg_parser.lo
-include sapi/phpdbg/phpdbg_print.dep
sapi/phpdbg/phpdbg_print.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_print.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_print.c -o sapi/phpdbg/phpdbg_print.lo  -MMD -MF sapi/phpdbg/phpdbg_print.dep -MT sapi/phpdbg/phpdbg_print.lo
-include sapi/phpdbg/phpdbg_prompt.dep
sapi/phpdbg/phpdbg_prompt.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_prompt.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_prompt.c -o sapi/phpdbg/phpdbg_prompt.lo  -MMD -MF sapi/phpdbg/phpdbg_prompt.dep -MT sapi/phpdbg/phpdbg_prompt.lo
-include sapi/phpdbg/phpdbg_set.dep
sapi/phpdbg/phpdbg_set.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_set.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_set.c -o sapi/phpdbg/phpdbg_set.lo  -MMD -MF sapi/phpdbg/phpdbg_set.dep -MT sapi/phpdbg/phpdbg_set.lo
-include sapi/phpdbg/phpdbg_sigsafe.dep
sapi/phpdbg/phpdbg_sigsafe.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_sigsafe.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_sigsafe.c -o sapi/phpdbg/phpdbg_sigsafe.lo  -MMD -MF sapi/phpdbg/phpdbg_sigsafe.dep -MT sapi/phpdbg/phpdbg_sigsafe.lo
-include sapi/phpdbg/phpdbg_utils.dep
sapi/phpdbg/phpdbg_utils.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_utils.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_utils.c -o sapi/phpdbg/phpdbg_utils.lo  -MMD -MF sapi/phpdbg/phpdbg_utils.dep -MT sapi/phpdbg/phpdbg_utils.lo
-include sapi/phpdbg/phpdbg_watch.dep
sapi/phpdbg/phpdbg_watch.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_watch.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg_watch.c -o sapi/phpdbg/phpdbg_watch.lo  -MMD -MF sapi/phpdbg/phpdbg_watch.dep -MT sapi/phpdbg/phpdbg_watch.lo
-include sapi/phpdbg/phpdbg.dep
sapi/phpdbg/phpdbg.lo: /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/phpdbg/ -I/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg.c -o sapi/phpdbg/phpdbg.lo  -MMD -MF sapi/phpdbg/phpdbg.dep -MT sapi/phpdbg/phpdbg.lo
-include sapi/cgi/cgi_main.dep
sapi/cgi/cgi_main.lo: /sddata/DEV/php/php-8.6.0co/sapi/cgi/cgi_main.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Isapi/cgi/ -I/sddata/DEV/php/php-8.6.0co/sapi/cgi/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/sapi/cgi/cgi_main.c -o sapi/cgi/cgi_main.lo  -MMD -MF sapi/cgi/cgi_main.dep -MT sapi/cgi/cgi_main.lo
-include ext/date/php_date.dep
ext/date/php_date.lo: /sddata/DEV/php/php-8.6.0co/ext/date/php_date.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -Iext/date/lib -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/date/php_date.c -o ext/date/php_date.lo  -MMD -MF ext/date/php_date.dep -MT ext/date/php_date.lo
-include ext/date/php_time.dep
ext/date/php_time.lo: /sddata/DEV/php/php-8.6.0co/ext/date/php_time.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -Iext/date/lib -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/date/php_time.c -o ext/date/php_time.lo  -MMD -MF ext/date/php_time.dep -MT ext/date/php_time.lo
-include ext/date/time_duration.dep
ext/date/time_duration.lo: /sddata/DEV/php/php-8.6.0co/ext/date/time_duration.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -Iext/date/lib -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/date/time_duration.c -o ext/date/time_duration.lo  -MMD -MF ext/date/time_duration.dep -MT ext/date/time_duration.lo
-include ext/date/lib/astro.dep
ext/date/lib/astro.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/astro.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/astro.c -o ext/date/lib/astro.lo  -MMD -MF ext/date/lib/astro.dep -MT ext/date/lib/astro.lo
-include ext/date/lib/dow.dep
ext/date/lib/dow.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/dow.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/dow.c -o ext/date/lib/dow.lo  -MMD -MF ext/date/lib/dow.dep -MT ext/date/lib/dow.lo
-include ext/date/lib/duration.dep
ext/date/lib/duration.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/duration.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/duration.c -o ext/date/lib/duration.lo  -MMD -MF ext/date/lib/duration.dep -MT ext/date/lib/duration.lo
-include ext/date/lib/parse_date.dep
ext/date/lib/parse_date.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/parse_date.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/parse_date.c -o ext/date/lib/parse_date.lo  -MMD -MF ext/date/lib/parse_date.dep -MT ext/date/lib/parse_date.lo
-include ext/date/lib/parse_tz.dep
ext/date/lib/parse_tz.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/parse_tz.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/parse_tz.c -o ext/date/lib/parse_tz.lo  -MMD -MF ext/date/lib/parse_tz.dep -MT ext/date/lib/parse_tz.lo
-include ext/date/lib/parse_posix.dep
ext/date/lib/parse_posix.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/parse_posix.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/parse_posix.c -o ext/date/lib/parse_posix.lo  -MMD -MF ext/date/lib/parse_posix.dep -MT ext/date/lib/parse_posix.lo
-include ext/date/lib/timelib.dep
ext/date/lib/timelib.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/timelib.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/timelib.c -o ext/date/lib/timelib.lo  -MMD -MF ext/date/lib/timelib.dep -MT ext/date/lib/timelib.lo
-include ext/date/lib/tm2unixtime.dep
ext/date/lib/tm2unixtime.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/tm2unixtime.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/tm2unixtime.c -o ext/date/lib/tm2unixtime.lo  -MMD -MF ext/date/lib/tm2unixtime.dep -MT ext/date/lib/tm2unixtime.lo
-include ext/date/lib/unixtime2tm.dep
ext/date/lib/unixtime2tm.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/unixtime2tm.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/unixtime2tm.c -o ext/date/lib/unixtime2tm.lo  -MMD -MF ext/date/lib/unixtime2tm.dep -MT ext/date/lib/unixtime2tm.lo
-include ext/date/lib/parse_iso_intervals.dep
ext/date/lib/parse_iso_intervals.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/parse_iso_intervals.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/parse_iso_intervals.c -o ext/date/lib/parse_iso_intervals.lo  -MMD -MF ext/date/lib/parse_iso_intervals.dep -MT ext/date/lib/parse_iso_intervals.lo
-include ext/date/lib/interval.dep
ext/date/lib/interval.lo: /sddata/DEV/php/php-8.6.0co/ext/date/lib/interval.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/date/ -I/sddata/DEV/php/php-8.6.0co/ext/date/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -Wno-implicit-fallthrough -DHAVE_TIMELIB_CONFIG_H=1 -fwrapv -c /sddata/DEV/php/php-8.6.0co/ext/date/lib/interval.c -o ext/date/lib/interval.lo  -MMD -MF ext/date/lib/interval.dep -MT ext/date/lib/interval.lo
-include ext/libxml/libxml.dep
ext/libxml/libxml.lo: /sddata/DEV/php/php-8.6.0co/ext/libxml/libxml.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/libxml/ -I/sddata/DEV/php/php-8.6.0co/ext/libxml/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/libxml/libxml.c -o ext/libxml/libxml.lo  -MMD -MF ext/libxml/libxml.dep -MT ext/libxml/libxml.lo
-include ext/libxml/mime_sniff.dep
ext/libxml/mime_sniff.lo: /sddata/DEV/php/php-8.6.0co/ext/libxml/mime_sniff.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/libxml/ -I/sddata/DEV/php/php-8.6.0co/ext/libxml/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/libxml/mime_sniff.c -o ext/libxml/mime_sniff.lo  -MMD -MF ext/libxml/mime_sniff.dep -MT ext/libxml/mime_sniff.lo
-include ext/libxml/image_svg.dep
ext/libxml/image_svg.lo: /sddata/DEV/php/php-8.6.0co/ext/libxml/image_svg.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/libxml/ -I/sddata/DEV/php/php-8.6.0co/ext/libxml/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/libxml/image_svg.c -o ext/libxml/image_svg.lo  -MMD -MF ext/libxml/image_svg.dep -MT ext/libxml/image_svg.lo
-include ext/openssl/openssl.dep
ext/openssl/openssl.lo: /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/openssl/ -I/sddata/DEV/php/php-8.6.0co/ext/openssl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl.c -o ext/openssl/openssl.lo  -MMD -MF ext/openssl/openssl.dep -MT ext/openssl/openssl.lo
-include ext/openssl/openssl_pwhash.dep
ext/openssl/openssl_pwhash.lo: /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl_pwhash.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/openssl/ -I/sddata/DEV/php/php-8.6.0co/ext/openssl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl_pwhash.c -o ext/openssl/openssl_pwhash.lo  -MMD -MF ext/openssl/openssl_pwhash.dep -MT ext/openssl/openssl_pwhash.lo
-include ext/openssl/openssl_backend_common.dep
ext/openssl/openssl_backend_common.lo: /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl_backend_common.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/openssl/ -I/sddata/DEV/php/php-8.6.0co/ext/openssl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl_backend_common.c -o ext/openssl/openssl_backend_common.lo  -MMD -MF ext/openssl/openssl_backend_common.dep -MT ext/openssl/openssl_backend_common.lo
-include ext/openssl/openssl_backend_v1.dep
ext/openssl/openssl_backend_v1.lo: /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl_backend_v1.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/openssl/ -I/sddata/DEV/php/php-8.6.0co/ext/openssl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl_backend_v1.c -o ext/openssl/openssl_backend_v1.lo  -MMD -MF ext/openssl/openssl_backend_v1.dep -MT ext/openssl/openssl_backend_v1.lo
-include ext/openssl/openssl_backend_v3.dep
ext/openssl/openssl_backend_v3.lo: /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl_backend_v3.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/openssl/ -I/sddata/DEV/php/php-8.6.0co/ext/openssl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/openssl/openssl_backend_v3.c -o ext/openssl/openssl_backend_v3.lo  -MMD -MF ext/openssl/openssl_backend_v3.dep -MT ext/openssl/openssl_backend_v3.lo
-include ext/openssl/xp_ssl.dep
ext/openssl/xp_ssl.lo: /sddata/DEV/php/php-8.6.0co/ext/openssl/xp_ssl.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/openssl/ -I/sddata/DEV/php/php-8.6.0co/ext/openssl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/openssl/xp_ssl.c -o ext/openssl/xp_ssl.lo  -MMD -MF ext/openssl/xp_ssl.dep -MT ext/openssl/xp_ssl.lo
-include ext/pcre/pcre2lib/pcre2_auto_possess.dep
ext/pcre/pcre2lib/pcre2_auto_possess.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_auto_possess.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_auto_possess.c -o ext/pcre/pcre2lib/pcre2_auto_possess.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_auto_possess.dep -MT ext/pcre/pcre2lib/pcre2_auto_possess.lo
-include ext/pcre/pcre2lib/pcre2_chartables.dep
ext/pcre/pcre2lib/pcre2_chartables.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_chartables.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_chartables.c -o ext/pcre/pcre2lib/pcre2_chartables.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_chartables.dep -MT ext/pcre/pcre2lib/pcre2_chartables.lo
-include ext/pcre/pcre2lib/pcre2_chkdint.dep
ext/pcre/pcre2lib/pcre2_chkdint.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_chkdint.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_chkdint.c -o ext/pcre/pcre2lib/pcre2_chkdint.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_chkdint.dep -MT ext/pcre/pcre2lib/pcre2_chkdint.lo
-include ext/pcre/pcre2lib/pcre2_compile.dep
ext/pcre/pcre2lib/pcre2_compile.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_compile.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_compile.c -o ext/pcre/pcre2lib/pcre2_compile.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_compile.dep -MT ext/pcre/pcre2lib/pcre2_compile.lo
-include ext/pcre/pcre2lib/pcre2_config.dep
ext/pcre/pcre2lib/pcre2_config.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_config.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_config.c -o ext/pcre/pcre2lib/pcre2_config.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_config.dep -MT ext/pcre/pcre2lib/pcre2_config.lo
-include ext/pcre/pcre2lib/pcre2_context.dep
ext/pcre/pcre2lib/pcre2_context.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_context.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_context.c -o ext/pcre/pcre2lib/pcre2_context.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_context.dep -MT ext/pcre/pcre2lib/pcre2_context.lo
-include ext/pcre/pcre2lib/pcre2_convert.dep
ext/pcre/pcre2lib/pcre2_convert.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_convert.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_convert.c -o ext/pcre/pcre2lib/pcre2_convert.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_convert.dep -MT ext/pcre/pcre2lib/pcre2_convert.lo
-include ext/pcre/pcre2lib/pcre2_dfa_match.dep
ext/pcre/pcre2lib/pcre2_dfa_match.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_dfa_match.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_dfa_match.c -o ext/pcre/pcre2lib/pcre2_dfa_match.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_dfa_match.dep -MT ext/pcre/pcre2lib/pcre2_dfa_match.lo
-include ext/pcre/pcre2lib/pcre2_error.dep
ext/pcre/pcre2lib/pcre2_error.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_error.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_error.c -o ext/pcre/pcre2lib/pcre2_error.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_error.dep -MT ext/pcre/pcre2lib/pcre2_error.lo
-include ext/pcre/pcre2lib/pcre2_extuni.dep
ext/pcre/pcre2lib/pcre2_extuni.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_extuni.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_extuni.c -o ext/pcre/pcre2lib/pcre2_extuni.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_extuni.dep -MT ext/pcre/pcre2lib/pcre2_extuni.lo
-include ext/pcre/pcre2lib/pcre2_find_bracket.dep
ext/pcre/pcre2lib/pcre2_find_bracket.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_find_bracket.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_find_bracket.c -o ext/pcre/pcre2lib/pcre2_find_bracket.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_find_bracket.dep -MT ext/pcre/pcre2lib/pcre2_find_bracket.lo
-include ext/pcre/pcre2lib/pcre2_jit_compile.dep
ext/pcre/pcre2lib/pcre2_jit_compile.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_jit_compile.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_jit_compile.c -o ext/pcre/pcre2lib/pcre2_jit_compile.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_jit_compile.dep -MT ext/pcre/pcre2lib/pcre2_jit_compile.lo
-include ext/pcre/pcre2lib/pcre2_maketables.dep
ext/pcre/pcre2lib/pcre2_maketables.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_maketables.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_maketables.c -o ext/pcre/pcre2lib/pcre2_maketables.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_maketables.dep -MT ext/pcre/pcre2lib/pcre2_maketables.lo
-include ext/pcre/pcre2lib/pcre2_match_data.dep
ext/pcre/pcre2lib/pcre2_match_data.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_match_data.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_match_data.c -o ext/pcre/pcre2lib/pcre2_match_data.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_match_data.dep -MT ext/pcre/pcre2lib/pcre2_match_data.lo
-include ext/pcre/pcre2lib/pcre2_match.dep
ext/pcre/pcre2lib/pcre2_match.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_match.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_match.c -o ext/pcre/pcre2lib/pcre2_match.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_match.dep -MT ext/pcre/pcre2lib/pcre2_match.lo
-include ext/pcre/pcre2lib/pcre2_newline.dep
ext/pcre/pcre2lib/pcre2_newline.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_newline.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_newline.c -o ext/pcre/pcre2lib/pcre2_newline.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_newline.dep -MT ext/pcre/pcre2lib/pcre2_newline.lo
-include ext/pcre/pcre2lib/pcre2_ord2utf.dep
ext/pcre/pcre2lib/pcre2_ord2utf.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_ord2utf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_ord2utf.c -o ext/pcre/pcre2lib/pcre2_ord2utf.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_ord2utf.dep -MT ext/pcre/pcre2lib/pcre2_ord2utf.lo
-include ext/pcre/pcre2lib/pcre2_pattern_info.dep
ext/pcre/pcre2lib/pcre2_pattern_info.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_pattern_info.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_pattern_info.c -o ext/pcre/pcre2lib/pcre2_pattern_info.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_pattern_info.dep -MT ext/pcre/pcre2lib/pcre2_pattern_info.lo
-include ext/pcre/pcre2lib/pcre2_script_run.dep
ext/pcre/pcre2lib/pcre2_script_run.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_script_run.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_script_run.c -o ext/pcre/pcre2lib/pcre2_script_run.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_script_run.dep -MT ext/pcre/pcre2lib/pcre2_script_run.lo
-include ext/pcre/pcre2lib/pcre2_serialize.dep
ext/pcre/pcre2lib/pcre2_serialize.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_serialize.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_serialize.c -o ext/pcre/pcre2lib/pcre2_serialize.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_serialize.dep -MT ext/pcre/pcre2lib/pcre2_serialize.lo
-include ext/pcre/pcre2lib/pcre2_string_utils.dep
ext/pcre/pcre2lib/pcre2_string_utils.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_string_utils.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_string_utils.c -o ext/pcre/pcre2lib/pcre2_string_utils.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_string_utils.dep -MT ext/pcre/pcre2lib/pcre2_string_utils.lo
-include ext/pcre/pcre2lib/pcre2_study.dep
ext/pcre/pcre2lib/pcre2_study.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_study.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_study.c -o ext/pcre/pcre2lib/pcre2_study.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_study.dep -MT ext/pcre/pcre2lib/pcre2_study.lo
-include ext/pcre/pcre2lib/pcre2_substitute.dep
ext/pcre/pcre2lib/pcre2_substitute.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_substitute.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_substitute.c -o ext/pcre/pcre2lib/pcre2_substitute.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_substitute.dep -MT ext/pcre/pcre2lib/pcre2_substitute.lo
-include ext/pcre/pcre2lib/pcre2_substring.dep
ext/pcre/pcre2lib/pcre2_substring.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_substring.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_substring.c -o ext/pcre/pcre2lib/pcre2_substring.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_substring.dep -MT ext/pcre/pcre2lib/pcre2_substring.lo
-include ext/pcre/pcre2lib/pcre2_tables.dep
ext/pcre/pcre2lib/pcre2_tables.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_tables.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_tables.c -o ext/pcre/pcre2lib/pcre2_tables.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_tables.dep -MT ext/pcre/pcre2lib/pcre2_tables.lo
-include ext/pcre/pcre2lib/pcre2_ucd.dep
ext/pcre/pcre2lib/pcre2_ucd.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_ucd.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_ucd.c -o ext/pcre/pcre2lib/pcre2_ucd.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_ucd.dep -MT ext/pcre/pcre2lib/pcre2_ucd.lo
-include ext/pcre/pcre2lib/pcre2_valid_utf.dep
ext/pcre/pcre2lib/pcre2_valid_utf.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_valid_utf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_valid_utf.c -o ext/pcre/pcre2lib/pcre2_valid_utf.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_valid_utf.dep -MT ext/pcre/pcre2lib/pcre2_valid_utf.lo
-include ext/pcre/pcre2lib/pcre2_xclass.dep
ext/pcre/pcre2lib/pcre2_xclass.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_xclass.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib/pcre2_xclass.c -o ext/pcre/pcre2lib/pcre2_xclass.lo  -MMD -MF ext/pcre/pcre2lib/pcre2_xclass.dep -MT ext/pcre/pcre2lib/pcre2_xclass.lo
-include ext/pcre/php_pcre.dep
ext/pcre/php_pcre.lo: /sddata/DEV/php/php-8.6.0co/ext/pcre/php_pcre.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pcre/ -I/sddata/DEV/php/php-8.6.0co/ext/pcre/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)   -Wno-implicit-fallthrough -DHAVE_CONFIG_H -DHAVE_MEMMOVE -I/sddata/DEV/php/php-8.6.0co/ext/pcre/pcre2lib  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pcre/php_pcre.c -o ext/pcre/php_pcre.lo  -MMD -MF ext/pcre/php_pcre.dep -MT ext/pcre/php_pcre.lo
-include ext/sqlite3/sqlite3.dep
ext/sqlite3/sqlite3.lo: /sddata/DEV/php/php-8.6.0co/ext/sqlite3/sqlite3.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/sqlite3/ -I/sddata/DEV/php/php-8.6.0co/ext/sqlite3/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/sqlite3/sqlite3.c -o ext/sqlite3/sqlite3.lo  -MMD -MF ext/sqlite3/sqlite3.dep -MT ext/sqlite3/sqlite3.lo
-include ext/zlib/zlib.dep
ext/zlib/zlib.lo: /sddata/DEV/php/php-8.6.0co/ext/zlib/zlib.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/zlib/ -I/sddata/DEV/php/php-8.6.0co/ext/zlib/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/zlib/zlib.c -o ext/zlib/zlib.lo  -MMD -MF ext/zlib/zlib.dep -MT ext/zlib/zlib.lo
-include ext/zlib/zlib_fopen_wrapper.dep
ext/zlib/zlib_fopen_wrapper.lo: /sddata/DEV/php/php-8.6.0co/ext/zlib/zlib_fopen_wrapper.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/zlib/ -I/sddata/DEV/php/php-8.6.0co/ext/zlib/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/zlib/zlib_fopen_wrapper.c -o ext/zlib/zlib_fopen_wrapper.lo  -MMD -MF ext/zlib/zlib_fopen_wrapper.dep -MT ext/zlib/zlib_fopen_wrapper.lo
-include ext/zlib/zlib_filter.dep
ext/zlib/zlib_filter.lo: /sddata/DEV/php/php-8.6.0co/ext/zlib/zlib_filter.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/zlib/ -I/sddata/DEV/php/php-8.6.0co/ext/zlib/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/zlib/zlib_filter.c -o ext/zlib/zlib_filter.lo  -MMD -MF ext/zlib/zlib_filter.dep -MT ext/zlib/zlib_filter.lo
-include ext/calendar/calendar.dep
ext/calendar/calendar.lo: /sddata/DEV/php/php-8.6.0co/ext/calendar/calendar.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/calendar/ -I/sddata/DEV/php/php-8.6.0co/ext/calendar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/calendar/calendar.c -o ext/calendar/calendar.lo  -MMD -MF ext/calendar/calendar.dep -MT ext/calendar/calendar.lo
-include ext/calendar/dow.dep
ext/calendar/dow.lo: /sddata/DEV/php/php-8.6.0co/ext/calendar/dow.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/calendar/ -I/sddata/DEV/php/php-8.6.0co/ext/calendar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/calendar/dow.c -o ext/calendar/dow.lo  -MMD -MF ext/calendar/dow.dep -MT ext/calendar/dow.lo
-include ext/calendar/french.dep
ext/calendar/french.lo: /sddata/DEV/php/php-8.6.0co/ext/calendar/french.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/calendar/ -I/sddata/DEV/php/php-8.6.0co/ext/calendar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/calendar/french.c -o ext/calendar/french.lo  -MMD -MF ext/calendar/french.dep -MT ext/calendar/french.lo
-include ext/calendar/gregor.dep
ext/calendar/gregor.lo: /sddata/DEV/php/php-8.6.0co/ext/calendar/gregor.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/calendar/ -I/sddata/DEV/php/php-8.6.0co/ext/calendar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/calendar/gregor.c -o ext/calendar/gregor.lo  -MMD -MF ext/calendar/gregor.dep -MT ext/calendar/gregor.lo
-include ext/calendar/jewish.dep
ext/calendar/jewish.lo: /sddata/DEV/php/php-8.6.0co/ext/calendar/jewish.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/calendar/ -I/sddata/DEV/php/php-8.6.0co/ext/calendar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/calendar/jewish.c -o ext/calendar/jewish.lo  -MMD -MF ext/calendar/jewish.dep -MT ext/calendar/jewish.lo
-include ext/calendar/julian.dep
ext/calendar/julian.lo: /sddata/DEV/php/php-8.6.0co/ext/calendar/julian.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/calendar/ -I/sddata/DEV/php/php-8.6.0co/ext/calendar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/calendar/julian.c -o ext/calendar/julian.lo  -MMD -MF ext/calendar/julian.dep -MT ext/calendar/julian.lo
-include ext/calendar/easter.dep
ext/calendar/easter.lo: /sddata/DEV/php/php-8.6.0co/ext/calendar/easter.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/calendar/ -I/sddata/DEV/php/php-8.6.0co/ext/calendar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/calendar/easter.c -o ext/calendar/easter.lo  -MMD -MF ext/calendar/easter.dep -MT ext/calendar/easter.lo
-include ext/calendar/cal_unix.dep
ext/calendar/cal_unix.lo: /sddata/DEV/php/php-8.6.0co/ext/calendar/cal_unix.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/calendar/ -I/sddata/DEV/php/php-8.6.0co/ext/calendar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/calendar/cal_unix.c -o ext/calendar/cal_unix.lo  -MMD -MF ext/calendar/cal_unix.dep -MT ext/calendar/cal_unix.lo
-include ext/ctype/ctype.dep
ext/ctype/ctype.lo: /sddata/DEV/php/php-8.6.0co/ext/ctype/ctype.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/ctype/ -I/sddata/DEV/php/php-8.6.0co/ext/ctype/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/ctype/ctype.c -o ext/ctype/ctype.lo  -MMD -MF ext/ctype/ctype.dep -MT ext/ctype/ctype.lo
-include ext/curl/interface.dep
ext/curl/interface.lo: /sddata/DEV/php/php-8.6.0co/ext/curl/interface.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/curl/ -I/sddata/DEV/php/php-8.6.0co/ext/curl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/curl/interface.c -o ext/curl/interface.lo  -MMD -MF ext/curl/interface.dep -MT ext/curl/interface.lo
-include ext/curl/multi.dep
ext/curl/multi.lo: /sddata/DEV/php/php-8.6.0co/ext/curl/multi.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/curl/ -I/sddata/DEV/php/php-8.6.0co/ext/curl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/curl/multi.c -o ext/curl/multi.lo  -MMD -MF ext/curl/multi.dep -MT ext/curl/multi.lo
-include ext/curl/share.dep
ext/curl/share.lo: /sddata/DEV/php/php-8.6.0co/ext/curl/share.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/curl/ -I/sddata/DEV/php/php-8.6.0co/ext/curl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/curl/share.c -o ext/curl/share.lo  -MMD -MF ext/curl/share.dep -MT ext/curl/share.lo
-include ext/curl/curl_file.dep
ext/curl/curl_file.lo: /sddata/DEV/php/php-8.6.0co/ext/curl/curl_file.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/curl/ -I/sddata/DEV/php/php-8.6.0co/ext/curl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/curl/curl_file.c -o ext/curl/curl_file.lo  -MMD -MF ext/curl/curl_file.dep -MT ext/curl/curl_file.lo
-include ext/dom/attr.dep
ext/dom/attr.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/attr.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/attr.c -o ext/dom/attr.lo  -MMD -MF ext/dom/attr.dep -MT ext/dom/attr.lo
-include ext/dom/cdatasection.dep
ext/dom/cdatasection.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/cdatasection.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/cdatasection.c -o ext/dom/cdatasection.lo  -MMD -MF ext/dom/cdatasection.dep -MT ext/dom/cdatasection.lo
-include ext/dom/characterdata.dep
ext/dom/characterdata.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/characterdata.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/characterdata.c -o ext/dom/characterdata.lo  -MMD -MF ext/dom/characterdata.dep -MT ext/dom/characterdata.lo
-include ext/dom/comment.dep
ext/dom/comment.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/comment.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/comment.c -o ext/dom/comment.lo  -MMD -MF ext/dom/comment.dep -MT ext/dom/comment.lo
-include ext/dom/document.dep
ext/dom/document.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/document.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/document.c -o ext/dom/document.lo  -MMD -MF ext/dom/document.dep -MT ext/dom/document.lo
-include ext/dom/documentfragment.dep
ext/dom/documentfragment.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/documentfragment.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/documentfragment.c -o ext/dom/documentfragment.lo  -MMD -MF ext/dom/documentfragment.dep -MT ext/dom/documentfragment.lo
-include ext/dom/documenttype.dep
ext/dom/documenttype.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/documenttype.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/documenttype.c -o ext/dom/documenttype.lo  -MMD -MF ext/dom/documenttype.dep -MT ext/dom/documenttype.lo
-include ext/dom/dom_iterators.dep
ext/dom/dom_iterators.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/dom_iterators.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/dom_iterators.c -o ext/dom/dom_iterators.lo  -MMD -MF ext/dom/dom_iterators.dep -MT ext/dom/dom_iterators.lo
-include ext/dom/domexception.dep
ext/dom/domexception.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/domexception.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/domexception.c -o ext/dom/domexception.lo  -MMD -MF ext/dom/domexception.dep -MT ext/dom/domexception.lo
-include ext/dom/domimplementation.dep
ext/dom/domimplementation.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/domimplementation.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/domimplementation.c -o ext/dom/domimplementation.lo  -MMD -MF ext/dom/domimplementation.dep -MT ext/dom/domimplementation.lo
-include ext/dom/element.dep
ext/dom/element.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/element.c -o ext/dom/element.lo  -MMD -MF ext/dom/element.dep -MT ext/dom/element.lo
-include ext/dom/entity.dep
ext/dom/entity.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/entity.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/entity.c -o ext/dom/entity.lo  -MMD -MF ext/dom/entity.dep -MT ext/dom/entity.lo
-include ext/dom/entityreference.dep
ext/dom/entityreference.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/entityreference.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/entityreference.c -o ext/dom/entityreference.lo  -MMD -MF ext/dom/entityreference.dep -MT ext/dom/entityreference.lo
-include ext/dom/html_collection.dep
ext/dom/html_collection.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/html_collection.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/html_collection.c -o ext/dom/html_collection.lo  -MMD -MF ext/dom/html_collection.dep -MT ext/dom/html_collection.lo
-include ext/dom/html_document.dep
ext/dom/html_document.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/html_document.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/html_document.c -o ext/dom/html_document.lo  -MMD -MF ext/dom/html_document.dep -MT ext/dom/html_document.lo
-include ext/dom/html5_parser.dep
ext/dom/html5_parser.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/html5_parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/html5_parser.c -o ext/dom/html5_parser.lo  -MMD -MF ext/dom/html5_parser.dep -MT ext/dom/html5_parser.lo
-include ext/dom/html5_serializer.dep
ext/dom/html5_serializer.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/html5_serializer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/html5_serializer.c -o ext/dom/html5_serializer.lo  -MMD -MF ext/dom/html5_serializer.dep -MT ext/dom/html5_serializer.lo
-include ext/dom/infra.dep
ext/dom/infra.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/infra.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/infra.c -o ext/dom/infra.lo  -MMD -MF ext/dom/infra.dep -MT ext/dom/infra.lo
-include ext/dom/inner_outer_html_mixin.dep
ext/dom/inner_outer_html_mixin.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/inner_outer_html_mixin.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/inner_outer_html_mixin.c -o ext/dom/inner_outer_html_mixin.lo  -MMD -MF ext/dom/inner_outer_html_mixin.dep -MT ext/dom/inner_outer_html_mixin.lo
-include ext/dom/namednodemap.dep
ext/dom/namednodemap.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/namednodemap.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/namednodemap.c -o ext/dom/namednodemap.lo  -MMD -MF ext/dom/namednodemap.dep -MT ext/dom/namednodemap.lo
-include ext/dom/namespace_compat.dep
ext/dom/namespace_compat.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/namespace_compat.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/namespace_compat.c -o ext/dom/namespace_compat.lo  -MMD -MF ext/dom/namespace_compat.dep -MT ext/dom/namespace_compat.lo
-include ext/dom/node.dep
ext/dom/node.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/node.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/node.c -o ext/dom/node.lo  -MMD -MF ext/dom/node.dep -MT ext/dom/node.lo
-include ext/dom/nodelist.dep
ext/dom/nodelist.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/nodelist.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/nodelist.c -o ext/dom/nodelist.lo  -MMD -MF ext/dom/nodelist.dep -MT ext/dom/nodelist.lo
-include ext/dom/notation.dep
ext/dom/notation.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/notation.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/notation.c -o ext/dom/notation.lo  -MMD -MF ext/dom/notation.dep -MT ext/dom/notation.lo
-include ext/dom/obj_map.dep
ext/dom/obj_map.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/obj_map.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/obj_map.c -o ext/dom/obj_map.lo  -MMD -MF ext/dom/obj_map.dep -MT ext/dom/obj_map.lo
-include ext/dom/parentnode/css_selectors.dep
ext/dom/parentnode/css_selectors.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/parentnode/css_selectors.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/parentnode/css_selectors.c -o ext/dom/parentnode/css_selectors.lo  -MMD -MF ext/dom/parentnode/css_selectors.dep -MT ext/dom/parentnode/css_selectors.lo
-include ext/dom/parentnode/tree.dep
ext/dom/parentnode/tree.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/parentnode/tree.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/parentnode/tree.c -o ext/dom/parentnode/tree.lo  -MMD -MF ext/dom/parentnode/tree.dep -MT ext/dom/parentnode/tree.lo
-include ext/dom/php_dom.dep
ext/dom/php_dom.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/php_dom.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/php_dom.c -o ext/dom/php_dom.lo  -MMD -MF ext/dom/php_dom.dep -MT ext/dom/php_dom.lo
-include ext/dom/private_data.dep
ext/dom/private_data.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/private_data.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/private_data.c -o ext/dom/private_data.lo  -MMD -MF ext/dom/private_data.dep -MT ext/dom/private_data.lo
-include ext/dom/processinginstruction.dep
ext/dom/processinginstruction.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/processinginstruction.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/processinginstruction.c -o ext/dom/processinginstruction.lo  -MMD -MF ext/dom/processinginstruction.dep -MT ext/dom/processinginstruction.lo
-include ext/dom/text.dep
ext/dom/text.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/text.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/text.c -o ext/dom/text.lo  -MMD -MF ext/dom/text.dep -MT ext/dom/text.lo
-include ext/dom/token_list.dep
ext/dom/token_list.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/token_list.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/token_list.c -o ext/dom/token_list.lo  -MMD -MF ext/dom/token_list.dep -MT ext/dom/token_list.lo
-include ext/dom/xml_document.dep
ext/dom/xml_document.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/xml_document.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/xml_document.c -o ext/dom/xml_document.lo  -MMD -MF ext/dom/xml_document.dep -MT ext/dom/xml_document.lo
-include ext/dom/xml_serializer.dep
ext/dom/xml_serializer.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/xml_serializer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/xml_serializer.c -o ext/dom/xml_serializer.lo  -MMD -MF ext/dom/xml_serializer.dep -MT ext/dom/xml_serializer.lo
-include ext/dom/xpath_callbacks.dep
ext/dom/xpath_callbacks.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/xpath_callbacks.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/xpath_callbacks.c -o ext/dom/xpath_callbacks.lo  -MMD -MF ext/dom/xpath_callbacks.dep -MT ext/dom/xpath_callbacks.lo
-include ext/dom/xpath.dep
ext/dom/xpath.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/xpath.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/xpath.c -o ext/dom/xpath.lo  -MMD -MF ext/dom/xpath.dep -MT ext/dom/xpath.lo
-include ext/dom/lexbor/selectors-adapted/selectors.dep
ext/dom/lexbor/selectors-adapted/selectors.lo: /sddata/DEV/php/php-8.6.0co/ext/dom/lexbor/selectors-adapted/selectors.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/dom/ -I/sddata/DEV/php/php-8.6.0co/ext/dom/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/dom/lexbor/selectors-adapted/selectors.c -o ext/dom/lexbor/selectors-adapted/selectors.lo  -MMD -MF ext/dom/lexbor/selectors-adapted/selectors.dep -MT ext/dom/lexbor/selectors-adapted/selectors.lo
-include ext/fileinfo/fileinfo.dep
ext/fileinfo/fileinfo.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/fileinfo.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/fileinfo.c -o ext/fileinfo/fileinfo.lo  -MMD -MF ext/fileinfo/fileinfo.dep -MT ext/fileinfo/fileinfo.lo
-include ext/fileinfo/php_libmagic.dep
ext/fileinfo/php_libmagic.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/php_libmagic.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/php_libmagic.c -o ext/fileinfo/php_libmagic.lo  -MMD -MF ext/fileinfo/php_libmagic.dep -MT ext/fileinfo/php_libmagic.lo
-include ext/fileinfo/libmagic/apprentice.dep
ext/fileinfo/libmagic/apprentice.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/apprentice.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/apprentice.c -o ext/fileinfo/libmagic/apprentice.lo  -MMD -MF ext/fileinfo/libmagic/apprentice.dep -MT ext/fileinfo/libmagic/apprentice.lo
-include ext/fileinfo/libmagic/apptype.dep
ext/fileinfo/libmagic/apptype.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/apptype.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/apptype.c -o ext/fileinfo/libmagic/apptype.lo  -MMD -MF ext/fileinfo/libmagic/apptype.dep -MT ext/fileinfo/libmagic/apptype.lo
-include ext/fileinfo/libmagic/ascmagic.dep
ext/fileinfo/libmagic/ascmagic.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/ascmagic.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/ascmagic.c -o ext/fileinfo/libmagic/ascmagic.lo  -MMD -MF ext/fileinfo/libmagic/ascmagic.dep -MT ext/fileinfo/libmagic/ascmagic.lo
-include ext/fileinfo/libmagic/buffer.dep
ext/fileinfo/libmagic/buffer.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/buffer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/buffer.c -o ext/fileinfo/libmagic/buffer.lo  -MMD -MF ext/fileinfo/libmagic/buffer.dep -MT ext/fileinfo/libmagic/buffer.lo
-include ext/fileinfo/libmagic/cdf_time.dep
ext/fileinfo/libmagic/cdf_time.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/cdf_time.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/cdf_time.c -o ext/fileinfo/libmagic/cdf_time.lo  -MMD -MF ext/fileinfo/libmagic/cdf_time.dep -MT ext/fileinfo/libmagic/cdf_time.lo
-include ext/fileinfo/libmagic/cdf.dep
ext/fileinfo/libmagic/cdf.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/cdf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/cdf.c -o ext/fileinfo/libmagic/cdf.lo  -MMD -MF ext/fileinfo/libmagic/cdf.dep -MT ext/fileinfo/libmagic/cdf.lo
-include ext/fileinfo/libmagic/compress.dep
ext/fileinfo/libmagic/compress.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/compress.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/compress.c -o ext/fileinfo/libmagic/compress.lo  -MMD -MF ext/fileinfo/libmagic/compress.dep -MT ext/fileinfo/libmagic/compress.lo
-include ext/fileinfo/libmagic/der.dep
ext/fileinfo/libmagic/der.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/der.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/der.c -o ext/fileinfo/libmagic/der.lo  -MMD -MF ext/fileinfo/libmagic/der.dep -MT ext/fileinfo/libmagic/der.lo
-include ext/fileinfo/libmagic/encoding.dep
ext/fileinfo/libmagic/encoding.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/encoding.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/encoding.c -o ext/fileinfo/libmagic/encoding.lo  -MMD -MF ext/fileinfo/libmagic/encoding.dep -MT ext/fileinfo/libmagic/encoding.lo
-include ext/fileinfo/libmagic/fsmagic.dep
ext/fileinfo/libmagic/fsmagic.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/fsmagic.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/fsmagic.c -o ext/fileinfo/libmagic/fsmagic.lo  -MMD -MF ext/fileinfo/libmagic/fsmagic.dep -MT ext/fileinfo/libmagic/fsmagic.lo
-include ext/fileinfo/libmagic/funcs.dep
ext/fileinfo/libmagic/funcs.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/funcs.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/funcs.c -o ext/fileinfo/libmagic/funcs.lo  -MMD -MF ext/fileinfo/libmagic/funcs.dep -MT ext/fileinfo/libmagic/funcs.lo
-include ext/fileinfo/libmagic/is_csv.dep
ext/fileinfo/libmagic/is_csv.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/is_csv.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/is_csv.c -o ext/fileinfo/libmagic/is_csv.lo  -MMD -MF ext/fileinfo/libmagic/is_csv.dep -MT ext/fileinfo/libmagic/is_csv.lo
-include ext/fileinfo/libmagic/is_json.dep
ext/fileinfo/libmagic/is_json.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/is_json.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/is_json.c -o ext/fileinfo/libmagic/is_json.lo  -MMD -MF ext/fileinfo/libmagic/is_json.dep -MT ext/fileinfo/libmagic/is_json.lo
-include ext/fileinfo/libmagic/is_simh.dep
ext/fileinfo/libmagic/is_simh.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/is_simh.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/is_simh.c -o ext/fileinfo/libmagic/is_simh.lo  -MMD -MF ext/fileinfo/libmagic/is_simh.dep -MT ext/fileinfo/libmagic/is_simh.lo
-include ext/fileinfo/libmagic/is_tar.dep
ext/fileinfo/libmagic/is_tar.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/is_tar.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/is_tar.c -o ext/fileinfo/libmagic/is_tar.lo  -MMD -MF ext/fileinfo/libmagic/is_tar.dep -MT ext/fileinfo/libmagic/is_tar.lo
-include ext/fileinfo/libmagic/magic.dep
ext/fileinfo/libmagic/magic.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/magic.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/magic.c -o ext/fileinfo/libmagic/magic.lo  -MMD -MF ext/fileinfo/libmagic/magic.dep -MT ext/fileinfo/libmagic/magic.lo
-include ext/fileinfo/libmagic/print.dep
ext/fileinfo/libmagic/print.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/print.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/print.c -o ext/fileinfo/libmagic/print.lo  -MMD -MF ext/fileinfo/libmagic/print.dep -MT ext/fileinfo/libmagic/print.lo
-include ext/fileinfo/libmagic/readcdf.dep
ext/fileinfo/libmagic/readcdf.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/readcdf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/readcdf.c -o ext/fileinfo/libmagic/readcdf.lo  -MMD -MF ext/fileinfo/libmagic/readcdf.dep -MT ext/fileinfo/libmagic/readcdf.lo
-include ext/fileinfo/libmagic/softmagic.dep
ext/fileinfo/libmagic/softmagic.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/softmagic.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/softmagic.c -o ext/fileinfo/libmagic/softmagic.lo  -MMD -MF ext/fileinfo/libmagic/softmagic.dep -MT ext/fileinfo/libmagic/softmagic.lo
-include ext/fileinfo/libmagic/swap.dep
ext/fileinfo/libmagic/swap.lo: /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/swap.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/fileinfo/ -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -I/sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/fileinfo/libmagic/swap.c -o ext/fileinfo/libmagic/swap.lo  -MMD -MF ext/fileinfo/libmagic/swap.dep -MT ext/fileinfo/libmagic/swap.lo
-include ext/filter/filter.dep
ext/filter/filter.lo: /sddata/DEV/php/php-8.6.0co/ext/filter/filter.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/filter/ -I/sddata/DEV/php/php-8.6.0co/ext/filter/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/filter/filter.c -o ext/filter/filter.lo  -MMD -MF ext/filter/filter.dep -MT ext/filter/filter.lo
-include ext/filter/sanitizing_filters.dep
ext/filter/sanitizing_filters.lo: /sddata/DEV/php/php-8.6.0co/ext/filter/sanitizing_filters.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/filter/ -I/sddata/DEV/php/php-8.6.0co/ext/filter/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/filter/sanitizing_filters.c -o ext/filter/sanitizing_filters.lo  -MMD -MF ext/filter/sanitizing_filters.dep -MT ext/filter/sanitizing_filters.lo
-include ext/filter/logical_filters.dep
ext/filter/logical_filters.lo: /sddata/DEV/php/php-8.6.0co/ext/filter/logical_filters.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/filter/ -I/sddata/DEV/php/php-8.6.0co/ext/filter/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/filter/logical_filters.c -o ext/filter/logical_filters.lo  -MMD -MF ext/filter/logical_filters.dep -MT ext/filter/logical_filters.lo
-include ext/filter/callback_filter.dep
ext/filter/callback_filter.lo: /sddata/DEV/php/php-8.6.0co/ext/filter/callback_filter.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/filter/ -I/sddata/DEV/php/php-8.6.0co/ext/filter/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/filter/callback_filter.c -o ext/filter/callback_filter.lo  -MMD -MF ext/filter/callback_filter.dep -MT ext/filter/callback_filter.lo
-include ext/ftp/php_ftp.dep
ext/ftp/php_ftp.lo: /sddata/DEV/php/php-8.6.0co/ext/ftp/php_ftp.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/ftp/ -I/sddata/DEV/php/php-8.6.0co/ext/ftp/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/ftp/php_ftp.c -o ext/ftp/php_ftp.lo  -MMD -MF ext/ftp/php_ftp.dep -MT ext/ftp/php_ftp.lo
-include ext/ftp/ftp.dep
ext/ftp/ftp.lo: /sddata/DEV/php/php-8.6.0co/ext/ftp/ftp.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/ftp/ -I/sddata/DEV/php/php-8.6.0co/ext/ftp/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/ftp/ftp.c -o ext/ftp/ftp.lo  -MMD -MF ext/ftp/ftp.dep -MT ext/ftp/ftp.lo
-include ext/hash/sha3/generic64lc/KeccakP-1600-opt64.dep
ext/hash/sha3/generic64lc/KeccakP-1600-opt64.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc/KeccakP-1600-opt64.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc/KeccakP-1600-opt64.c -o ext/hash/sha3/generic64lc/KeccakP-1600-opt64.lo  -MMD -MF ext/hash/sha3/generic64lc/KeccakP-1600-opt64.dep -MT ext/hash/sha3/generic64lc/KeccakP-1600-opt64.lo
-include ext/hash/sha3/generic64lc/KeccakHash.dep
ext/hash/sha3/generic64lc/KeccakHash.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc/KeccakHash.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc/KeccakHash.c -o ext/hash/sha3/generic64lc/KeccakHash.lo  -MMD -MF ext/hash/sha3/generic64lc/KeccakHash.dep -MT ext/hash/sha3/generic64lc/KeccakHash.lo
-include ext/hash/sha3/generic64lc/KeccakSponge.dep
ext/hash/sha3/generic64lc/KeccakSponge.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc/KeccakSponge.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc/KeccakSponge.c -o ext/hash/sha3/generic64lc/KeccakSponge.lo  -MMD -MF ext/hash/sha3/generic64lc/KeccakSponge.dep -MT ext/hash/sha3/generic64lc/KeccakSponge.lo
-include ext/hash/hash_adler32.dep
ext/hash/hash_adler32.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_adler32.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_adler32.c -o ext/hash/hash_adler32.lo  -MMD -MF ext/hash/hash_adler32.dep -MT ext/hash/hash_adler32.lo
-include ext/hash/hash_crc32.dep
ext/hash/hash_crc32.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_crc32.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_crc32.c -o ext/hash/hash_crc32.lo  -MMD -MF ext/hash/hash_crc32.dep -MT ext/hash/hash_crc32.lo
-include ext/hash/hash_fnv.dep
ext/hash/hash_fnv.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_fnv.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_fnv.c -o ext/hash/hash_fnv.lo  -MMD -MF ext/hash/hash_fnv.dep -MT ext/hash/hash_fnv.lo
-include ext/hash/hash_gost.dep
ext/hash/hash_gost.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_gost.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_gost.c -o ext/hash/hash_gost.lo  -MMD -MF ext/hash/hash_gost.dep -MT ext/hash/hash_gost.lo
-include ext/hash/hash_haval.dep
ext/hash/hash_haval.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_haval.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_haval.c -o ext/hash/hash_haval.lo  -MMD -MF ext/hash/hash_haval.dep -MT ext/hash/hash_haval.lo
-include ext/hash/hash_joaat.dep
ext/hash/hash_joaat.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_joaat.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_joaat.c -o ext/hash/hash_joaat.lo  -MMD -MF ext/hash/hash_joaat.dep -MT ext/hash/hash_joaat.lo
-include ext/hash/hash_md.dep
ext/hash/hash_md.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_md.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_md.c -o ext/hash/hash_md.lo  -MMD -MF ext/hash/hash_md.dep -MT ext/hash/hash_md.lo
-include ext/hash/hash_murmur.dep
ext/hash/hash_murmur.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_murmur.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_murmur.c -o ext/hash/hash_murmur.lo  -MMD -MF ext/hash/hash_murmur.dep -MT ext/hash/hash_murmur.lo
-include ext/hash/hash_ripemd.dep
ext/hash/hash_ripemd.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_ripemd.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_ripemd.c -o ext/hash/hash_ripemd.lo  -MMD -MF ext/hash/hash_ripemd.dep -MT ext/hash/hash_ripemd.lo
-include ext/hash/hash_sha_ni.dep
ext/hash/hash_sha_ni.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_sha_ni.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_sha_ni.c -o ext/hash/hash_sha_ni.lo  -MMD -MF ext/hash/hash_sha_ni.dep -MT ext/hash/hash_sha_ni.lo
-include ext/hash/hash_sha_sse2.dep
ext/hash/hash_sha_sse2.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_sha_sse2.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_sha_sse2.c -o ext/hash/hash_sha_sse2.lo  -MMD -MF ext/hash/hash_sha_sse2.dep -MT ext/hash/hash_sha_sse2.lo
-include ext/hash/hash_sha.dep
ext/hash/hash_sha.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_sha.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_sha.c -o ext/hash/hash_sha.lo  -MMD -MF ext/hash/hash_sha.dep -MT ext/hash/hash_sha.lo
-include ext/hash/hash_sha3.dep
ext/hash/hash_sha3.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_sha3.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_sha3.c -o ext/hash/hash_sha3.lo  -MMD -MF ext/hash/hash_sha3.dep -MT ext/hash/hash_sha3.lo
-include ext/hash/hash_snefru.dep
ext/hash/hash_snefru.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_snefru.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_snefru.c -o ext/hash/hash_snefru.lo  -MMD -MF ext/hash/hash_snefru.dep -MT ext/hash/hash_snefru.lo
-include ext/hash/hash_tiger.dep
ext/hash/hash_tiger.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_tiger.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_tiger.c -o ext/hash/hash_tiger.lo  -MMD -MF ext/hash/hash_tiger.dep -MT ext/hash/hash_tiger.lo
-include ext/hash/hash_whirlpool.dep
ext/hash/hash_whirlpool.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_whirlpool.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_whirlpool.c -o ext/hash/hash_whirlpool.lo  -MMD -MF ext/hash/hash_whirlpool.dep -MT ext/hash/hash_whirlpool.lo
-include ext/hash/hash_xxhash.dep
ext/hash/hash_xxhash.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash_xxhash.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash_xxhash.c -o ext/hash/hash_xxhash.lo  -MMD -MF ext/hash/hash_xxhash.dep -MT ext/hash/hash_xxhash.lo
-include ext/hash/hash.dep
ext/hash/hash.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/hash.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/hash.c -o ext/hash/hash.lo  -MMD -MF ext/hash/hash.dep -MT ext/hash/hash.lo
-include ext/hash/murmur/PMurHash.dep
ext/hash/murmur/PMurHash.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/murmur/PMurHash.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/murmur/PMurHash.c -o ext/hash/murmur/PMurHash.lo  -MMD -MF ext/hash/murmur/PMurHash.dep -MT ext/hash/murmur/PMurHash.lo
-include ext/hash/murmur/PMurHash128.dep
ext/hash/murmur/PMurHash128.lo: /sddata/DEV/php/php-8.6.0co/ext/hash/murmur/PMurHash128.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/hash/ -I/sddata/DEV/php/php-8.6.0co/ext/hash/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -I/sddata/DEV/php/php-8.6.0co/ext/hash/sha3/generic64lc -DKeccakP200_excluded -DKeccakP400_excluded -DKeccakP800_excluded -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/hash/murmur/PMurHash128.c -o ext/hash/murmur/PMurHash128.lo  -MMD -MF ext/hash/murmur/PMurHash128.dep -MT ext/hash/murmur/PMurHash128.lo
-include ext/iconv/iconv.dep
ext/iconv/iconv.lo: /sddata/DEV/php/php-8.6.0co/ext/iconv/iconv.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/iconv/ -I/sddata/DEV/php/php-8.6.0co/ext/iconv/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DICONV_CONST= -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/iconv/iconv.c -o ext/iconv/iconv.lo  -MMD -MF ext/iconv/iconv.dep -MT ext/iconv/iconv.lo
-include ext/json/json_encoder.dep
ext/json/json_encoder.lo: /sddata/DEV/php/php-8.6.0co/ext/json/json_encoder.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/json/ -I/sddata/DEV/php/php-8.6.0co/ext/json/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/json/json_encoder.c -o ext/json/json_encoder.lo  -MMD -MF ext/json/json_encoder.dep -MT ext/json/json_encoder.lo
-include ext/json/json_parser.dep
ext/json/json_parser.lo: /sddata/DEV/php/php-8.6.0co/ext/json/json_parser.tab.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/json/ -I/sddata/DEV/php/php-8.6.0co/ext/json/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/json/json_parser.tab.c -o ext/json/json_parser.lo  -MMD -MF ext/json/json_parser.dep -MT ext/json/json_parser.lo
-include ext/json/json_scanner.dep
ext/json/json_scanner.lo: /sddata/DEV/php/php-8.6.0co/ext/json/json_scanner.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/json/ -I/sddata/DEV/php/php-8.6.0co/ext/json/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/json/json_scanner.c -o ext/json/json_scanner.lo  -MMD -MF ext/json/json_scanner.dep -MT ext/json/json_scanner.lo
-include ext/json/json.dep
ext/json/json.lo: /sddata/DEV/php/php-8.6.0co/ext/json/json.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/json/ -I/sddata/DEV/php/php-8.6.0co/ext/json/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/json/json.c -o ext/json/json.lo  -MMD -MF ext/json/json.dep -MT ext/json/json.lo
-include ext/lexbor/php_lexbor.dep
ext/lexbor/php_lexbor.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/php_lexbor.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/php_lexbor.c -o ext/lexbor/php_lexbor.lo  -MMD -MF ext/lexbor/php_lexbor.dep -MT ext/lexbor/php_lexbor.lo
-include ext/lexbor/lexbor/core/array_obj.dep
ext/lexbor/lexbor/core/array_obj.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/array_obj.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/array_obj.c -o ext/lexbor/lexbor/core/array_obj.lo  -MMD -MF ext/lexbor/lexbor/core/array_obj.dep -MT ext/lexbor/lexbor/core/array_obj.lo
-include ext/lexbor/lexbor/core/array.dep
ext/lexbor/lexbor/core/array.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/array.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/array.c -o ext/lexbor/lexbor/core/array.lo  -MMD -MF ext/lexbor/lexbor/core/array.dep -MT ext/lexbor/lexbor/core/array.lo
-include ext/lexbor/lexbor/core/avl.dep
ext/lexbor/lexbor/core/avl.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/avl.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/avl.c -o ext/lexbor/lexbor/core/avl.lo  -MMD -MF ext/lexbor/lexbor/core/avl.dep -MT ext/lexbor/lexbor/core/avl.lo
-include ext/lexbor/lexbor/core/bst.dep
ext/lexbor/lexbor/core/bst.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/bst.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/bst.c -o ext/lexbor/lexbor/core/bst.lo  -MMD -MF ext/lexbor/lexbor/core/bst.dep -MT ext/lexbor/lexbor/core/bst.lo
-include ext/lexbor/lexbor/core/conv.dep
ext/lexbor/lexbor/core/conv.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/conv.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/conv.c -o ext/lexbor/lexbor/core/conv.lo  -MMD -MF ext/lexbor/lexbor/core/conv.dep -MT ext/lexbor/lexbor/core/conv.lo
-include ext/lexbor/lexbor/core/diyfp.dep
ext/lexbor/lexbor/core/diyfp.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/diyfp.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/diyfp.c -o ext/lexbor/lexbor/core/diyfp.lo  -MMD -MF ext/lexbor/lexbor/core/diyfp.dep -MT ext/lexbor/lexbor/core/diyfp.lo
-include ext/lexbor/lexbor/core/dobject.dep
ext/lexbor/lexbor/core/dobject.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/dobject.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/dobject.c -o ext/lexbor/lexbor/core/dobject.lo  -MMD -MF ext/lexbor/lexbor/core/dobject.dep -MT ext/lexbor/lexbor/core/dobject.lo
-include ext/lexbor/lexbor/core/dtoa.dep
ext/lexbor/lexbor/core/dtoa.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/dtoa.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/dtoa.c -o ext/lexbor/lexbor/core/dtoa.lo  -MMD -MF ext/lexbor/lexbor/core/dtoa.dep -MT ext/lexbor/lexbor/core/dtoa.lo
-include ext/lexbor/lexbor/core/hash.dep
ext/lexbor/lexbor/core/hash.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/hash.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/hash.c -o ext/lexbor/lexbor/core/hash.lo  -MMD -MF ext/lexbor/lexbor/core/hash.dep -MT ext/lexbor/lexbor/core/hash.lo
-include ext/lexbor/lexbor/core/mem.dep
ext/lexbor/lexbor/core/mem.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/mem.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/mem.c -o ext/lexbor/lexbor/core/mem.lo  -MMD -MF ext/lexbor/lexbor/core/mem.dep -MT ext/lexbor/lexbor/core/mem.lo
-include ext/lexbor/lexbor/core/mraw.dep
ext/lexbor/lexbor/core/mraw.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/mraw.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/mraw.c -o ext/lexbor/lexbor/core/mraw.lo  -MMD -MF ext/lexbor/lexbor/core/mraw.dep -MT ext/lexbor/lexbor/core/mraw.lo
-include ext/lexbor/lexbor/core/plog.dep
ext/lexbor/lexbor/core/plog.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/plog.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/plog.c -o ext/lexbor/lexbor/core/plog.lo  -MMD -MF ext/lexbor/lexbor/core/plog.dep -MT ext/lexbor/lexbor/core/plog.lo
-include ext/lexbor/lexbor/core/print.dep
ext/lexbor/lexbor/core/print.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/print.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/print.c -o ext/lexbor/lexbor/core/print.lo  -MMD -MF ext/lexbor/lexbor/core/print.dep -MT ext/lexbor/lexbor/core/print.lo
-include ext/lexbor/lexbor/core/serialize.dep
ext/lexbor/lexbor/core/serialize.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/serialize.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/serialize.c -o ext/lexbor/lexbor/core/serialize.lo  -MMD -MF ext/lexbor/lexbor/core/serialize.dep -MT ext/lexbor/lexbor/core/serialize.lo
-include ext/lexbor/lexbor/core/shs.dep
ext/lexbor/lexbor/core/shs.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/shs.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/shs.c -o ext/lexbor/lexbor/core/shs.lo  -MMD -MF ext/lexbor/lexbor/core/shs.dep -MT ext/lexbor/lexbor/core/shs.lo
-include ext/lexbor/lexbor/core/str.dep
ext/lexbor/lexbor/core/str.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/str.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/str.c -o ext/lexbor/lexbor/core/str.lo  -MMD -MF ext/lexbor/lexbor/core/str.dep -MT ext/lexbor/lexbor/core/str.lo
-include ext/lexbor/lexbor/core/strtod.dep
ext/lexbor/lexbor/core/strtod.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/strtod.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/core/strtod.c -o ext/lexbor/lexbor/core/strtod.lo  -MMD -MF ext/lexbor/lexbor/core/strtod.dep -MT ext/lexbor/lexbor/core/strtod.lo
-include ext/lexbor/lexbor/css/at_rule.dep
ext/lexbor/lexbor/css/at_rule.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/at_rule.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/at_rule.c -o ext/lexbor/lexbor/css/at_rule.lo  -MMD -MF ext/lexbor/lexbor/css/at_rule.dep -MT ext/lexbor/lexbor/css/at_rule.lo
-include ext/lexbor/lexbor/css/at_rule/state.dep
ext/lexbor/lexbor/css/at_rule/state.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/at_rule/state.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/at_rule/state.c -o ext/lexbor/lexbor/css/at_rule/state.lo  -MMD -MF ext/lexbor/lexbor/css/at_rule/state.dep -MT ext/lexbor/lexbor/css/at_rule/state.lo
-include ext/lexbor/lexbor/css/blank.dep
ext/lexbor/lexbor/css/blank.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/blank.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/blank.c -o ext/lexbor/lexbor/css/blank.lo  -MMD -MF ext/lexbor/lexbor/css/blank.dep -MT ext/lexbor/lexbor/css/blank.lo
-include ext/lexbor/lexbor/css/css.dep
ext/lexbor/lexbor/css/css.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/css.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/css.c -o ext/lexbor/lexbor/css/css.lo  -MMD -MF ext/lexbor/lexbor/css/css.dep -MT ext/lexbor/lexbor/css/css.lo
-include ext/lexbor/lexbor/css/declaration.dep
ext/lexbor/lexbor/css/declaration.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/declaration.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/declaration.c -o ext/lexbor/lexbor/css/declaration.lo  -MMD -MF ext/lexbor/lexbor/css/declaration.dep -MT ext/lexbor/lexbor/css/declaration.lo
-include ext/lexbor/lexbor/css/log.dep
ext/lexbor/lexbor/css/log.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/log.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/log.c -o ext/lexbor/lexbor/css/log.lo  -MMD -MF ext/lexbor/lexbor/css/log.dep -MT ext/lexbor/lexbor/css/log.lo
-include ext/lexbor/lexbor/css/parser.dep
ext/lexbor/lexbor/css/parser.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/parser.c -o ext/lexbor/lexbor/css/parser.lo  -MMD -MF ext/lexbor/lexbor/css/parser.dep -MT ext/lexbor/lexbor/css/parser.lo
-include ext/lexbor/lexbor/css/property.dep
ext/lexbor/lexbor/css/property.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/property.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/property.c -o ext/lexbor/lexbor/css/property.lo  -MMD -MF ext/lexbor/lexbor/css/property.dep -MT ext/lexbor/lexbor/css/property.lo
-include ext/lexbor/lexbor/css/property/state.dep
ext/lexbor/lexbor/css/property/state.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/property/state.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/property/state.c -o ext/lexbor/lexbor/css/property/state.lo  -MMD -MF ext/lexbor/lexbor/css/property/state.dep -MT ext/lexbor/lexbor/css/property/state.lo
-include ext/lexbor/lexbor/css/rule.dep
ext/lexbor/lexbor/css/rule.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/rule.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/rule.c -o ext/lexbor/lexbor/css/rule.lo  -MMD -MF ext/lexbor/lexbor/css/rule.dep -MT ext/lexbor/lexbor/css/rule.lo
-include ext/lexbor/lexbor/css/selectors/pseudo_state.dep
ext/lexbor/lexbor/css/selectors/pseudo_state.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/pseudo_state.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/pseudo_state.c -o ext/lexbor/lexbor/css/selectors/pseudo_state.lo  -MMD -MF ext/lexbor/lexbor/css/selectors/pseudo_state.dep -MT ext/lexbor/lexbor/css/selectors/pseudo_state.lo
-include ext/lexbor/lexbor/css/selectors/pseudo.dep
ext/lexbor/lexbor/css/selectors/pseudo.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/pseudo.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/pseudo.c -o ext/lexbor/lexbor/css/selectors/pseudo.lo  -MMD -MF ext/lexbor/lexbor/css/selectors/pseudo.dep -MT ext/lexbor/lexbor/css/selectors/pseudo.lo
-include ext/lexbor/lexbor/css/selectors/selector.dep
ext/lexbor/lexbor/css/selectors/selector.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/selector.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/selector.c -o ext/lexbor/lexbor/css/selectors/selector.lo  -MMD -MF ext/lexbor/lexbor/css/selectors/selector.dep -MT ext/lexbor/lexbor/css/selectors/selector.lo
-include ext/lexbor/lexbor/css/selectors/selectors.dep
ext/lexbor/lexbor/css/selectors/selectors.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/selectors.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/selectors.c -o ext/lexbor/lexbor/css/selectors/selectors.lo  -MMD -MF ext/lexbor/lexbor/css/selectors/selectors.dep -MT ext/lexbor/lexbor/css/selectors/selectors.lo
-include ext/lexbor/lexbor/css/selectors/state.dep
ext/lexbor/lexbor/css/selectors/state.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/state.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/selectors/state.c -o ext/lexbor/lexbor/css/selectors/state.lo  -MMD -MF ext/lexbor/lexbor/css/selectors/state.dep -MT ext/lexbor/lexbor/css/selectors/state.lo
-include ext/lexbor/lexbor/css/state.dep
ext/lexbor/lexbor/css/state.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/state.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/state.c -o ext/lexbor/lexbor/css/state.lo  -MMD -MF ext/lexbor/lexbor/css/state.dep -MT ext/lexbor/lexbor/css/state.lo
-include ext/lexbor/lexbor/css/stylesheet.dep
ext/lexbor/lexbor/css/stylesheet.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/stylesheet.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/stylesheet.c -o ext/lexbor/lexbor/css/stylesheet.lo  -MMD -MF ext/lexbor/lexbor/css/stylesheet.dep -MT ext/lexbor/lexbor/css/stylesheet.lo
-include ext/lexbor/lexbor/css/syntax/anb.dep
ext/lexbor/lexbor/css/syntax/anb.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/anb.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/anb.c -o ext/lexbor/lexbor/css/syntax/anb.lo  -MMD -MF ext/lexbor/lexbor/css/syntax/anb.dep -MT ext/lexbor/lexbor/css/syntax/anb.lo
-include ext/lexbor/lexbor/css/syntax/parser.dep
ext/lexbor/lexbor/css/syntax/parser.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/parser.c -o ext/lexbor/lexbor/css/syntax/parser.lo  -MMD -MF ext/lexbor/lexbor/css/syntax/parser.dep -MT ext/lexbor/lexbor/css/syntax/parser.lo
-include ext/lexbor/lexbor/css/syntax/state.dep
ext/lexbor/lexbor/css/syntax/state.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/state.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/state.c -o ext/lexbor/lexbor/css/syntax/state.lo  -MMD -MF ext/lexbor/lexbor/css/syntax/state.dep -MT ext/lexbor/lexbor/css/syntax/state.lo
-include ext/lexbor/lexbor/css/syntax/syntax.dep
ext/lexbor/lexbor/css/syntax/syntax.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/syntax.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/syntax.c -o ext/lexbor/lexbor/css/syntax/syntax.lo  -MMD -MF ext/lexbor/lexbor/css/syntax/syntax.dep -MT ext/lexbor/lexbor/css/syntax/syntax.lo
-include ext/lexbor/lexbor/css/syntax/token.dep
ext/lexbor/lexbor/css/syntax/token.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/token.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/token.c -o ext/lexbor/lexbor/css/syntax/token.lo  -MMD -MF ext/lexbor/lexbor/css/syntax/token.dep -MT ext/lexbor/lexbor/css/syntax/token.lo
-include ext/lexbor/lexbor/css/syntax/tokenizer.dep
ext/lexbor/lexbor/css/syntax/tokenizer.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/tokenizer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/tokenizer.c -o ext/lexbor/lexbor/css/syntax/tokenizer.lo  -MMD -MF ext/lexbor/lexbor/css/syntax/tokenizer.dep -MT ext/lexbor/lexbor/css/syntax/tokenizer.lo
-include ext/lexbor/lexbor/css/syntax/tokenizer/error.dep
ext/lexbor/lexbor/css/syntax/tokenizer/error.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/tokenizer/error.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/syntax/tokenizer/error.c -o ext/lexbor/lexbor/css/syntax/tokenizer/error.lo  -MMD -MF ext/lexbor/lexbor/css/syntax/tokenizer/error.dep -MT ext/lexbor/lexbor/css/syntax/tokenizer/error.lo
-include ext/lexbor/lexbor/css/unit.dep
ext/lexbor/lexbor/css/unit.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/unit.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/unit.c -o ext/lexbor/lexbor/css/unit.lo  -MMD -MF ext/lexbor/lexbor/css/unit.dep -MT ext/lexbor/lexbor/css/unit.lo
-include ext/lexbor/lexbor/css/value.dep
ext/lexbor/lexbor/css/value.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/value.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/css/value.c -o ext/lexbor/lexbor/css/value.lo  -MMD -MF ext/lexbor/lexbor/css/value.dep -MT ext/lexbor/lexbor/css/value.lo
-include ext/lexbor/lexbor/dom/interface.dep
ext/lexbor/lexbor/dom/interface.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interface.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interface.c -o ext/lexbor/lexbor/dom/interface.lo  -MMD -MF ext/lexbor/lexbor/dom/interface.dep -MT ext/lexbor/lexbor/dom/interface.lo
-include ext/lexbor/lexbor/dom/interfaces/attr.dep
ext/lexbor/lexbor/dom/interfaces/attr.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/attr.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/attr.c -o ext/lexbor/lexbor/dom/interfaces/attr.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/attr.dep -MT ext/lexbor/lexbor/dom/interfaces/attr.lo
-include ext/lexbor/lexbor/dom/interfaces/cdata_section.dep
ext/lexbor/lexbor/dom/interfaces/cdata_section.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/cdata_section.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/cdata_section.c -o ext/lexbor/lexbor/dom/interfaces/cdata_section.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/cdata_section.dep -MT ext/lexbor/lexbor/dom/interfaces/cdata_section.lo
-include ext/lexbor/lexbor/dom/interfaces/character_data.dep
ext/lexbor/lexbor/dom/interfaces/character_data.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/character_data.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/character_data.c -o ext/lexbor/lexbor/dom/interfaces/character_data.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/character_data.dep -MT ext/lexbor/lexbor/dom/interfaces/character_data.lo
-include ext/lexbor/lexbor/dom/interfaces/comment.dep
ext/lexbor/lexbor/dom/interfaces/comment.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/comment.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/comment.c -o ext/lexbor/lexbor/dom/interfaces/comment.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/comment.dep -MT ext/lexbor/lexbor/dom/interfaces/comment.lo
-include ext/lexbor/lexbor/dom/interfaces/document_fragment.dep
ext/lexbor/lexbor/dom/interfaces/document_fragment.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/document_fragment.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/document_fragment.c -o ext/lexbor/lexbor/dom/interfaces/document_fragment.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/document_fragment.dep -MT ext/lexbor/lexbor/dom/interfaces/document_fragment.lo
-include ext/lexbor/lexbor/dom/interfaces/document_type.dep
ext/lexbor/lexbor/dom/interfaces/document_type.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/document_type.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/document_type.c -o ext/lexbor/lexbor/dom/interfaces/document_type.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/document_type.dep -MT ext/lexbor/lexbor/dom/interfaces/document_type.lo
-include ext/lexbor/lexbor/dom/interfaces/document.dep
ext/lexbor/lexbor/dom/interfaces/document.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/document.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/document.c -o ext/lexbor/lexbor/dom/interfaces/document.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/document.dep -MT ext/lexbor/lexbor/dom/interfaces/document.lo
-include ext/lexbor/lexbor/dom/interfaces/element.dep
ext/lexbor/lexbor/dom/interfaces/element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/element.c -o ext/lexbor/lexbor/dom/interfaces/element.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/element.dep -MT ext/lexbor/lexbor/dom/interfaces/element.lo
-include ext/lexbor/lexbor/dom/interfaces/node.dep
ext/lexbor/lexbor/dom/interfaces/node.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/node.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/node.c -o ext/lexbor/lexbor/dom/interfaces/node.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/node.dep -MT ext/lexbor/lexbor/dom/interfaces/node.lo
-include ext/lexbor/lexbor/dom/interfaces/processing_instruction.dep
ext/lexbor/lexbor/dom/interfaces/processing_instruction.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/processing_instruction.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/processing_instruction.c -o ext/lexbor/lexbor/dom/interfaces/processing_instruction.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/processing_instruction.dep -MT ext/lexbor/lexbor/dom/interfaces/processing_instruction.lo
-include ext/lexbor/lexbor/dom/interfaces/shadow_root.dep
ext/lexbor/lexbor/dom/interfaces/shadow_root.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/shadow_root.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/shadow_root.c -o ext/lexbor/lexbor/dom/interfaces/shadow_root.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/shadow_root.dep -MT ext/lexbor/lexbor/dom/interfaces/shadow_root.lo
-include ext/lexbor/lexbor/dom/interfaces/text.dep
ext/lexbor/lexbor/dom/interfaces/text.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/text.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/dom/interfaces/text.c -o ext/lexbor/lexbor/dom/interfaces/text.lo  -MMD -MF ext/lexbor/lexbor/dom/interfaces/text.dep -MT ext/lexbor/lexbor/dom/interfaces/text.lo
-include ext/lexbor/lexbor/encoding/decode.dep
ext/lexbor/lexbor/encoding/decode.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/decode.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/decode.c -o ext/lexbor/lexbor/encoding/decode.lo  -MMD -MF ext/lexbor/lexbor/encoding/decode.dep -MT ext/lexbor/lexbor/encoding/decode.lo
-include ext/lexbor/lexbor/encoding/encode.dep
ext/lexbor/lexbor/encoding/encode.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/encode.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/encode.c -o ext/lexbor/lexbor/encoding/encode.lo  -MMD -MF ext/lexbor/lexbor/encoding/encode.dep -MT ext/lexbor/lexbor/encoding/encode.lo
-include ext/lexbor/lexbor/encoding/encoding.dep
ext/lexbor/lexbor/encoding/encoding.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/encoding.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/encoding.c -o ext/lexbor/lexbor/encoding/encoding.lo  -MMD -MF ext/lexbor/lexbor/encoding/encoding.dep -MT ext/lexbor/lexbor/encoding/encoding.lo
-include ext/lexbor/lexbor/encoding/multi.dep
ext/lexbor/lexbor/encoding/multi.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/multi.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/multi.c -o ext/lexbor/lexbor/encoding/multi.lo  -MMD -MF ext/lexbor/lexbor/encoding/multi.dep -MT ext/lexbor/lexbor/encoding/multi.lo
-include ext/lexbor/lexbor/encoding/range.dep
ext/lexbor/lexbor/encoding/range.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/range.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/range.c -o ext/lexbor/lexbor/encoding/range.lo  -MMD -MF ext/lexbor/lexbor/encoding/range.dep -MT ext/lexbor/lexbor/encoding/range.lo
-include ext/lexbor/lexbor/encoding/res.dep
ext/lexbor/lexbor/encoding/res.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/res.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/res.c -o ext/lexbor/lexbor/encoding/res.lo  -MMD -MF ext/lexbor/lexbor/encoding/res.dep -MT ext/lexbor/lexbor/encoding/res.lo
-include ext/lexbor/lexbor/encoding/single.dep
ext/lexbor/lexbor/encoding/single.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/single.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/encoding/single.c -o ext/lexbor/lexbor/encoding/single.lo  -MMD -MF ext/lexbor/lexbor/encoding/single.dep -MT ext/lexbor/lexbor/encoding/single.lo
-include ext/lexbor/lexbor/html/encoding.dep
ext/lexbor/lexbor/html/encoding.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/encoding.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/encoding.c -o ext/lexbor/lexbor/html/encoding.lo  -MMD -MF ext/lexbor/lexbor/html/encoding.dep -MT ext/lexbor/lexbor/html/encoding.lo
-include ext/lexbor/lexbor/html/interface.dep
ext/lexbor/lexbor/html/interface.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interface.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interface.c -o ext/lexbor/lexbor/html/interface.lo  -MMD -MF ext/lexbor/lexbor/html/interface.dep -MT ext/lexbor/lexbor/html/interface.lo
-include ext/lexbor/lexbor/html/interfaces/anchor_element.dep
ext/lexbor/lexbor/html/interfaces/anchor_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/anchor_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/anchor_element.c -o ext/lexbor/lexbor/html/interfaces/anchor_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/anchor_element.dep -MT ext/lexbor/lexbor/html/interfaces/anchor_element.lo
-include ext/lexbor/lexbor/html/interfaces/area_element.dep
ext/lexbor/lexbor/html/interfaces/area_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/area_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/area_element.c -o ext/lexbor/lexbor/html/interfaces/area_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/area_element.dep -MT ext/lexbor/lexbor/html/interfaces/area_element.lo
-include ext/lexbor/lexbor/html/interfaces/audio_element.dep
ext/lexbor/lexbor/html/interfaces/audio_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/audio_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/audio_element.c -o ext/lexbor/lexbor/html/interfaces/audio_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/audio_element.dep -MT ext/lexbor/lexbor/html/interfaces/audio_element.lo
-include ext/lexbor/lexbor/html/interfaces/base_element.dep
ext/lexbor/lexbor/html/interfaces/base_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/base_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/base_element.c -o ext/lexbor/lexbor/html/interfaces/base_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/base_element.dep -MT ext/lexbor/lexbor/html/interfaces/base_element.lo
-include ext/lexbor/lexbor/html/interfaces/body_element.dep
ext/lexbor/lexbor/html/interfaces/body_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/body_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/body_element.c -o ext/lexbor/lexbor/html/interfaces/body_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/body_element.dep -MT ext/lexbor/lexbor/html/interfaces/body_element.lo
-include ext/lexbor/lexbor/html/interfaces/br_element.dep
ext/lexbor/lexbor/html/interfaces/br_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/br_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/br_element.c -o ext/lexbor/lexbor/html/interfaces/br_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/br_element.dep -MT ext/lexbor/lexbor/html/interfaces/br_element.lo
-include ext/lexbor/lexbor/html/interfaces/button_element.dep
ext/lexbor/lexbor/html/interfaces/button_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/button_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/button_element.c -o ext/lexbor/lexbor/html/interfaces/button_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/button_element.dep -MT ext/lexbor/lexbor/html/interfaces/button_element.lo
-include ext/lexbor/lexbor/html/interfaces/canvas_element.dep
ext/lexbor/lexbor/html/interfaces/canvas_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/canvas_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/canvas_element.c -o ext/lexbor/lexbor/html/interfaces/canvas_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/canvas_element.dep -MT ext/lexbor/lexbor/html/interfaces/canvas_element.lo
-include ext/lexbor/lexbor/html/interfaces/d_list_element.dep
ext/lexbor/lexbor/html/interfaces/d_list_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/d_list_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/d_list_element.c -o ext/lexbor/lexbor/html/interfaces/d_list_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/d_list_element.dep -MT ext/lexbor/lexbor/html/interfaces/d_list_element.lo
-include ext/lexbor/lexbor/html/interfaces/data_element.dep
ext/lexbor/lexbor/html/interfaces/data_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/data_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/data_element.c -o ext/lexbor/lexbor/html/interfaces/data_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/data_element.dep -MT ext/lexbor/lexbor/html/interfaces/data_element.lo
-include ext/lexbor/lexbor/html/interfaces/data_list_element.dep
ext/lexbor/lexbor/html/interfaces/data_list_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/data_list_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/data_list_element.c -o ext/lexbor/lexbor/html/interfaces/data_list_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/data_list_element.dep -MT ext/lexbor/lexbor/html/interfaces/data_list_element.lo
-include ext/lexbor/lexbor/html/interfaces/details_element.dep
ext/lexbor/lexbor/html/interfaces/details_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/details_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/details_element.c -o ext/lexbor/lexbor/html/interfaces/details_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/details_element.dep -MT ext/lexbor/lexbor/html/interfaces/details_element.lo
-include ext/lexbor/lexbor/html/interfaces/dialog_element.dep
ext/lexbor/lexbor/html/interfaces/dialog_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/dialog_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/dialog_element.c -o ext/lexbor/lexbor/html/interfaces/dialog_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/dialog_element.dep -MT ext/lexbor/lexbor/html/interfaces/dialog_element.lo
-include ext/lexbor/lexbor/html/interfaces/directory_element.dep
ext/lexbor/lexbor/html/interfaces/directory_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/directory_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/directory_element.c -o ext/lexbor/lexbor/html/interfaces/directory_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/directory_element.dep -MT ext/lexbor/lexbor/html/interfaces/directory_element.lo
-include ext/lexbor/lexbor/html/interfaces/div_element.dep
ext/lexbor/lexbor/html/interfaces/div_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/div_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/div_element.c -o ext/lexbor/lexbor/html/interfaces/div_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/div_element.dep -MT ext/lexbor/lexbor/html/interfaces/div_element.lo
-include ext/lexbor/lexbor/html/interfaces/document.dep
ext/lexbor/lexbor/html/interfaces/document.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/document.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/document.c -o ext/lexbor/lexbor/html/interfaces/document.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/document.dep -MT ext/lexbor/lexbor/html/interfaces/document.lo
-include ext/lexbor/lexbor/html/interfaces/element.dep
ext/lexbor/lexbor/html/interfaces/element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/element.c -o ext/lexbor/lexbor/html/interfaces/element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/element.dep -MT ext/lexbor/lexbor/html/interfaces/element.lo
-include ext/lexbor/lexbor/html/interfaces/embed_element.dep
ext/lexbor/lexbor/html/interfaces/embed_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/embed_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/embed_element.c -o ext/lexbor/lexbor/html/interfaces/embed_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/embed_element.dep -MT ext/lexbor/lexbor/html/interfaces/embed_element.lo
-include ext/lexbor/lexbor/html/interfaces/field_set_element.dep
ext/lexbor/lexbor/html/interfaces/field_set_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/field_set_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/field_set_element.c -o ext/lexbor/lexbor/html/interfaces/field_set_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/field_set_element.dep -MT ext/lexbor/lexbor/html/interfaces/field_set_element.lo
-include ext/lexbor/lexbor/html/interfaces/font_element.dep
ext/lexbor/lexbor/html/interfaces/font_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/font_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/font_element.c -o ext/lexbor/lexbor/html/interfaces/font_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/font_element.dep -MT ext/lexbor/lexbor/html/interfaces/font_element.lo
-include ext/lexbor/lexbor/html/interfaces/form_element.dep
ext/lexbor/lexbor/html/interfaces/form_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/form_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/form_element.c -o ext/lexbor/lexbor/html/interfaces/form_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/form_element.dep -MT ext/lexbor/lexbor/html/interfaces/form_element.lo
-include ext/lexbor/lexbor/html/interfaces/frame_element.dep
ext/lexbor/lexbor/html/interfaces/frame_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/frame_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/frame_element.c -o ext/lexbor/lexbor/html/interfaces/frame_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/frame_element.dep -MT ext/lexbor/lexbor/html/interfaces/frame_element.lo
-include ext/lexbor/lexbor/html/interfaces/frame_set_element.dep
ext/lexbor/lexbor/html/interfaces/frame_set_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/frame_set_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/frame_set_element.c -o ext/lexbor/lexbor/html/interfaces/frame_set_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/frame_set_element.dep -MT ext/lexbor/lexbor/html/interfaces/frame_set_element.lo
-include ext/lexbor/lexbor/html/interfaces/head_element.dep
ext/lexbor/lexbor/html/interfaces/head_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/head_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/head_element.c -o ext/lexbor/lexbor/html/interfaces/head_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/head_element.dep -MT ext/lexbor/lexbor/html/interfaces/head_element.lo
-include ext/lexbor/lexbor/html/interfaces/heading_element.dep
ext/lexbor/lexbor/html/interfaces/heading_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/heading_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/heading_element.c -o ext/lexbor/lexbor/html/interfaces/heading_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/heading_element.dep -MT ext/lexbor/lexbor/html/interfaces/heading_element.lo
-include ext/lexbor/lexbor/html/interfaces/hr_element.dep
ext/lexbor/lexbor/html/interfaces/hr_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/hr_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/hr_element.c -o ext/lexbor/lexbor/html/interfaces/hr_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/hr_element.dep -MT ext/lexbor/lexbor/html/interfaces/hr_element.lo
-include ext/lexbor/lexbor/html/interfaces/html_element.dep
ext/lexbor/lexbor/html/interfaces/html_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/html_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/html_element.c -o ext/lexbor/lexbor/html/interfaces/html_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/html_element.dep -MT ext/lexbor/lexbor/html/interfaces/html_element.lo
-include ext/lexbor/lexbor/html/interfaces/iframe_element.dep
ext/lexbor/lexbor/html/interfaces/iframe_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/iframe_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/iframe_element.c -o ext/lexbor/lexbor/html/interfaces/iframe_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/iframe_element.dep -MT ext/lexbor/lexbor/html/interfaces/iframe_element.lo
-include ext/lexbor/lexbor/html/interfaces/image_element.dep
ext/lexbor/lexbor/html/interfaces/image_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/image_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/image_element.c -o ext/lexbor/lexbor/html/interfaces/image_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/image_element.dep -MT ext/lexbor/lexbor/html/interfaces/image_element.lo
-include ext/lexbor/lexbor/html/interfaces/input_element.dep
ext/lexbor/lexbor/html/interfaces/input_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/input_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/input_element.c -o ext/lexbor/lexbor/html/interfaces/input_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/input_element.dep -MT ext/lexbor/lexbor/html/interfaces/input_element.lo
-include ext/lexbor/lexbor/html/interfaces/label_element.dep
ext/lexbor/lexbor/html/interfaces/label_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/label_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/label_element.c -o ext/lexbor/lexbor/html/interfaces/label_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/label_element.dep -MT ext/lexbor/lexbor/html/interfaces/label_element.lo
-include ext/lexbor/lexbor/html/interfaces/legend_element.dep
ext/lexbor/lexbor/html/interfaces/legend_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/legend_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/legend_element.c -o ext/lexbor/lexbor/html/interfaces/legend_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/legend_element.dep -MT ext/lexbor/lexbor/html/interfaces/legend_element.lo
-include ext/lexbor/lexbor/html/interfaces/li_element.dep
ext/lexbor/lexbor/html/interfaces/li_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/li_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/li_element.c -o ext/lexbor/lexbor/html/interfaces/li_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/li_element.dep -MT ext/lexbor/lexbor/html/interfaces/li_element.lo
-include ext/lexbor/lexbor/html/interfaces/link_element.dep
ext/lexbor/lexbor/html/interfaces/link_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/link_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/link_element.c -o ext/lexbor/lexbor/html/interfaces/link_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/link_element.dep -MT ext/lexbor/lexbor/html/interfaces/link_element.lo
-include ext/lexbor/lexbor/html/interfaces/map_element.dep
ext/lexbor/lexbor/html/interfaces/map_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/map_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/map_element.c -o ext/lexbor/lexbor/html/interfaces/map_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/map_element.dep -MT ext/lexbor/lexbor/html/interfaces/map_element.lo
-include ext/lexbor/lexbor/html/interfaces/marquee_element.dep
ext/lexbor/lexbor/html/interfaces/marquee_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/marquee_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/marquee_element.c -o ext/lexbor/lexbor/html/interfaces/marquee_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/marquee_element.dep -MT ext/lexbor/lexbor/html/interfaces/marquee_element.lo
-include ext/lexbor/lexbor/html/interfaces/media_element.dep
ext/lexbor/lexbor/html/interfaces/media_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/media_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/media_element.c -o ext/lexbor/lexbor/html/interfaces/media_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/media_element.dep -MT ext/lexbor/lexbor/html/interfaces/media_element.lo
-include ext/lexbor/lexbor/html/interfaces/menu_element.dep
ext/lexbor/lexbor/html/interfaces/menu_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/menu_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/menu_element.c -o ext/lexbor/lexbor/html/interfaces/menu_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/menu_element.dep -MT ext/lexbor/lexbor/html/interfaces/menu_element.lo
-include ext/lexbor/lexbor/html/interfaces/meta_element.dep
ext/lexbor/lexbor/html/interfaces/meta_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/meta_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/meta_element.c -o ext/lexbor/lexbor/html/interfaces/meta_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/meta_element.dep -MT ext/lexbor/lexbor/html/interfaces/meta_element.lo
-include ext/lexbor/lexbor/html/interfaces/meter_element.dep
ext/lexbor/lexbor/html/interfaces/meter_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/meter_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/meter_element.c -o ext/lexbor/lexbor/html/interfaces/meter_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/meter_element.dep -MT ext/lexbor/lexbor/html/interfaces/meter_element.lo
-include ext/lexbor/lexbor/html/interfaces/mod_element.dep
ext/lexbor/lexbor/html/interfaces/mod_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/mod_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/mod_element.c -o ext/lexbor/lexbor/html/interfaces/mod_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/mod_element.dep -MT ext/lexbor/lexbor/html/interfaces/mod_element.lo
-include ext/lexbor/lexbor/html/interfaces/o_list_element.dep
ext/lexbor/lexbor/html/interfaces/o_list_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/o_list_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/o_list_element.c -o ext/lexbor/lexbor/html/interfaces/o_list_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/o_list_element.dep -MT ext/lexbor/lexbor/html/interfaces/o_list_element.lo
-include ext/lexbor/lexbor/html/interfaces/object_element.dep
ext/lexbor/lexbor/html/interfaces/object_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/object_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/object_element.c -o ext/lexbor/lexbor/html/interfaces/object_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/object_element.dep -MT ext/lexbor/lexbor/html/interfaces/object_element.lo
-include ext/lexbor/lexbor/html/interfaces/opt_group_element.dep
ext/lexbor/lexbor/html/interfaces/opt_group_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/opt_group_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/opt_group_element.c -o ext/lexbor/lexbor/html/interfaces/opt_group_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/opt_group_element.dep -MT ext/lexbor/lexbor/html/interfaces/opt_group_element.lo
-include ext/lexbor/lexbor/html/interfaces/option_element.dep
ext/lexbor/lexbor/html/interfaces/option_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/option_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/option_element.c -o ext/lexbor/lexbor/html/interfaces/option_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/option_element.dep -MT ext/lexbor/lexbor/html/interfaces/option_element.lo
-include ext/lexbor/lexbor/html/interfaces/output_element.dep
ext/lexbor/lexbor/html/interfaces/output_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/output_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/output_element.c -o ext/lexbor/lexbor/html/interfaces/output_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/output_element.dep -MT ext/lexbor/lexbor/html/interfaces/output_element.lo
-include ext/lexbor/lexbor/html/interfaces/paragraph_element.dep
ext/lexbor/lexbor/html/interfaces/paragraph_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/paragraph_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/paragraph_element.c -o ext/lexbor/lexbor/html/interfaces/paragraph_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/paragraph_element.dep -MT ext/lexbor/lexbor/html/interfaces/paragraph_element.lo
-include ext/lexbor/lexbor/html/interfaces/param_element.dep
ext/lexbor/lexbor/html/interfaces/param_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/param_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/param_element.c -o ext/lexbor/lexbor/html/interfaces/param_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/param_element.dep -MT ext/lexbor/lexbor/html/interfaces/param_element.lo
-include ext/lexbor/lexbor/html/interfaces/picture_element.dep
ext/lexbor/lexbor/html/interfaces/picture_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/picture_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/picture_element.c -o ext/lexbor/lexbor/html/interfaces/picture_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/picture_element.dep -MT ext/lexbor/lexbor/html/interfaces/picture_element.lo
-include ext/lexbor/lexbor/html/interfaces/pre_element.dep
ext/lexbor/lexbor/html/interfaces/pre_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/pre_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/pre_element.c -o ext/lexbor/lexbor/html/interfaces/pre_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/pre_element.dep -MT ext/lexbor/lexbor/html/interfaces/pre_element.lo
-include ext/lexbor/lexbor/html/interfaces/progress_element.dep
ext/lexbor/lexbor/html/interfaces/progress_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/progress_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/progress_element.c -o ext/lexbor/lexbor/html/interfaces/progress_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/progress_element.dep -MT ext/lexbor/lexbor/html/interfaces/progress_element.lo
-include ext/lexbor/lexbor/html/interfaces/quote_element.dep
ext/lexbor/lexbor/html/interfaces/quote_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/quote_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/quote_element.c -o ext/lexbor/lexbor/html/interfaces/quote_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/quote_element.dep -MT ext/lexbor/lexbor/html/interfaces/quote_element.lo
-include ext/lexbor/lexbor/html/interfaces/script_element.dep
ext/lexbor/lexbor/html/interfaces/script_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/script_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/script_element.c -o ext/lexbor/lexbor/html/interfaces/script_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/script_element.dep -MT ext/lexbor/lexbor/html/interfaces/script_element.lo
-include ext/lexbor/lexbor/html/interfaces/search_element.dep
ext/lexbor/lexbor/html/interfaces/search_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/search_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/search_element.c -o ext/lexbor/lexbor/html/interfaces/search_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/search_element.dep -MT ext/lexbor/lexbor/html/interfaces/search_element.lo
-include ext/lexbor/lexbor/html/interfaces/select_element.dep
ext/lexbor/lexbor/html/interfaces/select_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/select_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/select_element.c -o ext/lexbor/lexbor/html/interfaces/select_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/select_element.dep -MT ext/lexbor/lexbor/html/interfaces/select_element.lo
-include ext/lexbor/lexbor/html/interfaces/selectedcontent_element.dep
ext/lexbor/lexbor/html/interfaces/selectedcontent_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/selectedcontent_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/selectedcontent_element.c -o ext/lexbor/lexbor/html/interfaces/selectedcontent_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/selectedcontent_element.dep -MT ext/lexbor/lexbor/html/interfaces/selectedcontent_element.lo
-include ext/lexbor/lexbor/html/interfaces/slot_element.dep
ext/lexbor/lexbor/html/interfaces/slot_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/slot_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/slot_element.c -o ext/lexbor/lexbor/html/interfaces/slot_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/slot_element.dep -MT ext/lexbor/lexbor/html/interfaces/slot_element.lo
-include ext/lexbor/lexbor/html/interfaces/source_element.dep
ext/lexbor/lexbor/html/interfaces/source_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/source_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/source_element.c -o ext/lexbor/lexbor/html/interfaces/source_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/source_element.dep -MT ext/lexbor/lexbor/html/interfaces/source_element.lo
-include ext/lexbor/lexbor/html/interfaces/span_element.dep
ext/lexbor/lexbor/html/interfaces/span_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/span_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/span_element.c -o ext/lexbor/lexbor/html/interfaces/span_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/span_element.dep -MT ext/lexbor/lexbor/html/interfaces/span_element.lo
-include ext/lexbor/lexbor/html/interfaces/style_element.dep
ext/lexbor/lexbor/html/interfaces/style_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/style_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/style_element.c -o ext/lexbor/lexbor/html/interfaces/style_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/style_element.dep -MT ext/lexbor/lexbor/html/interfaces/style_element.lo
-include ext/lexbor/lexbor/html/interfaces/table_caption_element.dep
ext/lexbor/lexbor/html/interfaces/table_caption_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_caption_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_caption_element.c -o ext/lexbor/lexbor/html/interfaces/table_caption_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/table_caption_element.dep -MT ext/lexbor/lexbor/html/interfaces/table_caption_element.lo
-include ext/lexbor/lexbor/html/interfaces/table_cell_element.dep
ext/lexbor/lexbor/html/interfaces/table_cell_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_cell_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_cell_element.c -o ext/lexbor/lexbor/html/interfaces/table_cell_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/table_cell_element.dep -MT ext/lexbor/lexbor/html/interfaces/table_cell_element.lo
-include ext/lexbor/lexbor/html/interfaces/table_col_element.dep
ext/lexbor/lexbor/html/interfaces/table_col_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_col_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_col_element.c -o ext/lexbor/lexbor/html/interfaces/table_col_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/table_col_element.dep -MT ext/lexbor/lexbor/html/interfaces/table_col_element.lo
-include ext/lexbor/lexbor/html/interfaces/table_element.dep
ext/lexbor/lexbor/html/interfaces/table_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_element.c -o ext/lexbor/lexbor/html/interfaces/table_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/table_element.dep -MT ext/lexbor/lexbor/html/interfaces/table_element.lo
-include ext/lexbor/lexbor/html/interfaces/table_row_element.dep
ext/lexbor/lexbor/html/interfaces/table_row_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_row_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_row_element.c -o ext/lexbor/lexbor/html/interfaces/table_row_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/table_row_element.dep -MT ext/lexbor/lexbor/html/interfaces/table_row_element.lo
-include ext/lexbor/lexbor/html/interfaces/table_section_element.dep
ext/lexbor/lexbor/html/interfaces/table_section_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_section_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/table_section_element.c -o ext/lexbor/lexbor/html/interfaces/table_section_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/table_section_element.dep -MT ext/lexbor/lexbor/html/interfaces/table_section_element.lo
-include ext/lexbor/lexbor/html/interfaces/template_element.dep
ext/lexbor/lexbor/html/interfaces/template_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/template_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/template_element.c -o ext/lexbor/lexbor/html/interfaces/template_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/template_element.dep -MT ext/lexbor/lexbor/html/interfaces/template_element.lo
-include ext/lexbor/lexbor/html/interfaces/text_area_element.dep
ext/lexbor/lexbor/html/interfaces/text_area_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/text_area_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/text_area_element.c -o ext/lexbor/lexbor/html/interfaces/text_area_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/text_area_element.dep -MT ext/lexbor/lexbor/html/interfaces/text_area_element.lo
-include ext/lexbor/lexbor/html/interfaces/time_element.dep
ext/lexbor/lexbor/html/interfaces/time_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/time_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/time_element.c -o ext/lexbor/lexbor/html/interfaces/time_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/time_element.dep -MT ext/lexbor/lexbor/html/interfaces/time_element.lo
-include ext/lexbor/lexbor/html/interfaces/title_element.dep
ext/lexbor/lexbor/html/interfaces/title_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/title_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/title_element.c -o ext/lexbor/lexbor/html/interfaces/title_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/title_element.dep -MT ext/lexbor/lexbor/html/interfaces/title_element.lo
-include ext/lexbor/lexbor/html/interfaces/track_element.dep
ext/lexbor/lexbor/html/interfaces/track_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/track_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/track_element.c -o ext/lexbor/lexbor/html/interfaces/track_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/track_element.dep -MT ext/lexbor/lexbor/html/interfaces/track_element.lo
-include ext/lexbor/lexbor/html/interfaces/u_list_element.dep
ext/lexbor/lexbor/html/interfaces/u_list_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/u_list_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/u_list_element.c -o ext/lexbor/lexbor/html/interfaces/u_list_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/u_list_element.dep -MT ext/lexbor/lexbor/html/interfaces/u_list_element.lo
-include ext/lexbor/lexbor/html/interfaces/unknown_element.dep
ext/lexbor/lexbor/html/interfaces/unknown_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/unknown_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/unknown_element.c -o ext/lexbor/lexbor/html/interfaces/unknown_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/unknown_element.dep -MT ext/lexbor/lexbor/html/interfaces/unknown_element.lo
-include ext/lexbor/lexbor/html/interfaces/video_element.dep
ext/lexbor/lexbor/html/interfaces/video_element.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/video_element.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/video_element.c -o ext/lexbor/lexbor/html/interfaces/video_element.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/video_element.dep -MT ext/lexbor/lexbor/html/interfaces/video_element.lo
-include ext/lexbor/lexbor/html/interfaces/window.dep
ext/lexbor/lexbor/html/interfaces/window.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/window.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/interfaces/window.c -o ext/lexbor/lexbor/html/interfaces/window.lo  -MMD -MF ext/lexbor/lexbor/html/interfaces/window.dep -MT ext/lexbor/lexbor/html/interfaces/window.lo
-include ext/lexbor/lexbor/html/parser.dep
ext/lexbor/lexbor/html/parser.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/parser.c -o ext/lexbor/lexbor/html/parser.lo  -MMD -MF ext/lexbor/lexbor/html/parser.dep -MT ext/lexbor/lexbor/html/parser.lo
-include ext/lexbor/lexbor/html/tag.dep
ext/lexbor/lexbor/html/tag.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tag.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tag.c -o ext/lexbor/lexbor/html/tag.lo  -MMD -MF ext/lexbor/lexbor/html/tag.dep -MT ext/lexbor/lexbor/html/tag.lo
-include ext/lexbor/lexbor/html/token_attr.dep
ext/lexbor/lexbor/html/token_attr.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/token_attr.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/token_attr.c -o ext/lexbor/lexbor/html/token_attr.lo  -MMD -MF ext/lexbor/lexbor/html/token_attr.dep -MT ext/lexbor/lexbor/html/token_attr.lo
-include ext/lexbor/lexbor/html/token.dep
ext/lexbor/lexbor/html/token.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/token.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/token.c -o ext/lexbor/lexbor/html/token.lo  -MMD -MF ext/lexbor/lexbor/html/token.dep -MT ext/lexbor/lexbor/html/token.lo
-include ext/lexbor/lexbor/html/tokenizer.dep
ext/lexbor/lexbor/html/tokenizer.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer.c -o ext/lexbor/lexbor/html/tokenizer.lo  -MMD -MF ext/lexbor/lexbor/html/tokenizer.dep -MT ext/lexbor/lexbor/html/tokenizer.lo
-include ext/lexbor/lexbor/html/tokenizer/error.dep
ext/lexbor/lexbor/html/tokenizer/error.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/error.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/error.c -o ext/lexbor/lexbor/html/tokenizer/error.lo  -MMD -MF ext/lexbor/lexbor/html/tokenizer/error.dep -MT ext/lexbor/lexbor/html/tokenizer/error.lo
-include ext/lexbor/lexbor/html/tokenizer/state_comment.dep
ext/lexbor/lexbor/html/tokenizer/state_comment.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_comment.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_comment.c -o ext/lexbor/lexbor/html/tokenizer/state_comment.lo  -MMD -MF ext/lexbor/lexbor/html/tokenizer/state_comment.dep -MT ext/lexbor/lexbor/html/tokenizer/state_comment.lo
-include ext/lexbor/lexbor/html/tokenizer/state_doctype.dep
ext/lexbor/lexbor/html/tokenizer/state_doctype.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_doctype.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_doctype.c -o ext/lexbor/lexbor/html/tokenizer/state_doctype.lo  -MMD -MF ext/lexbor/lexbor/html/tokenizer/state_doctype.dep -MT ext/lexbor/lexbor/html/tokenizer/state_doctype.lo
-include ext/lexbor/lexbor/html/tokenizer/state_rawtext.dep
ext/lexbor/lexbor/html/tokenizer/state_rawtext.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_rawtext.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_rawtext.c -o ext/lexbor/lexbor/html/tokenizer/state_rawtext.lo  -MMD -MF ext/lexbor/lexbor/html/tokenizer/state_rawtext.dep -MT ext/lexbor/lexbor/html/tokenizer/state_rawtext.lo
-include ext/lexbor/lexbor/html/tokenizer/state_rcdata.dep
ext/lexbor/lexbor/html/tokenizer/state_rcdata.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_rcdata.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_rcdata.c -o ext/lexbor/lexbor/html/tokenizer/state_rcdata.lo  -MMD -MF ext/lexbor/lexbor/html/tokenizer/state_rcdata.dep -MT ext/lexbor/lexbor/html/tokenizer/state_rcdata.lo
-include ext/lexbor/lexbor/html/tokenizer/state_script.dep
ext/lexbor/lexbor/html/tokenizer/state_script.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_script.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state_script.c -o ext/lexbor/lexbor/html/tokenizer/state_script.lo  -MMD -MF ext/lexbor/lexbor/html/tokenizer/state_script.dep -MT ext/lexbor/lexbor/html/tokenizer/state_script.lo
-include ext/lexbor/lexbor/html/tokenizer/state.dep
ext/lexbor/lexbor/html/tokenizer/state.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tokenizer/state.c -o ext/lexbor/lexbor/html/tokenizer/state.lo  -MMD -MF ext/lexbor/lexbor/html/tokenizer/state.dep -MT ext/lexbor/lexbor/html/tokenizer/state.lo
-include ext/lexbor/lexbor/html/tree.dep
ext/lexbor/lexbor/html/tree.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree.c -o ext/lexbor/lexbor/html/tree.lo  -MMD -MF ext/lexbor/lexbor/html/tree.dep -MT ext/lexbor/lexbor/html/tree.lo
-include ext/lexbor/lexbor/html/tree/active_formatting.dep
ext/lexbor/lexbor/html/tree/active_formatting.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/active_formatting.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/active_formatting.c -o ext/lexbor/lexbor/html/tree/active_formatting.lo  -MMD -MF ext/lexbor/lexbor/html/tree/active_formatting.dep -MT ext/lexbor/lexbor/html/tree/active_formatting.lo
-include ext/lexbor/lexbor/html/tree/error.dep
ext/lexbor/lexbor/html/tree/error.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/error.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/error.c -o ext/lexbor/lexbor/html/tree/error.lo  -MMD -MF ext/lexbor/lexbor/html/tree/error.dep -MT ext/lexbor/lexbor/html/tree/error.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/after_after_body.dep
ext/lexbor/lexbor/html/tree/insertion_mode/after_after_body.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_after_body.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_after_body.c -o ext/lexbor/lexbor/html/tree/insertion_mode/after_after_body.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/after_after_body.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/after_after_body.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/after_after_frameset.dep
ext/lexbor/lexbor/html/tree/insertion_mode/after_after_frameset.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_after_frameset.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_after_frameset.c -o ext/lexbor/lexbor/html/tree/insertion_mode/after_after_frameset.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/after_after_frameset.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/after_after_frameset.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/after_body.dep
ext/lexbor/lexbor/html/tree/insertion_mode/after_body.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_body.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_body.c -o ext/lexbor/lexbor/html/tree/insertion_mode/after_body.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/after_body.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/after_body.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/after_frameset.dep
ext/lexbor/lexbor/html/tree/insertion_mode/after_frameset.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_frameset.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_frameset.c -o ext/lexbor/lexbor/html/tree/insertion_mode/after_frameset.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/after_frameset.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/after_frameset.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/after_head.dep
ext/lexbor/lexbor/html/tree/insertion_mode/after_head.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_head.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/after_head.c -o ext/lexbor/lexbor/html/tree/insertion_mode/after_head.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/after_head.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/after_head.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/before_head.dep
ext/lexbor/lexbor/html/tree/insertion_mode/before_head.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/before_head.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/before_head.c -o ext/lexbor/lexbor/html/tree/insertion_mode/before_head.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/before_head.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/before_head.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/before_html.dep
ext/lexbor/lexbor/html/tree/insertion_mode/before_html.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/before_html.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/before_html.c -o ext/lexbor/lexbor/html/tree/insertion_mode/before_html.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/before_html.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/before_html.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/foreign_content.dep
ext/lexbor/lexbor/html/tree/insertion_mode/foreign_content.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/foreign_content.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/foreign_content.c -o ext/lexbor/lexbor/html/tree/insertion_mode/foreign_content.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/foreign_content.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/foreign_content.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_body.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_body.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_body.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_body.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_body.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_body.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_body.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_caption.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_caption.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_caption.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_caption.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_caption.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_caption.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_caption.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_cell.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_cell.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_cell.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_cell.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_cell.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_cell.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_cell.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_column_group.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_column_group.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_column_group.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_column_group.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_column_group.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_column_group.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_column_group.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_frameset.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_frameset.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_frameset.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_frameset.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_frameset.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_frameset.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_frameset.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_head_noscript.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_head_noscript.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_head_noscript.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_head_noscript.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_head_noscript.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_head_noscript.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_head_noscript.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_head.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_head.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_head.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_head.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_head.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_head.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_head.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_row.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_row.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_row.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_row.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_row.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_row.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_row.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_table_body.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_table_body.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_table_body.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_table_body.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_table_body.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_table_body.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_table_body.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_table_text.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_table_text.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_table_text.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_table_text.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_table_text.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_table_text.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_table_text.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_table.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_table.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_table.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_table.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_table.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_table.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_table.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/in_template.dep
ext/lexbor/lexbor/html/tree/insertion_mode/in_template.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_template.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/in_template.c -o ext/lexbor/lexbor/html/tree/insertion_mode/in_template.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/in_template.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/in_template.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/initial.dep
ext/lexbor/lexbor/html/tree/insertion_mode/initial.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/initial.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/initial.c -o ext/lexbor/lexbor/html/tree/insertion_mode/initial.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/initial.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/initial.lo
-include ext/lexbor/lexbor/html/tree/insertion_mode/text.dep
ext/lexbor/lexbor/html/tree/insertion_mode/text.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/text.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/insertion_mode/text.c -o ext/lexbor/lexbor/html/tree/insertion_mode/text.lo  -MMD -MF ext/lexbor/lexbor/html/tree/insertion_mode/text.dep -MT ext/lexbor/lexbor/html/tree/insertion_mode/text.lo
-include ext/lexbor/lexbor/html/tree/open_elements.dep
ext/lexbor/lexbor/html/tree/open_elements.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/open_elements.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/html/tree/open_elements.c -o ext/lexbor/lexbor/html/tree/open_elements.lo  -MMD -MF ext/lexbor/lexbor/html/tree/open_elements.dep -MT ext/lexbor/lexbor/html/tree/open_elements.lo
-include ext/lexbor/lexbor/ns/ns.dep
ext/lexbor/lexbor/ns/ns.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/ns/ns.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/ns/ns.c -o ext/lexbor/lexbor/ns/ns.lo  -MMD -MF ext/lexbor/lexbor/ns/ns.dep -MT ext/lexbor/lexbor/ns/ns.lo
-include ext/lexbor/lexbor/ports/posix/lexbor/core/memory.dep
ext/lexbor/lexbor/ports/posix/lexbor/core/memory.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/ports/posix/lexbor/core/memory.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/ports/posix/lexbor/core/memory.c -o ext/lexbor/lexbor/ports/posix/lexbor/core/memory.lo  -MMD -MF ext/lexbor/lexbor/ports/posix/lexbor/core/memory.dep -MT ext/lexbor/lexbor/ports/posix/lexbor/core/memory.lo
-include ext/lexbor/lexbor/punycode/punycode.dep
ext/lexbor/lexbor/punycode/punycode.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/punycode/punycode.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/punycode/punycode.c -o ext/lexbor/lexbor/punycode/punycode.lo  -MMD -MF ext/lexbor/lexbor/punycode/punycode.dep -MT ext/lexbor/lexbor/punycode/punycode.lo
-include ext/lexbor/lexbor/tag/tag.dep
ext/lexbor/lexbor/tag/tag.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/tag/tag.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/tag/tag.c -o ext/lexbor/lexbor/tag/tag.lo  -MMD -MF ext/lexbor/lexbor/tag/tag.dep -MT ext/lexbor/lexbor/tag/tag.lo
-include ext/lexbor/lexbor/unicode/idna.dep
ext/lexbor/lexbor/unicode/idna.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/unicode/idna.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/unicode/idna.c -o ext/lexbor/lexbor/unicode/idna.lo  -MMD -MF ext/lexbor/lexbor/unicode/idna.dep -MT ext/lexbor/lexbor/unicode/idna.lo
-include ext/lexbor/lexbor/unicode/unicode.dep
ext/lexbor/lexbor/unicode/unicode.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/unicode/unicode.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/unicode/unicode.c -o ext/lexbor/lexbor/unicode/unicode.lo  -MMD -MF ext/lexbor/lexbor/unicode/unicode.dep -MT ext/lexbor/lexbor/unicode/unicode.lo
-include ext/lexbor/lexbor/url/url.dep
ext/lexbor/lexbor/url/url.lo: /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/url/url.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/lexbor/ -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Wno-unknown-warning-option -Wno-unterminated-string-initialization -I/sddata/DEV/php/php-8.6.0co/ext/lexbor/ -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/lexbor/lexbor/url/url.c -o ext/lexbor/lexbor/url/url.lo  -MMD -MF ext/lexbor/lexbor/url/url.dep -MT ext/lexbor/lexbor/url/url.lo
-include ext/mbstring/mbstring.dep
ext/mbstring/mbstring.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/mbstring.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/mbstring.c -o ext/mbstring/mbstring.lo  -MMD -MF ext/mbstring/mbstring.dep -MT ext/mbstring/mbstring.lo
-include ext/mbstring/php_unicode.dep
ext/mbstring/php_unicode.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/php_unicode.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/php_unicode.c -o ext/mbstring/php_unicode.lo  -MMD -MF ext/mbstring/php_unicode.dep -MT ext/mbstring/php_unicode.lo
-include ext/mbstring/mb_gpc.dep
ext/mbstring/mb_gpc.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/mb_gpc.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/mb_gpc.c -o ext/mbstring/mb_gpc.lo  -MMD -MF ext/mbstring/mb_gpc.dep -MT ext/mbstring/mb_gpc.lo
-include ext/mbstring/php_mbregex.dep
ext/mbstring/php_mbregex.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/php_mbregex.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/php_mbregex.c -o ext/mbstring/php_mbregex.lo  -MMD -MF ext/mbstring/php_mbregex.dep -MT ext/mbstring/php_mbregex.lo
-include ext/mbstring/libmbfl/filters/html_entities.dep
ext/mbstring/libmbfl/filters/html_entities.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/html_entities.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/html_entities.c -o ext/mbstring/libmbfl/filters/html_entities.lo  -MMD -MF ext/mbstring/libmbfl/filters/html_entities.dep -MT ext/mbstring/libmbfl/filters/html_entities.lo
-include ext/mbstring/libmbfl/filters/mbfilter_7bit.dep
ext/mbstring/libmbfl/filters/mbfilter_7bit.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_7bit.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_7bit.c -o ext/mbstring/libmbfl/filters/mbfilter_7bit.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_7bit.dep -MT ext/mbstring/libmbfl/filters/mbfilter_7bit.lo
-include ext/mbstring/libmbfl/filters/mbfilter_base64.dep
ext/mbstring/libmbfl/filters/mbfilter_base64.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_base64.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_base64.c -o ext/mbstring/libmbfl/filters/mbfilter_base64.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_base64.dep -MT ext/mbstring/libmbfl/filters/mbfilter_base64.lo
-include ext/mbstring/libmbfl/filters/mbfilter_cjk.dep
ext/mbstring/libmbfl/filters/mbfilter_cjk.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_cjk.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_cjk.c -o ext/mbstring/libmbfl/filters/mbfilter_cjk.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_cjk.dep -MT ext/mbstring/libmbfl/filters/mbfilter_cjk.lo
-include ext/mbstring/libmbfl/filters/mbfilter_htmlent.dep
ext/mbstring/libmbfl/filters/mbfilter_htmlent.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_htmlent.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_htmlent.c -o ext/mbstring/libmbfl/filters/mbfilter_htmlent.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_htmlent.dep -MT ext/mbstring/libmbfl/filters/mbfilter_htmlent.lo
-include ext/mbstring/libmbfl/filters/mbfilter_qprint.dep
ext/mbstring/libmbfl/filters/mbfilter_qprint.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_qprint.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_qprint.c -o ext/mbstring/libmbfl/filters/mbfilter_qprint.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_qprint.dep -MT ext/mbstring/libmbfl/filters/mbfilter_qprint.lo
-include ext/mbstring/libmbfl/filters/mbfilter_singlebyte.dep
ext/mbstring/libmbfl/filters/mbfilter_singlebyte.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_singlebyte.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_singlebyte.c -o ext/mbstring/libmbfl/filters/mbfilter_singlebyte.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_singlebyte.dep -MT ext/mbstring/libmbfl/filters/mbfilter_singlebyte.lo
-include ext/mbstring/libmbfl/filters/mbfilter_ucs2.dep
ext/mbstring/libmbfl/filters/mbfilter_ucs2.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_ucs2.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_ucs2.c -o ext/mbstring/libmbfl/filters/mbfilter_ucs2.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_ucs2.dep -MT ext/mbstring/libmbfl/filters/mbfilter_ucs2.lo
-include ext/mbstring/libmbfl/filters/mbfilter_ucs4.dep
ext/mbstring/libmbfl/filters/mbfilter_ucs4.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_ucs4.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_ucs4.c -o ext/mbstring/libmbfl/filters/mbfilter_ucs4.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_ucs4.dep -MT ext/mbstring/libmbfl/filters/mbfilter_ucs4.lo
-include ext/mbstring/libmbfl/filters/mbfilter_utf16.dep
ext/mbstring/libmbfl/filters/mbfilter_utf16.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf16.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf16.c -o ext/mbstring/libmbfl/filters/mbfilter_utf16.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_utf16.dep -MT ext/mbstring/libmbfl/filters/mbfilter_utf16.lo
-include ext/mbstring/libmbfl/filters/mbfilter_utf32.dep
ext/mbstring/libmbfl/filters/mbfilter_utf32.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf32.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf32.c -o ext/mbstring/libmbfl/filters/mbfilter_utf32.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_utf32.dep -MT ext/mbstring/libmbfl/filters/mbfilter_utf32.lo
-include ext/mbstring/libmbfl/filters/mbfilter_utf7.dep
ext/mbstring/libmbfl/filters/mbfilter_utf7.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf7.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf7.c -o ext/mbstring/libmbfl/filters/mbfilter_utf7.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_utf7.dep -MT ext/mbstring/libmbfl/filters/mbfilter_utf7.lo
-include ext/mbstring/libmbfl/filters/mbfilter_utf7imap.dep
ext/mbstring/libmbfl/filters/mbfilter_utf7imap.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf7imap.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf7imap.c -o ext/mbstring/libmbfl/filters/mbfilter_utf7imap.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_utf7imap.dep -MT ext/mbstring/libmbfl/filters/mbfilter_utf7imap.lo
-include ext/mbstring/libmbfl/filters/mbfilter_utf8.dep
ext/mbstring/libmbfl/filters/mbfilter_utf8.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf8.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_utf8.c -o ext/mbstring/libmbfl/filters/mbfilter_utf8.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_utf8.dep -MT ext/mbstring/libmbfl/filters/mbfilter_utf8.lo
-include ext/mbstring/libmbfl/filters/mbfilter_uuencode.dep
ext/mbstring/libmbfl/filters/mbfilter_uuencode.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_uuencode.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/filters/mbfilter_uuencode.c -o ext/mbstring/libmbfl/filters/mbfilter_uuencode.lo  -MMD -MF ext/mbstring/libmbfl/filters/mbfilter_uuencode.dep -MT ext/mbstring/libmbfl/filters/mbfilter_uuencode.lo
-include ext/mbstring/libmbfl/mbfl/mbfilter.dep
ext/mbstring/libmbfl/mbfl/mbfilter.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfilter.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfilter.c -o ext/mbstring/libmbfl/mbfl/mbfilter.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfilter.dep -MT ext/mbstring/libmbfl/mbfl/mbfilter.lo
-include ext/mbstring/libmbfl/mbfl/mbfilter_8bit.dep
ext/mbstring/libmbfl/mbfl/mbfilter_8bit.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfilter_8bit.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfilter_8bit.c -o ext/mbstring/libmbfl/mbfl/mbfilter_8bit.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfilter_8bit.dep -MT ext/mbstring/libmbfl/mbfl/mbfilter_8bit.lo
-include ext/mbstring/libmbfl/mbfl/mbfilter_pass.dep
ext/mbstring/libmbfl/mbfl/mbfilter_pass.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfilter_pass.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfilter_pass.c -o ext/mbstring/libmbfl/mbfl/mbfilter_pass.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfilter_pass.dep -MT ext/mbstring/libmbfl/mbfl/mbfilter_pass.lo
-include ext/mbstring/libmbfl/mbfl/mbfilter_wchar.dep
ext/mbstring/libmbfl/mbfl/mbfilter_wchar.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfilter_wchar.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfilter_wchar.c -o ext/mbstring/libmbfl/mbfl/mbfilter_wchar.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfilter_wchar.dep -MT ext/mbstring/libmbfl/mbfl/mbfilter_wchar.lo
-include ext/mbstring/libmbfl/mbfl/mbfl_convert.dep
ext/mbstring/libmbfl/mbfl/mbfl_convert.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_convert.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_convert.c -o ext/mbstring/libmbfl/mbfl/mbfl_convert.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfl_convert.dep -MT ext/mbstring/libmbfl/mbfl/mbfl_convert.lo
-include ext/mbstring/libmbfl/mbfl/mbfl_encoding.dep
ext/mbstring/libmbfl/mbfl/mbfl_encoding.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_encoding.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_encoding.c -o ext/mbstring/libmbfl/mbfl/mbfl_encoding.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfl_encoding.dep -MT ext/mbstring/libmbfl/mbfl/mbfl_encoding.lo
-include ext/mbstring/libmbfl/mbfl/mbfl_filter_output.dep
ext/mbstring/libmbfl/mbfl/mbfl_filter_output.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_filter_output.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_filter_output.c -o ext/mbstring/libmbfl/mbfl/mbfl_filter_output.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfl_filter_output.dep -MT ext/mbstring/libmbfl/mbfl/mbfl_filter_output.lo
-include ext/mbstring/libmbfl/mbfl/mbfl_language.dep
ext/mbstring/libmbfl/mbfl/mbfl_language.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_language.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_language.c -o ext/mbstring/libmbfl/mbfl/mbfl_language.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfl_language.dep -MT ext/mbstring/libmbfl/mbfl/mbfl_language.lo
-include ext/mbstring/libmbfl/mbfl/mbfl_memory_device.dep
ext/mbstring/libmbfl/mbfl/mbfl_memory_device.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_memory_device.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_memory_device.c -o ext/mbstring/libmbfl/mbfl/mbfl_memory_device.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfl_memory_device.dep -MT ext/mbstring/libmbfl/mbfl/mbfl_memory_device.lo
-include ext/mbstring/libmbfl/mbfl/mbfl_string.dep
ext/mbstring/libmbfl/mbfl/mbfl_string.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_string.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/mbfl/mbfl_string.c -o ext/mbstring/libmbfl/mbfl/mbfl_string.lo  -MMD -MF ext/mbstring/libmbfl/mbfl/mbfl_string.dep -MT ext/mbstring/libmbfl/mbfl/mbfl_string.lo
-include ext/mbstring/libmbfl/nls/nls_de.dep
ext/mbstring/libmbfl/nls/nls_de.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_de.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_de.c -o ext/mbstring/libmbfl/nls/nls_de.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_de.dep -MT ext/mbstring/libmbfl/nls/nls_de.lo
-include ext/mbstring/libmbfl/nls/nls_en.dep
ext/mbstring/libmbfl/nls/nls_en.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_en.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_en.c -o ext/mbstring/libmbfl/nls/nls_en.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_en.dep -MT ext/mbstring/libmbfl/nls/nls_en.lo
-include ext/mbstring/libmbfl/nls/nls_ja.dep
ext/mbstring/libmbfl/nls/nls_ja.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_ja.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_ja.c -o ext/mbstring/libmbfl/nls/nls_ja.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_ja.dep -MT ext/mbstring/libmbfl/nls/nls_ja.lo
-include ext/mbstring/libmbfl/nls/nls_kr.dep
ext/mbstring/libmbfl/nls/nls_kr.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_kr.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_kr.c -o ext/mbstring/libmbfl/nls/nls_kr.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_kr.dep -MT ext/mbstring/libmbfl/nls/nls_kr.lo
-include ext/mbstring/libmbfl/nls/nls_neutral.dep
ext/mbstring/libmbfl/nls/nls_neutral.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_neutral.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_neutral.c -o ext/mbstring/libmbfl/nls/nls_neutral.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_neutral.dep -MT ext/mbstring/libmbfl/nls/nls_neutral.lo
-include ext/mbstring/libmbfl/nls/nls_ru.dep
ext/mbstring/libmbfl/nls/nls_ru.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_ru.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_ru.c -o ext/mbstring/libmbfl/nls/nls_ru.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_ru.dep -MT ext/mbstring/libmbfl/nls/nls_ru.lo
-include ext/mbstring/libmbfl/nls/nls_uni.dep
ext/mbstring/libmbfl/nls/nls_uni.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_uni.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_uni.c -o ext/mbstring/libmbfl/nls/nls_uni.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_uni.dep -MT ext/mbstring/libmbfl/nls/nls_uni.lo
-include ext/mbstring/libmbfl/nls/nls_zh.dep
ext/mbstring/libmbfl/nls/nls_zh.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_zh.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_zh.c -o ext/mbstring/libmbfl/nls/nls_zh.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_zh.dep -MT ext/mbstring/libmbfl/nls/nls_zh.lo
-include ext/mbstring/libmbfl/nls/nls_hy.dep
ext/mbstring/libmbfl/nls/nls_hy.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_hy.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_hy.c -o ext/mbstring/libmbfl/nls/nls_hy.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_hy.dep -MT ext/mbstring/libmbfl/nls/nls_hy.lo
-include ext/mbstring/libmbfl/nls/nls_tr.dep
ext/mbstring/libmbfl/nls/nls_tr.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_tr.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_tr.c -o ext/mbstring/libmbfl/nls/nls_tr.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_tr.dep -MT ext/mbstring/libmbfl/nls/nls_tr.lo
-include ext/mbstring/libmbfl/nls/nls_ua.dep
ext/mbstring/libmbfl/nls/nls_ua.lo: /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_ua.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mbstring/ -I/sddata/DEV/php/php-8.6.0co/ext/mbstring/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DONIG_ESCAPE_UCHAR_COLLISION=1 -DUChar=OnigUChar -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mbstring/libmbfl/nls/nls_ua.c -o ext/mbstring/libmbfl/nls/nls_ua.lo  -MMD -MF ext/mbstring/libmbfl/nls/nls_ua.dep -MT ext/mbstring/libmbfl/nls/nls_ua.lo
-include ext/opcache/shared_alloc_mmap.dep
ext/opcache/shared_alloc_mmap.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/shared_alloc_mmap.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/shared_alloc_mmap.c -o ext/opcache/shared_alloc_mmap.lo  -MMD -MF ext/opcache/shared_alloc_mmap.dep -MT ext/opcache/shared_alloc_mmap.lo
-include ext/opcache/shared_alloc_posix.dep
ext/opcache/shared_alloc_posix.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/shared_alloc_posix.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/shared_alloc_posix.c -o ext/opcache/shared_alloc_posix.lo  -MMD -MF ext/opcache/shared_alloc_posix.dep -MT ext/opcache/shared_alloc_posix.lo
-include ext/opcache/shared_alloc_shm.dep
ext/opcache/shared_alloc_shm.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/shared_alloc_shm.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/shared_alloc_shm.c -o ext/opcache/shared_alloc_shm.lo  -MMD -MF ext/opcache/shared_alloc_shm.dep -MT ext/opcache/shared_alloc_shm.lo
-include ext/opcache/zend_accelerator_api.dep
ext/opcache/zend_accelerator_api.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_api.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_api.c -o ext/opcache/zend_accelerator_api.lo  -MMD -MF ext/opcache/zend_accelerator_api.dep -MT ext/opcache/zend_accelerator_api.lo
-include ext/opcache/zend_accelerator_blacklist.dep
ext/opcache/zend_accelerator_blacklist.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_blacklist.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_blacklist.c -o ext/opcache/zend_accelerator_blacklist.lo  -MMD -MF ext/opcache/zend_accelerator_blacklist.dep -MT ext/opcache/zend_accelerator_blacklist.lo
-include ext/opcache/zend_accelerator_debug.dep
ext/opcache/zend_accelerator_debug.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_debug.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_debug.c -o ext/opcache/zend_accelerator_debug.lo  -MMD -MF ext/opcache/zend_accelerator_debug.dep -MT ext/opcache/zend_accelerator_debug.lo
-include ext/opcache/zend_accelerator_hash.dep
ext/opcache/zend_accelerator_hash.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_hash.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_hash.c -o ext/opcache/zend_accelerator_hash.lo  -MMD -MF ext/opcache/zend_accelerator_hash.dep -MT ext/opcache/zend_accelerator_hash.lo
-include ext/opcache/zend_accelerator_module.dep
ext/opcache/zend_accelerator_module.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_module.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_module.c -o ext/opcache/zend_accelerator_module.lo  -MMD -MF ext/opcache/zend_accelerator_module.dep -MT ext/opcache/zend_accelerator_module.lo
-include ext/opcache/zend_accelerator_util_funcs.dep
ext/opcache/zend_accelerator_util_funcs.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_util_funcs.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_accelerator_util_funcs.c -o ext/opcache/zend_accelerator_util_funcs.lo  -MMD -MF ext/opcache/zend_accelerator_util_funcs.dep -MT ext/opcache/zend_accelerator_util_funcs.lo
-include ext/opcache/zend_file_cache.dep
ext/opcache/zend_file_cache.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_file_cache.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_file_cache.c -o ext/opcache/zend_file_cache.lo  -MMD -MF ext/opcache/zend_file_cache.dep -MT ext/opcache/zend_file_cache.lo
-include ext/opcache/zend_persist_calc.dep
ext/opcache/zend_persist_calc.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_persist_calc.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_persist_calc.c -o ext/opcache/zend_persist_calc.lo  -MMD -MF ext/opcache/zend_persist_calc.dep -MT ext/opcache/zend_persist_calc.lo
-include ext/opcache/zend_persist.dep
ext/opcache/zend_persist.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_persist.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_persist.c -o ext/opcache/zend_persist.lo  -MMD -MF ext/opcache/zend_persist.dep -MT ext/opcache/zend_persist.lo
-include ext/opcache/zend_shared_alloc.dep
ext/opcache/zend_shared_alloc.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_shared_alloc.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/zend_shared_alloc.c -o ext/opcache/zend_shared_alloc.lo  -MMD -MF ext/opcache/zend_shared_alloc.dep -MT ext/opcache/zend_shared_alloc.lo
-include ext/opcache/ZendAccelerator.dep
ext/opcache/ZendAccelerator.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/ZendAccelerator.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/ZendAccelerator.c -o ext/opcache/ZendAccelerator.lo  -MMD -MF ext/opcache/ZendAccelerator.dep -MT ext/opcache/ZendAccelerator.lo
-include ext/opcache/jit/ir/ir_cfg.dep
ext/opcache/jit/ir/ir_cfg.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_cfg.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_cfg.c -o ext/opcache/jit/ir/ir_cfg.lo  -MMD -MF ext/opcache/jit/ir/ir_cfg.dep -MT ext/opcache/jit/ir/ir_cfg.lo
-include ext/opcache/jit/ir/ir_check.dep
ext/opcache/jit/ir/ir_check.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_check.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_check.c -o ext/opcache/jit/ir/ir_check.lo  -MMD -MF ext/opcache/jit/ir/ir_check.dep -MT ext/opcache/jit/ir/ir_check.lo
-include ext/opcache/jit/ir/ir_dump.dep
ext/opcache/jit/ir/ir_dump.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_dump.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_dump.c -o ext/opcache/jit/ir/ir_dump.lo  -MMD -MF ext/opcache/jit/ir/ir_dump.dep -MT ext/opcache/jit/ir/ir_dump.lo
-include ext/opcache/jit/ir/ir_emit.dep
ext/opcache/jit/ir/ir_emit.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_emit.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_emit.c -o ext/opcache/jit/ir/ir_emit.lo  -MMD -MF ext/opcache/jit/ir/ir_emit.dep -MT ext/opcache/jit/ir/ir_emit.lo
-include ext/opcache/jit/ir/ir_gcm.dep
ext/opcache/jit/ir/ir_gcm.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_gcm.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_gcm.c -o ext/opcache/jit/ir/ir_gcm.lo  -MMD -MF ext/opcache/jit/ir/ir_gcm.dep -MT ext/opcache/jit/ir/ir_gcm.lo
-include ext/opcache/jit/ir/ir_gdb.dep
ext/opcache/jit/ir/ir_gdb.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_gdb.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_gdb.c -o ext/opcache/jit/ir/ir_gdb.lo  -MMD -MF ext/opcache/jit/ir/ir_gdb.dep -MT ext/opcache/jit/ir/ir_gdb.lo
-include ext/opcache/jit/ir/ir_patch.dep
ext/opcache/jit/ir/ir_patch.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_patch.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_patch.c -o ext/opcache/jit/ir/ir_patch.lo  -MMD -MF ext/opcache/jit/ir/ir_patch.dep -MT ext/opcache/jit/ir/ir_patch.lo
-include ext/opcache/jit/ir/ir_perf.dep
ext/opcache/jit/ir/ir_perf.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_perf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_perf.c -o ext/opcache/jit/ir/ir_perf.lo  -MMD -MF ext/opcache/jit/ir/ir_perf.dep -MT ext/opcache/jit/ir/ir_perf.lo
-include ext/opcache/jit/ir/ir_ra.dep
ext/opcache/jit/ir/ir_ra.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_ra.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_ra.c -o ext/opcache/jit/ir/ir_ra.lo  -MMD -MF ext/opcache/jit/ir/ir_ra.dep -MT ext/opcache/jit/ir/ir_ra.lo
-include ext/opcache/jit/ir/ir_save.dep
ext/opcache/jit/ir/ir_save.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_save.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_save.c -o ext/opcache/jit/ir/ir_save.lo  -MMD -MF ext/opcache/jit/ir/ir_save.dep -MT ext/opcache/jit/ir/ir_save.lo
-include ext/opcache/jit/ir/ir_sccp.dep
ext/opcache/jit/ir/ir_sccp.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_sccp.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_sccp.c -o ext/opcache/jit/ir/ir_sccp.lo  -MMD -MF ext/opcache/jit/ir/ir_sccp.dep -MT ext/opcache/jit/ir/ir_sccp.lo
-include ext/opcache/jit/ir/ir_strtab.dep
ext/opcache/jit/ir/ir_strtab.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_strtab.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir_strtab.c -o ext/opcache/jit/ir/ir_strtab.lo  -MMD -MF ext/opcache/jit/ir/ir_strtab.dep -MT ext/opcache/jit/ir/ir_strtab.lo
-include ext/opcache/jit/ir/ir.dep
ext/opcache/jit/ir/ir.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/ir/ir.c -o ext/opcache/jit/ir/ir.lo  -MMD -MF ext/opcache/jit/ir/ir.dep -MT ext/opcache/jit/ir/ir.lo
-include ext/opcache/jit/zend_jit_vm_helpers.dep
ext/opcache/jit/zend_jit_vm_helpers.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/zend_jit_vm_helpers.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/zend_jit_vm_helpers.c -o ext/opcache/jit/zend_jit_vm_helpers.lo  -MMD -MF ext/opcache/jit/zend_jit_vm_helpers.dep -MT ext/opcache/jit/zend_jit_vm_helpers.lo
-include ext/opcache/jit/zend_jit.dep
ext/opcache/jit/zend_jit.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/zend_jit.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/zend_jit.c -o ext/opcache/jit/zend_jit.lo  -MMD -MF ext/opcache/jit/zend_jit.dep -MT ext/opcache/jit/zend_jit.lo
-include ext/opcache/jit/tls/zend_jit_tls_x86_64.dep
ext/opcache/jit/tls/zend_jit_tls_x86_64.lo: /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/tls/zend_jit_tls_x86_64.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/opcache/ -I/sddata/DEV/php/php-8.6.0co/ext/opcache/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -Iext/opcache/jit/ir -DIR_TARGET_X64 -DIR_PHP -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/opcache/jit/tls/zend_jit_tls_x86_64.c -o ext/opcache/jit/tls/zend_jit_tls_x86_64.lo  -MMD -MF ext/opcache/jit/tls/zend_jit_tls_x86_64.dep -MT ext/opcache/jit/tls/zend_jit_tls_x86_64.lo
-include ext/pdo/pdo.dep
ext/pdo/pdo.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo.c -o ext/pdo/pdo.lo  -MMD -MF ext/pdo/pdo.dep -MT ext/pdo/pdo.lo
-include ext/pdo/pdo_dbh.dep
ext/pdo/pdo_dbh.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_dbh.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_dbh.c -o ext/pdo/pdo_dbh.lo  -MMD -MF ext/pdo/pdo_dbh.dep -MT ext/pdo/pdo_dbh.lo
-include ext/pdo/pdo_stmt.dep
ext/pdo/pdo_stmt.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_stmt.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_stmt.c -o ext/pdo/pdo_stmt.lo  -MMD -MF ext/pdo/pdo_stmt.dep -MT ext/pdo/pdo_stmt.lo
-include ext/pdo/pdo_sql_parser.dep
ext/pdo/pdo_sql_parser.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_sql_parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_sql_parser.c -o ext/pdo/pdo_sql_parser.lo  -MMD -MF ext/pdo/pdo_sql_parser.dep -MT ext/pdo/pdo_sql_parser.lo
-include ext/pdo/pdo_sqlstate.dep
ext/pdo/pdo_sqlstate.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_sqlstate.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo/pdo_sqlstate.c -o ext/pdo/pdo_sqlstate.lo  -MMD -MF ext/pdo/pdo_sqlstate.dep -MT ext/pdo/pdo_sqlstate.lo
-include ext/pdo_mysql/pdo_mysql.dep
ext/pdo_mysql/pdo_mysql.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/pdo_mysql.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo_mysql/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/pdo_mysql.c -o ext/pdo_mysql/pdo_mysql.lo  -MMD -MF ext/pdo_mysql/pdo_mysql.dep -MT ext/pdo_mysql/pdo_mysql.lo
-include ext/pdo_mysql/mysql_driver.dep
ext/pdo_mysql/mysql_driver.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/mysql_driver.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo_mysql/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/mysql_driver.c -o ext/pdo_mysql/mysql_driver.lo  -MMD -MF ext/pdo_mysql/mysql_driver.dep -MT ext/pdo_mysql/mysql_driver.lo
-include ext/pdo_mysql/mysql_statement.dep
ext/pdo_mysql/mysql_statement.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/mysql_statement.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo_mysql/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/mysql_statement.c -o ext/pdo_mysql/mysql_statement.lo  -MMD -MF ext/pdo_mysql/mysql_statement.dep -MT ext/pdo_mysql/mysql_statement.lo
-include ext/pdo_mysql/mysql_sql_parser.dep
ext/pdo_mysql/mysql_sql_parser.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/mysql_sql_parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo_mysql/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo_mysql/mysql_sql_parser.c -o ext/pdo_mysql/mysql_sql_parser.lo  -MMD -MF ext/pdo_mysql/mysql_sql_parser.dep -MT ext/pdo_mysql/mysql_sql_parser.lo
-include ext/pdo_sqlite/pdo_sqlite.dep
ext/pdo_sqlite/pdo_sqlite.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/pdo_sqlite.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo_sqlite/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/pdo_sqlite.c -o ext/pdo_sqlite/pdo_sqlite.lo  -MMD -MF ext/pdo_sqlite/pdo_sqlite.dep -MT ext/pdo_sqlite/pdo_sqlite.lo
-include ext/pdo_sqlite/sqlite_driver.dep
ext/pdo_sqlite/sqlite_driver.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/sqlite_driver.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo_sqlite/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/sqlite_driver.c -o ext/pdo_sqlite/sqlite_driver.lo  -MMD -MF ext/pdo_sqlite/sqlite_driver.dep -MT ext/pdo_sqlite/sqlite_driver.lo
-include ext/pdo_sqlite/sqlite_statement.dep
ext/pdo_sqlite/sqlite_statement.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/sqlite_statement.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo_sqlite/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/sqlite_statement.c -o ext/pdo_sqlite/sqlite_statement.lo  -MMD -MF ext/pdo_sqlite/sqlite_statement.dep -MT ext/pdo_sqlite/sqlite_statement.lo
-include ext/pdo_sqlite/sqlite_sql_parser.dep
ext/pdo_sqlite/sqlite_sql_parser.lo: /sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/sqlite_sql_parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/pdo_sqlite/ -I/sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/pdo_sqlite/sqlite_sql_parser.c -o ext/pdo_sqlite/sqlite_sql_parser.lo  -MMD -MF ext/pdo_sqlite/sqlite_sql_parser.dep -MT ext/pdo_sqlite/sqlite_sql_parser.lo
-include ext/phar/dirstream.dep
ext/phar/dirstream.lo: /sddata/DEV/php/php-8.6.0co/ext/phar/dirstream.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/phar/ -I/sddata/DEV/php/php-8.6.0co/ext/phar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/phar/dirstream.c -o ext/phar/dirstream.lo  -MMD -MF ext/phar/dirstream.dep -MT ext/phar/dirstream.lo
-include ext/phar/func_interceptors.dep
ext/phar/func_interceptors.lo: /sddata/DEV/php/php-8.6.0co/ext/phar/func_interceptors.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/phar/ -I/sddata/DEV/php/php-8.6.0co/ext/phar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/phar/func_interceptors.c -o ext/phar/func_interceptors.lo  -MMD -MF ext/phar/func_interceptors.dep -MT ext/phar/func_interceptors.lo
-include ext/phar/phar_object.dep
ext/phar/phar_object.lo: /sddata/DEV/php/php-8.6.0co/ext/phar/phar_object.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/phar/ -I/sddata/DEV/php/php-8.6.0co/ext/phar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/phar/phar_object.c -o ext/phar/phar_object.lo  -MMD -MF ext/phar/phar_object.dep -MT ext/phar/phar_object.lo
-include ext/phar/phar_path_check.dep
ext/phar/phar_path_check.lo: /sddata/DEV/php/php-8.6.0co/ext/phar/phar_path_check.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/phar/ -I/sddata/DEV/php/php-8.6.0co/ext/phar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/phar/phar_path_check.c -o ext/phar/phar_path_check.lo  -MMD -MF ext/phar/phar_path_check.dep -MT ext/phar/phar_path_check.lo
-include ext/phar/phar.dep
ext/phar/phar.lo: /sddata/DEV/php/php-8.6.0co/ext/phar/phar.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/phar/ -I/sddata/DEV/php/php-8.6.0co/ext/phar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/phar/phar.c -o ext/phar/phar.lo  -MMD -MF ext/phar/phar.dep -MT ext/phar/phar.lo
-include ext/phar/stream.dep
ext/phar/stream.lo: /sddata/DEV/php/php-8.6.0co/ext/phar/stream.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/phar/ -I/sddata/DEV/php/php-8.6.0co/ext/phar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/phar/stream.c -o ext/phar/stream.lo  -MMD -MF ext/phar/stream.dep -MT ext/phar/stream.lo
-include ext/phar/tar.dep
ext/phar/tar.lo: /sddata/DEV/php/php-8.6.0co/ext/phar/tar.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/phar/ -I/sddata/DEV/php/php-8.6.0co/ext/phar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/phar/tar.c -o ext/phar/tar.lo  -MMD -MF ext/phar/tar.dep -MT ext/phar/tar.lo
-include ext/phar/util.dep
ext/phar/util.lo: /sddata/DEV/php/php-8.6.0co/ext/phar/util.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/phar/ -I/sddata/DEV/php/php-8.6.0co/ext/phar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/phar/util.c -o ext/phar/util.lo  -MMD -MF ext/phar/util.dep -MT ext/phar/util.lo
-include ext/phar/zip.dep
ext/phar/zip.lo: /sddata/DEV/php/php-8.6.0co/ext/phar/zip.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/phar/ -I/sddata/DEV/php/php-8.6.0co/ext/phar/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/phar/zip.c -o ext/phar/zip.lo  -MMD -MF ext/phar/zip.dep -MT ext/phar/zip.lo
-include ext/posix/posix.dep
ext/posix/posix.lo: /sddata/DEV/php/php-8.6.0co/ext/posix/posix.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/posix/ -I/sddata/DEV/php/php-8.6.0co/ext/posix/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/posix/posix.c -o ext/posix/posix.lo  -MMD -MF ext/posix/posix.dep -MT ext/posix/posix.lo
-include ext/random/csprng.dep
ext/random/csprng.lo: /sddata/DEV/php/php-8.6.0co/ext/random/csprng.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/csprng.c -o ext/random/csprng.lo  -MMD -MF ext/random/csprng.dep -MT ext/random/csprng.lo
-include ext/random/engine_mt19937.dep
ext/random/engine_mt19937.lo: /sddata/DEV/php/php-8.6.0co/ext/random/engine_mt19937.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/engine_mt19937.c -o ext/random/engine_mt19937.lo  -MMD -MF ext/random/engine_mt19937.dep -MT ext/random/engine_mt19937.lo
-include ext/random/engine_pcgoneseq128xslrr64.dep
ext/random/engine_pcgoneseq128xslrr64.lo: /sddata/DEV/php/php-8.6.0co/ext/random/engine_pcgoneseq128xslrr64.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/engine_pcgoneseq128xslrr64.c -o ext/random/engine_pcgoneseq128xslrr64.lo  -MMD -MF ext/random/engine_pcgoneseq128xslrr64.dep -MT ext/random/engine_pcgoneseq128xslrr64.lo
-include ext/random/engine_secure.dep
ext/random/engine_secure.lo: /sddata/DEV/php/php-8.6.0co/ext/random/engine_secure.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/engine_secure.c -o ext/random/engine_secure.lo  -MMD -MF ext/random/engine_secure.dep -MT ext/random/engine_secure.lo
-include ext/random/engine_user.dep
ext/random/engine_user.lo: /sddata/DEV/php/php-8.6.0co/ext/random/engine_user.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/engine_user.c -o ext/random/engine_user.lo  -MMD -MF ext/random/engine_user.dep -MT ext/random/engine_user.lo
-include ext/random/engine_xoshiro256starstar.dep
ext/random/engine_xoshiro256starstar.lo: /sddata/DEV/php/php-8.6.0co/ext/random/engine_xoshiro256starstar.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/engine_xoshiro256starstar.c -o ext/random/engine_xoshiro256starstar.lo  -MMD -MF ext/random/engine_xoshiro256starstar.dep -MT ext/random/engine_xoshiro256starstar.lo
-include ext/random/gammasection.dep
ext/random/gammasection.lo: /sddata/DEV/php/php-8.6.0co/ext/random/gammasection.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/gammasection.c -o ext/random/gammasection.lo  -MMD -MF ext/random/gammasection.dep -MT ext/random/gammasection.lo
-include ext/random/random.dep
ext/random/random.lo: /sddata/DEV/php/php-8.6.0co/ext/random/random.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/random.c -o ext/random/random.lo  -MMD -MF ext/random/random.dep -MT ext/random/random.lo
-include ext/random/randomizer.dep
ext/random/randomizer.lo: /sddata/DEV/php/php-8.6.0co/ext/random/randomizer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/randomizer.c -o ext/random/randomizer.lo  -MMD -MF ext/random/randomizer.dep -MT ext/random/randomizer.lo
-include ext/random/zend_utils.dep
ext/random/zend_utils.lo: /sddata/DEV/php/php-8.6.0co/ext/random/zend_utils.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/random/ -I/sddata/DEV/php/php-8.6.0co/ext/random/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/random/zend_utils.c -o ext/random/zend_utils.lo  -MMD -MF ext/random/zend_utils.dep -MT ext/random/zend_utils.lo
-include ext/reflection/php_reflection.dep
ext/reflection/php_reflection.lo: /sddata/DEV/php/php-8.6.0co/ext/reflection/php_reflection.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/reflection/ -I/sddata/DEV/php/php-8.6.0co/ext/reflection/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/reflection/php_reflection.c -o ext/reflection/php_reflection.lo  -MMD -MF ext/reflection/php_reflection.dep -MT ext/reflection/php_reflection.lo
-include ext/session/mod_user_class.dep
ext/session/mod_user_class.lo: /sddata/DEV/php/php-8.6.0co/ext/session/mod_user_class.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/session/ -I/sddata/DEV/php/php-8.6.0co/ext/session/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/session/mod_user_class.c -o ext/session/mod_user_class.lo  -MMD -MF ext/session/mod_user_class.dep -MT ext/session/mod_user_class.lo
-include ext/session/session.dep
ext/session/session.lo: /sddata/DEV/php/php-8.6.0co/ext/session/session.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/session/ -I/sddata/DEV/php/php-8.6.0co/ext/session/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/session/session.c -o ext/session/session.lo  -MMD -MF ext/session/session.dep -MT ext/session/session.lo
-include ext/session/mod_files.dep
ext/session/mod_files.lo: /sddata/DEV/php/php-8.6.0co/ext/session/mod_files.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/session/ -I/sddata/DEV/php/php-8.6.0co/ext/session/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/session/mod_files.c -o ext/session/mod_files.lo  -MMD -MF ext/session/mod_files.dep -MT ext/session/mod_files.lo
-include ext/session/mod_mm.dep
ext/session/mod_mm.lo: /sddata/DEV/php/php-8.6.0co/ext/session/mod_mm.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/session/ -I/sddata/DEV/php/php-8.6.0co/ext/session/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/session/mod_mm.c -o ext/session/mod_mm.lo  -MMD -MF ext/session/mod_mm.dep -MT ext/session/mod_mm.lo
-include ext/session/mod_user.dep
ext/session/mod_user.lo: /sddata/DEV/php/php-8.6.0co/ext/session/mod_user.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/session/ -I/sddata/DEV/php/php-8.6.0co/ext/session/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/session/mod_user.c -o ext/session/mod_user.lo  -MMD -MF ext/session/mod_user.dep -MT ext/session/mod_user.lo
-include ext/simplexml/simplexml.dep
ext/simplexml/simplexml.lo: /sddata/DEV/php/php-8.6.0co/ext/simplexml/simplexml.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/simplexml/ -I/sddata/DEV/php/php-8.6.0co/ext/simplexml/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/simplexml/simplexml.c -o ext/simplexml/simplexml.lo  -MMD -MF ext/simplexml/simplexml.dep -MT ext/simplexml/simplexml.lo
-include ext/soap/php_encoding.dep
ext/soap/php_encoding.lo: /sddata/DEV/php/php-8.6.0co/ext/soap/php_encoding.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/soap/ -I/sddata/DEV/php/php-8.6.0co/ext/soap/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/soap/php_encoding.c -o ext/soap/php_encoding.lo  -MMD -MF ext/soap/php_encoding.dep -MT ext/soap/php_encoding.lo
-include ext/soap/php_http.dep
ext/soap/php_http.lo: /sddata/DEV/php/php-8.6.0co/ext/soap/php_http.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/soap/ -I/sddata/DEV/php/php-8.6.0co/ext/soap/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/soap/php_http.c -o ext/soap/php_http.lo  -MMD -MF ext/soap/php_http.dep -MT ext/soap/php_http.lo
-include ext/soap/php_packet_soap.dep
ext/soap/php_packet_soap.lo: /sddata/DEV/php/php-8.6.0co/ext/soap/php_packet_soap.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/soap/ -I/sddata/DEV/php/php-8.6.0co/ext/soap/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/soap/php_packet_soap.c -o ext/soap/php_packet_soap.lo  -MMD -MF ext/soap/php_packet_soap.dep -MT ext/soap/php_packet_soap.lo
-include ext/soap/php_schema.dep
ext/soap/php_schema.lo: /sddata/DEV/php/php-8.6.0co/ext/soap/php_schema.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/soap/ -I/sddata/DEV/php/php-8.6.0co/ext/soap/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/soap/php_schema.c -o ext/soap/php_schema.lo  -MMD -MF ext/soap/php_schema.dep -MT ext/soap/php_schema.lo
-include ext/soap/php_sdl.dep
ext/soap/php_sdl.lo: /sddata/DEV/php/php-8.6.0co/ext/soap/php_sdl.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/soap/ -I/sddata/DEV/php/php-8.6.0co/ext/soap/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/soap/php_sdl.c -o ext/soap/php_sdl.lo  -MMD -MF ext/soap/php_sdl.dep -MT ext/soap/php_sdl.lo
-include ext/soap/php_xml.dep
ext/soap/php_xml.lo: /sddata/DEV/php/php-8.6.0co/ext/soap/php_xml.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/soap/ -I/sddata/DEV/php/php-8.6.0co/ext/soap/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/soap/php_xml.c -o ext/soap/php_xml.lo  -MMD -MF ext/soap/php_xml.dep -MT ext/soap/php_xml.lo
-include ext/soap/soap.dep
ext/soap/soap.lo: /sddata/DEV/php/php-8.6.0co/ext/soap/soap.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/soap/ -I/sddata/DEV/php/php-8.6.0co/ext/soap/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/soap/soap.c -o ext/soap/soap.lo  -MMD -MF ext/soap/soap.dep -MT ext/soap/soap.lo
-include ext/sockets/sockets.dep
ext/sockets/sockets.lo: /sddata/DEV/php/php-8.6.0co/ext/sockets/sockets.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/sockets/ -I/sddata/DEV/php/php-8.6.0co/ext/sockets/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/sockets/sockets.c -o ext/sockets/sockets.lo  -MMD -MF ext/sockets/sockets.dep -MT ext/sockets/sockets.lo
-include ext/sockets/multicast.dep
ext/sockets/multicast.lo: /sddata/DEV/php/php-8.6.0co/ext/sockets/multicast.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/sockets/ -I/sddata/DEV/php/php-8.6.0co/ext/sockets/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/sockets/multicast.c -o ext/sockets/multicast.lo  -MMD -MF ext/sockets/multicast.dep -MT ext/sockets/multicast.lo
-include ext/sockets/conversions.dep
ext/sockets/conversions.lo: /sddata/DEV/php/php-8.6.0co/ext/sockets/conversions.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/sockets/ -I/sddata/DEV/php/php-8.6.0co/ext/sockets/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/sockets/conversions.c -o ext/sockets/conversions.lo  -MMD -MF ext/sockets/conversions.dep -MT ext/sockets/conversions.lo
-include ext/sockets/sockaddr_conv.dep
ext/sockets/sockaddr_conv.lo: /sddata/DEV/php/php-8.6.0co/ext/sockets/sockaddr_conv.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/sockets/ -I/sddata/DEV/php/php-8.6.0co/ext/sockets/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/sockets/sockaddr_conv.c -o ext/sockets/sockaddr_conv.lo  -MMD -MF ext/sockets/sockaddr_conv.dep -MT ext/sockets/sockaddr_conv.lo
-include ext/sockets/sendrecvmsg.dep
ext/sockets/sendrecvmsg.lo: /sddata/DEV/php/php-8.6.0co/ext/sockets/sendrecvmsg.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/sockets/ -I/sddata/DEV/php/php-8.6.0co/ext/sockets/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/sockets/sendrecvmsg.c -o ext/sockets/sendrecvmsg.lo  -MMD -MF ext/sockets/sendrecvmsg.dep -MT ext/sockets/sendrecvmsg.lo
-include ext/spl/php_spl.dep
ext/spl/php_spl.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/php_spl.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/php_spl.c -o ext/spl/php_spl.lo  -MMD -MF ext/spl/php_spl.dep -MT ext/spl/php_spl.lo
-include ext/spl/spl_array.dep
ext/spl/spl_array.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/spl_array.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/spl_array.c -o ext/spl/spl_array.lo  -MMD -MF ext/spl/spl_array.dep -MT ext/spl/spl_array.lo
-include ext/spl/spl_directory.dep
ext/spl/spl_directory.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/spl_directory.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/spl_directory.c -o ext/spl/spl_directory.lo  -MMD -MF ext/spl/spl_directory.dep -MT ext/spl/spl_directory.lo
-include ext/spl/spl_dllist.dep
ext/spl/spl_dllist.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/spl_dllist.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/spl_dllist.c -o ext/spl/spl_dllist.lo  -MMD -MF ext/spl/spl_dllist.dep -MT ext/spl/spl_dllist.lo
-include ext/spl/spl_exceptions.dep
ext/spl/spl_exceptions.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/spl_exceptions.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/spl_exceptions.c -o ext/spl/spl_exceptions.lo  -MMD -MF ext/spl/spl_exceptions.dep -MT ext/spl/spl_exceptions.lo
-include ext/spl/spl_fixedarray.dep
ext/spl/spl_fixedarray.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/spl_fixedarray.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/spl_fixedarray.c -o ext/spl/spl_fixedarray.lo  -MMD -MF ext/spl/spl_fixedarray.dep -MT ext/spl/spl_fixedarray.lo
-include ext/spl/spl_functions.dep
ext/spl/spl_functions.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/spl_functions.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/spl_functions.c -o ext/spl/spl_functions.lo  -MMD -MF ext/spl/spl_functions.dep -MT ext/spl/spl_functions.lo
-include ext/spl/spl_heap.dep
ext/spl/spl_heap.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/spl_heap.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/spl_heap.c -o ext/spl/spl_heap.lo  -MMD -MF ext/spl/spl_heap.dep -MT ext/spl/spl_heap.lo
-include ext/spl/spl_iterators.dep
ext/spl/spl_iterators.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/spl_iterators.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/spl_iterators.c -o ext/spl/spl_iterators.lo  -MMD -MF ext/spl/spl_iterators.dep -MT ext/spl/spl_iterators.lo
-include ext/spl/spl_observer.dep
ext/spl/spl_observer.lo: /sddata/DEV/php/php-8.6.0co/ext/spl/spl_observer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/spl/ -I/sddata/DEV/php/php-8.6.0co/ext/spl/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/spl/spl_observer.c -o ext/spl/spl_observer.lo  -MMD -MF ext/spl/spl_observer.dep -MT ext/spl/spl_observer.lo
-include ext/standard/array.dep
ext/standard/array.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/array.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/array.c -o ext/standard/array.lo  -MMD -MF ext/standard/array.dep -MT ext/standard/array.lo
-include ext/standard/assert.dep
ext/standard/assert.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/assert.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/assert.c -o ext/standard/assert.lo  -MMD -MF ext/standard/assert.dep -MT ext/standard/assert.lo
-include ext/standard/base64.dep
ext/standard/base64.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/base64.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/base64.c -o ext/standard/base64.lo  -MMD -MF ext/standard/base64.dep -MT ext/standard/base64.lo
-include ext/standard/basic_functions.dep
ext/standard/basic_functions.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/basic_functions.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/basic_functions.c -o ext/standard/basic_functions.lo  -MMD -MF ext/standard/basic_functions.dep -MT ext/standard/basic_functions.lo
-include ext/standard/browscap.dep
ext/standard/browscap.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/browscap.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/browscap.c -o ext/standard/browscap.lo  -MMD -MF ext/standard/browscap.dep -MT ext/standard/browscap.lo
-include ext/standard/crc32_x86.dep
ext/standard/crc32_x86.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/crc32_x86.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/crc32_x86.c -o ext/standard/crc32_x86.lo  -MMD -MF ext/standard/crc32_x86.dep -MT ext/standard/crc32_x86.lo
-include ext/standard/crc32.dep
ext/standard/crc32.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/crc32.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/crc32.c -o ext/standard/crc32.lo  -MMD -MF ext/standard/crc32.dep -MT ext/standard/crc32.lo
-include ext/standard/credits.dep
ext/standard/credits.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/credits.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/credits.c -o ext/standard/credits.lo  -MMD -MF ext/standard/credits.dep -MT ext/standard/credits.lo
-include ext/standard/crypt.dep
ext/standard/crypt.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/crypt.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/crypt.c -o ext/standard/crypt.lo  -MMD -MF ext/standard/crypt.dep -MT ext/standard/crypt.lo
-include ext/standard/css.dep
ext/standard/css.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/css.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/css.c -o ext/standard/css.lo  -MMD -MF ext/standard/css.dep -MT ext/standard/css.lo
-include ext/standard/datetime.dep
ext/standard/datetime.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/datetime.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/datetime.c -o ext/standard/datetime.lo  -MMD -MF ext/standard/datetime.dep -MT ext/standard/datetime.lo
-include ext/standard/dir.dep
ext/standard/dir.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/dir.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/dir.c -o ext/standard/dir.lo  -MMD -MF ext/standard/dir.dep -MT ext/standard/dir.lo
-include ext/standard/dl.dep
ext/standard/dl.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/dl.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/dl.c -o ext/standard/dl.lo  -MMD -MF ext/standard/dl.dep -MT ext/standard/dl.lo
-include ext/standard/dns.dep
ext/standard/dns.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/dns.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/dns.c -o ext/standard/dns.lo  -MMD -MF ext/standard/dns.dep -MT ext/standard/dns.lo
-include ext/standard/exec.dep
ext/standard/exec.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/exec.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/exec.c -o ext/standard/exec.lo  -MMD -MF ext/standard/exec.dep -MT ext/standard/exec.lo
-include ext/standard/file.dep
ext/standard/file.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/file.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/file.c -o ext/standard/file.lo  -MMD -MF ext/standard/file.dep -MT ext/standard/file.lo
-include ext/standard/filestat.dep
ext/standard/filestat.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/filestat.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/filestat.c -o ext/standard/filestat.lo  -MMD -MF ext/standard/filestat.dep -MT ext/standard/filestat.lo
-include ext/standard/filters.dep
ext/standard/filters.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/filters.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/filters.c -o ext/standard/filters.lo  -MMD -MF ext/standard/filters.dep -MT ext/standard/filters.lo
-include ext/standard/flock_compat.dep
ext/standard/flock_compat.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/flock_compat.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/flock_compat.c -o ext/standard/flock_compat.lo  -MMD -MF ext/standard/flock_compat.dep -MT ext/standard/flock_compat.lo
-include ext/standard/formatted_print.dep
ext/standard/formatted_print.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/formatted_print.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/formatted_print.c -o ext/standard/formatted_print.lo  -MMD -MF ext/standard/formatted_print.dep -MT ext/standard/formatted_print.lo
-include ext/standard/fsock.dep
ext/standard/fsock.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/fsock.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/fsock.c -o ext/standard/fsock.lo  -MMD -MF ext/standard/fsock.dep -MT ext/standard/fsock.lo
-include ext/standard/ftok.dep
ext/standard/ftok.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/ftok.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/ftok.c -o ext/standard/ftok.lo  -MMD -MF ext/standard/ftok.dep -MT ext/standard/ftok.lo
-include ext/standard/ftp_fopen_wrapper.dep
ext/standard/ftp_fopen_wrapper.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/ftp_fopen_wrapper.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/ftp_fopen_wrapper.c -o ext/standard/ftp_fopen_wrapper.lo  -MMD -MF ext/standard/ftp_fopen_wrapper.dep -MT ext/standard/ftp_fopen_wrapper.lo
-include ext/standard/head.dep
ext/standard/head.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/head.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/head.c -o ext/standard/head.lo  -MMD -MF ext/standard/head.dep -MT ext/standard/head.lo
-include ext/standard/hrtime.dep
ext/standard/hrtime.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/hrtime.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/hrtime.c -o ext/standard/hrtime.lo  -MMD -MF ext/standard/hrtime.dep -MT ext/standard/hrtime.lo
-include ext/standard/html.dep
ext/standard/html.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/html.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/html.c -o ext/standard/html.lo  -MMD -MF ext/standard/html.dep -MT ext/standard/html.lo
-include ext/standard/http_fopen_wrapper.dep
ext/standard/http_fopen_wrapper.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/http_fopen_wrapper.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/http_fopen_wrapper.c -o ext/standard/http_fopen_wrapper.lo  -MMD -MF ext/standard/http_fopen_wrapper.dep -MT ext/standard/http_fopen_wrapper.lo
-include ext/standard/http.dep
ext/standard/http.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/http.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/http.c -o ext/standard/http.lo  -MMD -MF ext/standard/http.dep -MT ext/standard/http.lo
-include ext/standard/image.dep
ext/standard/image.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/image.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/image.c -o ext/standard/image.lo  -MMD -MF ext/standard/image.dep -MT ext/standard/image.lo
-include ext/standard/incomplete_class.dep
ext/standard/incomplete_class.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/incomplete_class.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/incomplete_class.c -o ext/standard/incomplete_class.lo  -MMD -MF ext/standard/incomplete_class.dep -MT ext/standard/incomplete_class.lo
-include ext/standard/info.dep
ext/standard/info.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/info.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/info.c -o ext/standard/info.lo  -MMD -MF ext/standard/info.dep -MT ext/standard/info.lo
-include ext/standard/io_poll.dep
ext/standard/io_poll.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/io_poll.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/io_poll.c -o ext/standard/io_poll.lo  -MMD -MF ext/standard/io_poll.dep -MT ext/standard/io_poll.lo
-include ext/standard/iptc.dep
ext/standard/iptc.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/iptc.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/iptc.c -o ext/standard/iptc.lo  -MMD -MF ext/standard/iptc.dep -MT ext/standard/iptc.lo
-include ext/standard/levenshtein.dep
ext/standard/levenshtein.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/levenshtein.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/levenshtein.c -o ext/standard/levenshtein.lo  -MMD -MF ext/standard/levenshtein.dep -MT ext/standard/levenshtein.lo
-include ext/standard/libavifinfo/avifinfo.dep
ext/standard/libavifinfo/avifinfo.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/libavifinfo/avifinfo.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/libavifinfo/avifinfo.c -o ext/standard/libavifinfo/avifinfo.lo  -MMD -MF ext/standard/libavifinfo/avifinfo.dep -MT ext/standard/libavifinfo/avifinfo.lo
-include ext/standard/link.dep
ext/standard/link.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/link.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/link.c -o ext/standard/link.lo  -MMD -MF ext/standard/link.dep -MT ext/standard/link.lo
-include ext/standard/mail.dep
ext/standard/mail.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/mail.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/mail.c -o ext/standard/mail.lo  -MMD -MF ext/standard/mail.dep -MT ext/standard/mail.lo
-include ext/standard/math.dep
ext/standard/math.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/math.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/math.c -o ext/standard/math.lo  -MMD -MF ext/standard/math.dep -MT ext/standard/math.lo
-include ext/standard/md5.dep
ext/standard/md5.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/md5.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/md5.c -o ext/standard/md5.lo  -MMD -MF ext/standard/md5.dep -MT ext/standard/md5.lo
-include ext/standard/metaphone.dep
ext/standard/metaphone.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/metaphone.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/metaphone.c -o ext/standard/metaphone.lo  -MMD -MF ext/standard/metaphone.dep -MT ext/standard/metaphone.lo
-include ext/standard/microtime.dep
ext/standard/microtime.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/microtime.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/microtime.c -o ext/standard/microtime.lo  -MMD -MF ext/standard/microtime.dep -MT ext/standard/microtime.lo
-include ext/standard/net.dep
ext/standard/net.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/net.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/net.c -o ext/standard/net.lo  -MMD -MF ext/standard/net.dep -MT ext/standard/net.lo
-include ext/standard/pack.dep
ext/standard/pack.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/pack.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/pack.c -o ext/standard/pack.lo  -MMD -MF ext/standard/pack.dep -MT ext/standard/pack.lo
-include ext/standard/pageinfo.dep
ext/standard/pageinfo.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/pageinfo.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/pageinfo.c -o ext/standard/pageinfo.lo  -MMD -MF ext/standard/pageinfo.dep -MT ext/standard/pageinfo.lo
-include ext/standard/password.dep
ext/standard/password.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/password.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/password.c -o ext/standard/password.lo  -MMD -MF ext/standard/password.dep -MT ext/standard/password.lo
-include ext/standard/php_fopen_wrapper.dep
ext/standard/php_fopen_wrapper.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/php_fopen_wrapper.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/php_fopen_wrapper.c -o ext/standard/php_fopen_wrapper.lo  -MMD -MF ext/standard/php_fopen_wrapper.dep -MT ext/standard/php_fopen_wrapper.lo
-include ext/standard/proc_open.dep
ext/standard/proc_open.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/proc_open.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/proc_open.c -o ext/standard/proc_open.lo  -MMD -MF ext/standard/proc_open.dep -MT ext/standard/proc_open.lo
-include ext/standard/quot_print.dep
ext/standard/quot_print.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/quot_print.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/quot_print.c -o ext/standard/quot_print.lo  -MMD -MF ext/standard/quot_print.dep -MT ext/standard/quot_print.lo
-include ext/standard/scanf.dep
ext/standard/scanf.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/scanf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/scanf.c -o ext/standard/scanf.lo  -MMD -MF ext/standard/scanf.dep -MT ext/standard/scanf.lo
-include ext/standard/sha1.dep
ext/standard/sha1.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/sha1.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/sha1.c -o ext/standard/sha1.lo  -MMD -MF ext/standard/sha1.dep -MT ext/standard/sha1.lo
-include ext/standard/soundex.dep
ext/standard/soundex.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/soundex.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/soundex.c -o ext/standard/soundex.lo  -MMD -MF ext/standard/soundex.dep -MT ext/standard/soundex.lo
-include ext/standard/streamsfuncs.dep
ext/standard/streamsfuncs.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/streamsfuncs.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/streamsfuncs.c -o ext/standard/streamsfuncs.lo  -MMD -MF ext/standard/streamsfuncs.dep -MT ext/standard/streamsfuncs.lo
-include ext/standard/string.dep
ext/standard/string.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/string.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/string.c -o ext/standard/string.lo  -MMD -MF ext/standard/string.dep -MT ext/standard/string.lo
-include ext/standard/strnatcmp.dep
ext/standard/strnatcmp.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/strnatcmp.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/strnatcmp.c -o ext/standard/strnatcmp.lo  -MMD -MF ext/standard/strnatcmp.dep -MT ext/standard/strnatcmp.lo
-include ext/standard/syslog.dep
ext/standard/syslog.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/syslog.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/syslog.c -o ext/standard/syslog.lo  -MMD -MF ext/standard/syslog.dep -MT ext/standard/syslog.lo
-include ext/standard/type.dep
ext/standard/type.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/type.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/type.c -o ext/standard/type.lo  -MMD -MF ext/standard/type.dep -MT ext/standard/type.lo
-include ext/standard/uniqid.dep
ext/standard/uniqid.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/uniqid.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/uniqid.c -o ext/standard/uniqid.lo  -MMD -MF ext/standard/uniqid.dep -MT ext/standard/uniqid.lo
-include ext/standard/url_scanner_ex.dep
ext/standard/url_scanner_ex.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/url_scanner_ex.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/url_scanner_ex.c -o ext/standard/url_scanner_ex.lo  -MMD -MF ext/standard/url_scanner_ex.dep -MT ext/standard/url_scanner_ex.lo
-include ext/standard/url.dep
ext/standard/url.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/url.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/url.c -o ext/standard/url.lo  -MMD -MF ext/standard/url.dep -MT ext/standard/url.lo
-include ext/standard/user_filters.dep
ext/standard/user_filters.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/user_filters.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/user_filters.c -o ext/standard/user_filters.lo  -MMD -MF ext/standard/user_filters.dep -MT ext/standard/user_filters.lo
-include ext/standard/uuencode.dep
ext/standard/uuencode.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/uuencode.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/uuencode.c -o ext/standard/uuencode.lo  -MMD -MF ext/standard/uuencode.dep -MT ext/standard/uuencode.lo
-include ext/standard/var_unserializer.dep
ext/standard/var_unserializer.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/var_unserializer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/var_unserializer.c -o ext/standard/var_unserializer.lo  -MMD -MF ext/standard/var_unserializer.dep -MT ext/standard/var_unserializer.lo
-include ext/standard/var.dep
ext/standard/var.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/var.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/var.c -o ext/standard/var.lo  -MMD -MF ext/standard/var.dep -MT ext/standard/var.lo
-include ext/standard/versioning.dep
ext/standard/versioning.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/versioning.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/versioning.c -o ext/standard/versioning.lo  -MMD -MF ext/standard/versioning.dep -MT ext/standard/versioning.lo
-include ext/standard/crypt_blowfish.dep
ext/standard/crypt_blowfish.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/crypt_blowfish.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/crypt_blowfish.c -o ext/standard/crypt_blowfish.lo  -MMD -MF ext/standard/crypt_blowfish.dep -MT ext/standard/crypt_blowfish.lo
-include ext/standard/crypt_freesec.dep
ext/standard/crypt_freesec.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/crypt_freesec.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/crypt_freesec.c -o ext/standard/crypt_freesec.lo  -MMD -MF ext/standard/crypt_freesec.dep -MT ext/standard/crypt_freesec.lo
-include ext/standard/crypt_sha256.dep
ext/standard/crypt_sha256.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/crypt_sha256.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/crypt_sha256.c -o ext/standard/crypt_sha256.lo  -MMD -MF ext/standard/crypt_sha256.dep -MT ext/standard/crypt_sha256.lo
-include ext/standard/crypt_sha512.dep
ext/standard/crypt_sha512.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/crypt_sha512.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/crypt_sha512.c -o ext/standard/crypt_sha512.lo  -MMD -MF ext/standard/crypt_sha512.dep -MT ext/standard/crypt_sha512.lo
-include ext/standard/php_crypt_r.dep
ext/standard/php_crypt_r.lo: /sddata/DEV/php/php-8.6.0co/ext/standard/php_crypt_r.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/standard/ -I/sddata/DEV/php/php-8.6.0co/ext/standard/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/standard/php_crypt_r.c -o ext/standard/php_crypt_r.lo  -MMD -MF ext/standard/php_crypt_r.dep -MT ext/standard/php_crypt_r.lo
-include ext/tokenizer/tokenizer.dep
ext/tokenizer/tokenizer.lo: /sddata/DEV/php/php-8.6.0co/ext/tokenizer/tokenizer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/tokenizer/ -I/sddata/DEV/php/php-8.6.0co/ext/tokenizer/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/tokenizer/tokenizer.c -o ext/tokenizer/tokenizer.lo  -MMD -MF ext/tokenizer/tokenizer.dep -MT ext/tokenizer/tokenizer.lo
-include ext/tokenizer/tokenizer_data.dep
ext/tokenizer/tokenizer_data.lo: /sddata/DEV/php/php-8.6.0co/ext/tokenizer/tokenizer_data.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/tokenizer/ -I/sddata/DEV/php/php-8.6.0co/ext/tokenizer/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/tokenizer/tokenizer_data.c -o ext/tokenizer/tokenizer_data.lo  -MMD -MF ext/tokenizer/tokenizer_data.dep -MT ext/tokenizer/tokenizer_data.lo
-include ext/uri/php_uri.dep
ext/uri/php_uri.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/php_uri.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/php_uri.c -o ext/uri/php_uri.lo  -MMD -MF ext/uri/php_uri.dep -MT ext/uri/php_uri.lo
-include ext/uri/php_uri_common.dep
ext/uri/php_uri_common.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/php_uri_common.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/php_uri_common.c -o ext/uri/php_uri_common.lo  -MMD -MF ext/uri/php_uri_common.dep -MT ext/uri/php_uri_common.lo
-include ext/uri/uri_parser_rfc3986.dep
ext/uri/uri_parser_rfc3986.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uri_parser_rfc3986.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uri_parser_rfc3986.c -o ext/uri/uri_parser_rfc3986.lo  -MMD -MF ext/uri/uri_parser_rfc3986.dep -MT ext/uri/uri_parser_rfc3986.lo
-include ext/uri/uri_parser_whatwg.dep
ext/uri/uri_parser_whatwg.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uri_parser_whatwg.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uri_parser_whatwg.c -o ext/uri/uri_parser_whatwg.lo  -MMD -MF ext/uri/uri_parser_whatwg.dep -MT ext/uri/uri_parser_whatwg.lo
-include ext/uri/uri_parser_php_parse_url.dep
ext/uri/uri_parser_php_parse_url.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uri_parser_php_parse_url.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uri_parser_php_parse_url.c -o ext/uri/uri_parser_php_parse_url.lo  -MMD -MF ext/uri/uri_parser_php_parse_url.dep -MT ext/uri/uri_parser_php_parse_url.lo
-include ext/uri/uriparser/src/UriCommon.dep
ext/uri/uriparser/src/UriCommon.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriCommon.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriCommon.c -o ext/uri/uriparser/src/UriCommon.lo  -MMD -MF ext/uri/uriparser/src/UriCommon.dep -MT ext/uri/uriparser/src/UriCommon.lo
-include ext/uri/uriparser/src/UriCompare.dep
ext/uri/uriparser/src/UriCompare.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriCompare.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriCompare.c -o ext/uri/uriparser/src/UriCompare.lo  -MMD -MF ext/uri/uriparser/src/UriCompare.dep -MT ext/uri/uriparser/src/UriCompare.lo
-include ext/uri/uriparser/src/UriCopy.dep
ext/uri/uriparser/src/UriCopy.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriCopy.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriCopy.c -o ext/uri/uriparser/src/UriCopy.lo  -MMD -MF ext/uri/uriparser/src/UriCopy.dep -MT ext/uri/uriparser/src/UriCopy.lo
-include ext/uri/uriparser/src/UriEscape.dep
ext/uri/uriparser/src/UriEscape.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriEscape.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriEscape.c -o ext/uri/uriparser/src/UriEscape.lo  -MMD -MF ext/uri/uriparser/src/UriEscape.dep -MT ext/uri/uriparser/src/UriEscape.lo
-include ext/uri/uriparser/src/UriFile.dep
ext/uri/uriparser/src/UriFile.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriFile.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriFile.c -o ext/uri/uriparser/src/UriFile.lo  -MMD -MF ext/uri/uriparser/src/UriFile.dep -MT ext/uri/uriparser/src/UriFile.lo
-include ext/uri/uriparser/src/UriIp4.dep
ext/uri/uriparser/src/UriIp4.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriIp4.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriIp4.c -o ext/uri/uriparser/src/UriIp4.lo  -MMD -MF ext/uri/uriparser/src/UriIp4.dep -MT ext/uri/uriparser/src/UriIp4.lo
-include ext/uri/uriparser/src/UriIp4Base.dep
ext/uri/uriparser/src/UriIp4Base.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriIp4Base.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriIp4Base.c -o ext/uri/uriparser/src/UriIp4Base.lo  -MMD -MF ext/uri/uriparser/src/UriIp4Base.dep -MT ext/uri/uriparser/src/UriIp4Base.lo
-include ext/uri/uriparser/src/UriMemory.dep
ext/uri/uriparser/src/UriMemory.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriMemory.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriMemory.c -o ext/uri/uriparser/src/UriMemory.lo  -MMD -MF ext/uri/uriparser/src/UriMemory.dep -MT ext/uri/uriparser/src/UriMemory.lo
-include ext/uri/uriparser/src/UriNormalize.dep
ext/uri/uriparser/src/UriNormalize.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriNormalize.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriNormalize.c -o ext/uri/uriparser/src/UriNormalize.lo  -MMD -MF ext/uri/uriparser/src/UriNormalize.dep -MT ext/uri/uriparser/src/UriNormalize.lo
-include ext/uri/uriparser/src/UriNormalizeBase.dep
ext/uri/uriparser/src/UriNormalizeBase.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriNormalizeBase.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriNormalizeBase.c -o ext/uri/uriparser/src/UriNormalizeBase.lo  -MMD -MF ext/uri/uriparser/src/UriNormalizeBase.dep -MT ext/uri/uriparser/src/UriNormalizeBase.lo
-include ext/uri/uriparser/src/UriParse.dep
ext/uri/uriparser/src/UriParse.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriParse.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriParse.c -o ext/uri/uriparser/src/UriParse.lo  -MMD -MF ext/uri/uriparser/src/UriParse.dep -MT ext/uri/uriparser/src/UriParse.lo
-include ext/uri/uriparser/src/UriParseBase.dep
ext/uri/uriparser/src/UriParseBase.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriParseBase.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriParseBase.c -o ext/uri/uriparser/src/UriParseBase.lo  -MMD -MF ext/uri/uriparser/src/UriParseBase.dep -MT ext/uri/uriparser/src/UriParseBase.lo
-include ext/uri/uriparser/src/UriQuery.dep
ext/uri/uriparser/src/UriQuery.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriQuery.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriQuery.c -o ext/uri/uriparser/src/UriQuery.lo  -MMD -MF ext/uri/uriparser/src/UriQuery.dep -MT ext/uri/uriparser/src/UriQuery.lo
-include ext/uri/uriparser/src/UriRecompose.dep
ext/uri/uriparser/src/UriRecompose.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriRecompose.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriRecompose.c -o ext/uri/uriparser/src/UriRecompose.lo  -MMD -MF ext/uri/uriparser/src/UriRecompose.dep -MT ext/uri/uriparser/src/UriRecompose.lo
-include ext/uri/uriparser/src/UriResolve.dep
ext/uri/uriparser/src/UriResolve.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriResolve.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriResolve.c -o ext/uri/uriparser/src/UriResolve.lo  -MMD -MF ext/uri/uriparser/src/UriResolve.dep -MT ext/uri/uriparser/src/UriResolve.lo
-include ext/uri/uriparser/src/UriSetFragment.dep
ext/uri/uriparser/src/UriSetFragment.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetFragment.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetFragment.c -o ext/uri/uriparser/src/UriSetFragment.lo  -MMD -MF ext/uri/uriparser/src/UriSetFragment.dep -MT ext/uri/uriparser/src/UriSetFragment.lo
-include ext/uri/uriparser/src/UriSetHostAuto.dep
ext/uri/uriparser/src/UriSetHostAuto.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostAuto.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostAuto.c -o ext/uri/uriparser/src/UriSetHostAuto.lo  -MMD -MF ext/uri/uriparser/src/UriSetHostAuto.dep -MT ext/uri/uriparser/src/UriSetHostAuto.lo
-include ext/uri/uriparser/src/UriSetHostCommon.dep
ext/uri/uriparser/src/UriSetHostCommon.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostCommon.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostCommon.c -o ext/uri/uriparser/src/UriSetHostCommon.lo  -MMD -MF ext/uri/uriparser/src/UriSetHostCommon.dep -MT ext/uri/uriparser/src/UriSetHostCommon.lo
-include ext/uri/uriparser/src/UriSetHostIp4.dep
ext/uri/uriparser/src/UriSetHostIp4.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostIp4.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostIp4.c -o ext/uri/uriparser/src/UriSetHostIp4.lo  -MMD -MF ext/uri/uriparser/src/UriSetHostIp4.dep -MT ext/uri/uriparser/src/UriSetHostIp4.lo
-include ext/uri/uriparser/src/UriSetHostIp6.dep
ext/uri/uriparser/src/UriSetHostIp6.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostIp6.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostIp6.c -o ext/uri/uriparser/src/UriSetHostIp6.lo  -MMD -MF ext/uri/uriparser/src/UriSetHostIp6.dep -MT ext/uri/uriparser/src/UriSetHostIp6.lo
-include ext/uri/uriparser/src/UriSetHostIpFuture.dep
ext/uri/uriparser/src/UriSetHostIpFuture.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostIpFuture.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostIpFuture.c -o ext/uri/uriparser/src/UriSetHostIpFuture.lo  -MMD -MF ext/uri/uriparser/src/UriSetHostIpFuture.dep -MT ext/uri/uriparser/src/UriSetHostIpFuture.lo
-include ext/uri/uriparser/src/UriSetHostRegName.dep
ext/uri/uriparser/src/UriSetHostRegName.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostRegName.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetHostRegName.c -o ext/uri/uriparser/src/UriSetHostRegName.lo  -MMD -MF ext/uri/uriparser/src/UriSetHostRegName.dep -MT ext/uri/uriparser/src/UriSetHostRegName.lo
-include ext/uri/uriparser/src/UriSetPath.dep
ext/uri/uriparser/src/UriSetPath.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetPath.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetPath.c -o ext/uri/uriparser/src/UriSetPath.lo  -MMD -MF ext/uri/uriparser/src/UriSetPath.dep -MT ext/uri/uriparser/src/UriSetPath.lo
-include ext/uri/uriparser/src/UriSetPort.dep
ext/uri/uriparser/src/UriSetPort.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetPort.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetPort.c -o ext/uri/uriparser/src/UriSetPort.lo  -MMD -MF ext/uri/uriparser/src/UriSetPort.dep -MT ext/uri/uriparser/src/UriSetPort.lo
-include ext/uri/uriparser/src/UriSetQuery.dep
ext/uri/uriparser/src/UriSetQuery.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetQuery.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetQuery.c -o ext/uri/uriparser/src/UriSetQuery.lo  -MMD -MF ext/uri/uriparser/src/UriSetQuery.dep -MT ext/uri/uriparser/src/UriSetQuery.lo
-include ext/uri/uriparser/src/UriSetScheme.dep
ext/uri/uriparser/src/UriSetScheme.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetScheme.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetScheme.c -o ext/uri/uriparser/src/UriSetScheme.lo  -MMD -MF ext/uri/uriparser/src/UriSetScheme.dep -MT ext/uri/uriparser/src/UriSetScheme.lo
-include ext/uri/uriparser/src/UriSetUserInfo.dep
ext/uri/uriparser/src/UriSetUserInfo.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetUserInfo.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriSetUserInfo.c -o ext/uri/uriparser/src/UriSetUserInfo.lo  -MMD -MF ext/uri/uriparser/src/UriSetUserInfo.dep -MT ext/uri/uriparser/src/UriSetUserInfo.lo
-include ext/uri/uriparser/src/UriShorten.dep
ext/uri/uriparser/src/UriShorten.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriShorten.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriShorten.c -o ext/uri/uriparser/src/UriShorten.lo  -MMD -MF ext/uri/uriparser/src/UriShorten.dep -MT ext/uri/uriparser/src/UriShorten.lo
-include ext/uri/uriparser/src/UriVersion.dep
ext/uri/uriparser/src/UriVersion.lo: /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriVersion.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/uri/ -I/sddata/DEV/php/php-8.6.0co/ext/uri/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DURI_STATIC_BUILD -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/uri/uriparser/src/UriVersion.c -o ext/uri/uriparser/src/UriVersion.lo  -MMD -MF ext/uri/uriparser/src/UriVersion.dep -MT ext/uri/uriparser/src/UriVersion.lo
-include ext/xml/xml.dep
ext/xml/xml.lo: /sddata/DEV/php/php-8.6.0co/ext/xml/xml.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/xml/ -I/sddata/DEV/php/php-8.6.0co/ext/xml/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/xml/xml.c -o ext/xml/xml.lo  -MMD -MF ext/xml/xml.dep -MT ext/xml/xml.lo
-include ext/xml/compat.dep
ext/xml/compat.lo: /sddata/DEV/php/php-8.6.0co/ext/xml/compat.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/xml/ -I/sddata/DEV/php/php-8.6.0co/ext/xml/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/xml/compat.c -o ext/xml/compat.lo  -MMD -MF ext/xml/compat.dep -MT ext/xml/compat.lo
-include ext/xmlreader/php_xmlreader.dep
ext/xmlreader/php_xmlreader.lo: /sddata/DEV/php/php-8.6.0co/ext/xmlreader/php_xmlreader.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/xmlreader/ -I/sddata/DEV/php/php-8.6.0co/ext/xmlreader/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/xmlreader/php_xmlreader.c -o ext/xmlreader/php_xmlreader.lo  -MMD -MF ext/xmlreader/php_xmlreader.dep -MT ext/xmlreader/php_xmlreader.lo
-include ext/xmlwriter/php_xmlwriter.dep
ext/xmlwriter/php_xmlwriter.lo: /sddata/DEV/php/php-8.6.0co/ext/xmlwriter/php_xmlwriter.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/xmlwriter/ -I/sddata/DEV/php/php-8.6.0co/ext/xmlwriter/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/xmlwriter/php_xmlwriter.c -o ext/xmlwriter/php_xmlwriter.lo  -MMD -MF ext/xmlwriter/php_xmlwriter.dep -MT ext/xmlwriter/php_xmlwriter.lo
-include ext/mysqlnd/mysqlnd_alloc.dep
ext/mysqlnd/mysqlnd_alloc.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_alloc.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_alloc.c -o ext/mysqlnd/mysqlnd_alloc.lo  -MMD -MF ext/mysqlnd/mysqlnd_alloc.dep -MT ext/mysqlnd/mysqlnd_alloc.lo
-include ext/mysqlnd/mysqlnd_auth.dep
ext/mysqlnd/mysqlnd_auth.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_auth.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_auth.c -o ext/mysqlnd/mysqlnd_auth.lo  -MMD -MF ext/mysqlnd/mysqlnd_auth.dep -MT ext/mysqlnd/mysqlnd_auth.lo
-include ext/mysqlnd/mysqlnd_block_alloc.dep
ext/mysqlnd/mysqlnd_block_alloc.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_block_alloc.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_block_alloc.c -o ext/mysqlnd/mysqlnd_block_alloc.lo  -MMD -MF ext/mysqlnd/mysqlnd_block_alloc.dep -MT ext/mysqlnd/mysqlnd_block_alloc.lo
-include ext/mysqlnd/mysqlnd_charset.dep
ext/mysqlnd/mysqlnd_charset.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_charset.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_charset.c -o ext/mysqlnd/mysqlnd_charset.lo  -MMD -MF ext/mysqlnd/mysqlnd_charset.dep -MT ext/mysqlnd/mysqlnd_charset.lo
-include ext/mysqlnd/mysqlnd_commands.dep
ext/mysqlnd/mysqlnd_commands.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_commands.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_commands.c -o ext/mysqlnd/mysqlnd_commands.lo  -MMD -MF ext/mysqlnd/mysqlnd_commands.dep -MT ext/mysqlnd/mysqlnd_commands.lo
-include ext/mysqlnd/mysqlnd_connection.dep
ext/mysqlnd/mysqlnd_connection.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_connection.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_connection.c -o ext/mysqlnd/mysqlnd_connection.lo  -MMD -MF ext/mysqlnd/mysqlnd_connection.dep -MT ext/mysqlnd/mysqlnd_connection.lo
-include ext/mysqlnd/mysqlnd_debug.dep
ext/mysqlnd/mysqlnd_debug.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_debug.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_debug.c -o ext/mysqlnd/mysqlnd_debug.lo  -MMD -MF ext/mysqlnd/mysqlnd_debug.dep -MT ext/mysqlnd/mysqlnd_debug.lo
-include ext/mysqlnd/mysqlnd_driver.dep
ext/mysqlnd/mysqlnd_driver.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_driver.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_driver.c -o ext/mysqlnd/mysqlnd_driver.lo  -MMD -MF ext/mysqlnd/mysqlnd_driver.dep -MT ext/mysqlnd/mysqlnd_driver.lo
-include ext/mysqlnd/mysqlnd_ext_plugin.dep
ext/mysqlnd/mysqlnd_ext_plugin.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_ext_plugin.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_ext_plugin.c -o ext/mysqlnd/mysqlnd_ext_plugin.lo  -MMD -MF ext/mysqlnd/mysqlnd_ext_plugin.dep -MT ext/mysqlnd/mysqlnd_ext_plugin.lo
-include ext/mysqlnd/mysqlnd_loaddata.dep
ext/mysqlnd/mysqlnd_loaddata.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_loaddata.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_loaddata.c -o ext/mysqlnd/mysqlnd_loaddata.lo  -MMD -MF ext/mysqlnd/mysqlnd_loaddata.dep -MT ext/mysqlnd/mysqlnd_loaddata.lo
-include ext/mysqlnd/mysqlnd_plugin.dep
ext/mysqlnd/mysqlnd_plugin.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_plugin.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_plugin.c -o ext/mysqlnd/mysqlnd_plugin.lo  -MMD -MF ext/mysqlnd/mysqlnd_plugin.dep -MT ext/mysqlnd/mysqlnd_plugin.lo
-include ext/mysqlnd/mysqlnd_protocol_frame_codec.dep
ext/mysqlnd/mysqlnd_protocol_frame_codec.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_protocol_frame_codec.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_protocol_frame_codec.c -o ext/mysqlnd/mysqlnd_protocol_frame_codec.lo  -MMD -MF ext/mysqlnd/mysqlnd_protocol_frame_codec.dep -MT ext/mysqlnd/mysqlnd_protocol_frame_codec.lo
-include ext/mysqlnd/mysqlnd_ps_codec.dep
ext/mysqlnd/mysqlnd_ps_codec.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_ps_codec.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_ps_codec.c -o ext/mysqlnd/mysqlnd_ps_codec.lo  -MMD -MF ext/mysqlnd/mysqlnd_ps_codec.dep -MT ext/mysqlnd/mysqlnd_ps_codec.lo
-include ext/mysqlnd/mysqlnd_ps.dep
ext/mysqlnd/mysqlnd_ps.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_ps.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_ps.c -o ext/mysqlnd/mysqlnd_ps.lo  -MMD -MF ext/mysqlnd/mysqlnd_ps.dep -MT ext/mysqlnd/mysqlnd_ps.lo
-include ext/mysqlnd/mysqlnd_read_buffer.dep
ext/mysqlnd/mysqlnd_read_buffer.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_read_buffer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_read_buffer.c -o ext/mysqlnd/mysqlnd_read_buffer.lo  -MMD -MF ext/mysqlnd/mysqlnd_read_buffer.dep -MT ext/mysqlnd/mysqlnd_read_buffer.lo
-include ext/mysqlnd/mysqlnd_result_meta.dep
ext/mysqlnd/mysqlnd_result_meta.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_result_meta.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_result_meta.c -o ext/mysqlnd/mysqlnd_result_meta.lo  -MMD -MF ext/mysqlnd/mysqlnd_result_meta.dep -MT ext/mysqlnd/mysqlnd_result_meta.lo
-include ext/mysqlnd/mysqlnd_result.dep
ext/mysqlnd/mysqlnd_result.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_result.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_result.c -o ext/mysqlnd/mysqlnd_result.lo  -MMD -MF ext/mysqlnd/mysqlnd_result.dep -MT ext/mysqlnd/mysqlnd_result.lo
-include ext/mysqlnd/mysqlnd_reverse_api.dep
ext/mysqlnd/mysqlnd_reverse_api.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_reverse_api.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_reverse_api.c -o ext/mysqlnd/mysqlnd_reverse_api.lo  -MMD -MF ext/mysqlnd/mysqlnd_reverse_api.dep -MT ext/mysqlnd/mysqlnd_reverse_api.lo
-include ext/mysqlnd/mysqlnd_statistics.dep
ext/mysqlnd/mysqlnd_statistics.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_statistics.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_statistics.c -o ext/mysqlnd/mysqlnd_statistics.lo  -MMD -MF ext/mysqlnd/mysqlnd_statistics.dep -MT ext/mysqlnd/mysqlnd_statistics.lo
-include ext/mysqlnd/mysqlnd_vio.dep
ext/mysqlnd/mysqlnd_vio.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_vio.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_vio.c -o ext/mysqlnd/mysqlnd_vio.lo  -MMD -MF ext/mysqlnd/mysqlnd_vio.dep -MT ext/mysqlnd/mysqlnd_vio.lo
-include ext/mysqlnd/mysqlnd_wireprotocol.dep
ext/mysqlnd/mysqlnd_wireprotocol.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_wireprotocol.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/mysqlnd_wireprotocol.c -o ext/mysqlnd/mysqlnd_wireprotocol.lo  -MMD -MF ext/mysqlnd/mysqlnd_wireprotocol.dep -MT ext/mysqlnd/mysqlnd_wireprotocol.lo
-include ext/mysqlnd/php_mysqlnd.dep
ext/mysqlnd/php_mysqlnd.lo: /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/php_mysqlnd.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Iext/mysqlnd/ -I/sddata/DEV/php/php-8.6.0co/ext/mysqlnd/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/ext/mysqlnd/php_mysqlnd.c -o ext/mysqlnd/php_mysqlnd.lo  -MMD -MF ext/mysqlnd/php_mysqlnd.dep -MT ext/mysqlnd/php_mysqlnd.lo
-include Zend/asm/make_x86_64_sysv_elf_gas.dep
Zend/asm/make_x86_64_sysv_elf_gas.lo: /sddata/DEV/php/php-8.6.0co/Zend/asm/make_x86_64_sysv_elf_gas.S
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/asm/ -I/sddata/DEV/php/php-8.6.0co/Zend/asm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/asm/make_x86_64_sysv_elf_gas.S -o Zend/asm/make_x86_64_sysv_elf_gas.lo  -MMD -MF Zend/asm/make_x86_64_sysv_elf_gas.dep -MT Zend/asm/make_x86_64_sysv_elf_gas.lo
-include Zend/asm/jump_x86_64_sysv_elf_gas.dep
Zend/asm/jump_x86_64_sysv_elf_gas.lo: /sddata/DEV/php/php-8.6.0co/Zend/asm/jump_x86_64_sysv_elf_gas.S
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/asm/ -I/sddata/DEV/php/php-8.6.0co/Zend/asm/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/asm/jump_x86_64_sysv_elf_gas.S -o Zend/asm/jump_x86_64_sysv_elf_gas.lo  -MMD -MF Zend/asm/jump_x86_64_sysv_elf_gas.dep -MT Zend/asm/jump_x86_64_sysv_elf_gas.lo
-include TSRM/TSRM.dep
TSRM/TSRM.lo: /sddata/DEV/php/php-8.6.0co/TSRM/TSRM.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -ITSRM/ -I/sddata/DEV/php/php-8.6.0co/TSRM/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/TSRM/TSRM.c -o TSRM/TSRM.lo  -MMD -MF TSRM/TSRM.dep -MT TSRM/TSRM.lo
-include main/explicit_bzero.dep
main/explicit_bzero.lo: /sddata/DEV/php/php-8.6.0co/main/explicit_bzero.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/explicit_bzero.c -o main/explicit_bzero.lo  -MMD -MF main/explicit_bzero.dep -MT main/explicit_bzero.lo
-include main/fopen_wrappers.dep
main/fopen_wrappers.lo: /sddata/DEV/php/php-8.6.0co/main/fopen_wrappers.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/fopen_wrappers.c -o main/fopen_wrappers.lo  -MMD -MF main/fopen_wrappers.dep -MT main/fopen_wrappers.lo
-include main/getopt.dep
main/getopt.lo: /sddata/DEV/php/php-8.6.0co/main/getopt.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/getopt.c -o main/getopt.lo  -MMD -MF main/getopt.dep -MT main/getopt.lo
-include main/main.dep
main/main.lo: /sddata/DEV/php/php-8.6.0co/main/main.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/main.c -o main/main.lo  -MMD -MF main/main.dep -MT main/main.lo
-include main/network.dep
main/network.lo: /sddata/DEV/php/php-8.6.0co/main/network.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/network.c -o main/network.lo  -MMD -MF main/network.dep -MT main/network.lo
-include main/output.dep
main/output.lo: /sddata/DEV/php/php-8.6.0co/main/output.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/output.c -o main/output.lo  -MMD -MF main/output.dep -MT main/output.lo
-include main/php_content_types.dep
main/php_content_types.lo: /sddata/DEV/php/php-8.6.0co/main/php_content_types.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_content_types.c -o main/php_content_types.lo  -MMD -MF main/php_content_types.dep -MT main/php_content_types.lo
-include main/php_ini_builder.dep
main/php_ini_builder.lo: /sddata/DEV/php/php-8.6.0co/main/php_ini_builder.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_ini_builder.c -o main/php_ini_builder.lo  -MMD -MF main/php_ini_builder.dep -MT main/php_ini_builder.lo
-include main/php_ini.dep
main/php_ini.lo: /sddata/DEV/php/php-8.6.0co/main/php_ini.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_ini.c -o main/php_ini.lo  -MMD -MF main/php_ini.dep -MT main/php_ini.lo
-include main/php_glob.dep
main/php_glob.lo: /sddata/DEV/php/php-8.6.0co/main/php_glob.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_glob.c -o main/php_glob.lo  -MMD -MF main/php_glob.dep -MT main/php_glob.lo
-include main/php_odbc_utils.dep
main/php_odbc_utils.lo: /sddata/DEV/php/php-8.6.0co/main/php_odbc_utils.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_odbc_utils.c -o main/php_odbc_utils.lo  -MMD -MF main/php_odbc_utils.dep -MT main/php_odbc_utils.lo
-include main/php_open_temporary_file.dep
main/php_open_temporary_file.lo: /sddata/DEV/php/php-8.6.0co/main/php_open_temporary_file.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_open_temporary_file.c -o main/php_open_temporary_file.lo  -MMD -MF main/php_open_temporary_file.dep -MT main/php_open_temporary_file.lo
-include main/php_scandir.dep
main/php_scandir.lo: /sddata/DEV/php/php-8.6.0co/main/php_scandir.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_scandir.c -o main/php_scandir.lo  -MMD -MF main/php_scandir.dep -MT main/php_scandir.lo
-include main/php_syslog.dep
main/php_syslog.lo: /sddata/DEV/php/php-8.6.0co/main/php_syslog.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_syslog.c -o main/php_syslog.lo  -MMD -MF main/php_syslog.dep -MT main/php_syslog.lo
-include main/php_ticks.dep
main/php_ticks.lo: /sddata/DEV/php/php-8.6.0co/main/php_ticks.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_ticks.c -o main/php_ticks.lo  -MMD -MF main/php_ticks.dep -MT main/php_ticks.lo
-include main/php_variables.dep
main/php_variables.lo: /sddata/DEV/php/php-8.6.0co/main/php_variables.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/php_variables.c -o main/php_variables.lo  -MMD -MF main/php_variables.dep -MT main/php_variables.lo
-include main/reentrancy.dep
main/reentrancy.lo: /sddata/DEV/php/php-8.6.0co/main/reentrancy.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/reentrancy.c -o main/reentrancy.lo  -MMD -MF main/reentrancy.dep -MT main/reentrancy.lo
-include main/rfc1867.dep
main/rfc1867.lo: /sddata/DEV/php/php-8.6.0co/main/rfc1867.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/rfc1867.c -o main/rfc1867.lo  -MMD -MF main/rfc1867.dep -MT main/rfc1867.lo
-include main/safe_bcmp.dep
main/safe_bcmp.lo: /sddata/DEV/php/php-8.6.0co/main/safe_bcmp.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/safe_bcmp.c -o main/safe_bcmp.lo  -MMD -MF main/safe_bcmp.dep -MT main/safe_bcmp.lo
-include main/SAPI.dep
main/SAPI.lo: /sddata/DEV/php/php-8.6.0co/main/SAPI.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/SAPI.c -o main/SAPI.lo  -MMD -MF main/SAPI.dep -MT main/SAPI.lo
-include main/snprintf.dep
main/snprintf.lo: /sddata/DEV/php/php-8.6.0co/main/snprintf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/snprintf.c -o main/snprintf.lo  -MMD -MF main/snprintf.dep -MT main/snprintf.lo
-include main/spprintf.dep
main/spprintf.lo: /sddata/DEV/php/php-8.6.0co/main/spprintf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/spprintf.c -o main/spprintf.lo  -MMD -MF main/spprintf.dep -MT main/spprintf.lo
-include main/strlcat.dep
main/strlcat.lo: /sddata/DEV/php/php-8.6.0co/main/strlcat.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/strlcat.c -o main/strlcat.lo  -MMD -MF main/strlcat.dep -MT main/strlcat.lo
-include main/strlcpy.dep
main/strlcpy.lo: /sddata/DEV/php/php-8.6.0co/main/strlcpy.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/strlcpy.c -o main/strlcpy.lo  -MMD -MF main/strlcpy.dep -MT main/strlcpy.lo
-include main/debug_gdb_scripts.dep
main/debug_gdb_scripts.lo: /sddata/DEV/php/php-8.6.0co/main/debug_gdb_scripts.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS)  -c /sddata/DEV/php/php-8.6.0co/main/debug_gdb_scripts.c -o main/debug_gdb_scripts.lo  -MMD -MF main/debug_gdb_scripts.dep -MT main/debug_gdb_scripts.lo
/sddata/DEV/php/php-8.6.0co/main/debug_gdb_scripts.c: /sddata/DEV/php/php-8.6.0co/scripts/gdb/debug_gdb_scripts_gen.php /sddata/DEV/php/php-8.6.0co/scripts/gdb/php_gdb.py /sddata/DEV/php/php-8.6.0co/.gdbinit
	@if test ! -z "$(PHP)"; then \
		$(PHP) /sddata/DEV/php/php-8.6.0co/scripts/gdb/debug_gdb_scripts_gen.php; \
	fi;
-include main/fastcgi.dep
main/fastcgi.lo: /sddata/DEV/php/php-8.6.0co/main/fastcgi.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/fastcgi.c -o main/fastcgi.lo  -MMD -MF main/fastcgi.dep -MT main/fastcgi.lo
-include main/io/php_io.dep
main/io/php_io.lo: /sddata/DEV/php/php-8.6.0co/main/io/php_io.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/io/ -I/sddata/DEV/php/php-8.6.0co/main/io/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/io/php_io.c -o main/io/php_io.lo  -MMD -MF main/io/php_io.dep -MT main/io/php_io.lo
-include main/io/php_io_copy_linux.dep
main/io/php_io_copy_linux.lo: /sddata/DEV/php/php-8.6.0co/main/io/php_io_copy_linux.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/io/ -I/sddata/DEV/php/php-8.6.0co/main/io/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/io/php_io_copy_linux.c -o main/io/php_io_copy_linux.lo  -MMD -MF main/io/php_io_copy_linux.dep -MT main/io/php_io_copy_linux.lo
-include main/io/php_io_copy_freebsd.dep
main/io/php_io_copy_freebsd.lo: /sddata/DEV/php/php-8.6.0co/main/io/php_io_copy_freebsd.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/io/ -I/sddata/DEV/php/php-8.6.0co/main/io/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/io/php_io_copy_freebsd.c -o main/io/php_io_copy_freebsd.lo  -MMD -MF main/io/php_io_copy_freebsd.dep -MT main/io/php_io_copy_freebsd.lo
-include main/io/php_io_copy_solaris.dep
main/io/php_io_copy_solaris.lo: /sddata/DEV/php/php-8.6.0co/main/io/php_io_copy_solaris.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/io/ -I/sddata/DEV/php/php-8.6.0co/main/io/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/io/php_io_copy_solaris.c -o main/io/php_io_copy_solaris.lo  -MMD -MF main/io/php_io_copy_solaris.dep -MT main/io/php_io_copy_solaris.lo
-include main/io/php_io_copy_macos.dep
main/io/php_io_copy_macos.lo: /sddata/DEV/php/php-8.6.0co/main/io/php_io_copy_macos.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/io/ -I/sddata/DEV/php/php-8.6.0co/main/io/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/io/php_io_copy_macos.c -o main/io/php_io_copy_macos.lo  -MMD -MF main/io/php_io_copy_macos.dep -MT main/io/php_io_copy_macos.lo
-include main/poll/poll_backend_epoll.dep
main/poll/poll_backend_epoll.lo: /sddata/DEV/php/php-8.6.0co/main/poll/poll_backend_epoll.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/poll/ -I/sddata/DEV/php/php-8.6.0co/main/poll/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/poll/poll_backend_epoll.c -o main/poll/poll_backend_epoll.lo  -MMD -MF main/poll/poll_backend_epoll.dep -MT main/poll/poll_backend_epoll.lo
-include main/poll/poll_backend_eventport.dep
main/poll/poll_backend_eventport.lo: /sddata/DEV/php/php-8.6.0co/main/poll/poll_backend_eventport.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/poll/ -I/sddata/DEV/php/php-8.6.0co/main/poll/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/poll/poll_backend_eventport.c -o main/poll/poll_backend_eventport.lo  -MMD -MF main/poll/poll_backend_eventport.dep -MT main/poll/poll_backend_eventport.lo
-include main/poll/poll_backend_kqueue.dep
main/poll/poll_backend_kqueue.lo: /sddata/DEV/php/php-8.6.0co/main/poll/poll_backend_kqueue.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/poll/ -I/sddata/DEV/php/php-8.6.0co/main/poll/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/poll/poll_backend_kqueue.c -o main/poll/poll_backend_kqueue.lo  -MMD -MF main/poll/poll_backend_kqueue.dep -MT main/poll/poll_backend_kqueue.lo
-include main/poll/poll_backend_poll.dep
main/poll/poll_backend_poll.lo: /sddata/DEV/php/php-8.6.0co/main/poll/poll_backend_poll.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/poll/ -I/sddata/DEV/php/php-8.6.0co/main/poll/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/poll/poll_backend_poll.c -o main/poll/poll_backend_poll.lo  -MMD -MF main/poll/poll_backend_poll.dep -MT main/poll/poll_backend_poll.lo
-include main/poll/poll_core.dep
main/poll/poll_core.lo: /sddata/DEV/php/php-8.6.0co/main/poll/poll_core.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/poll/ -I/sddata/DEV/php/php-8.6.0co/main/poll/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/poll/poll_core.c -o main/poll/poll_core.lo  -MMD -MF main/poll/poll_core.dep -MT main/poll/poll_core.lo
-include main/poll/poll_fd_table.dep
main/poll/poll_fd_table.lo: /sddata/DEV/php/php-8.6.0co/main/poll/poll_fd_table.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/poll/ -I/sddata/DEV/php/php-8.6.0co/main/poll/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/poll/poll_fd_table.c -o main/poll/poll_fd_table.lo  -MMD -MF main/poll/poll_fd_table.dep -MT main/poll/poll_fd_table.lo
-include main/poll/poll_handle.dep
main/poll/poll_handle.lo: /sddata/DEV/php/php-8.6.0co/main/poll/poll_handle.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/poll/ -I/sddata/DEV/php/php-8.6.0co/main/poll/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/poll/poll_handle.c -o main/poll/poll_handle.lo  -MMD -MF main/poll/poll_handle.dep -MT main/poll/poll_handle.lo
-include main/coro/coro_core.dep
main/coro/coro_core.lo: /sddata/DEV/php/php-8.6.0co/main/coro/coro_core.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/coro/ -I/sddata/DEV/php/php-8.6.0co/main/coro/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/coro/coro_core.c -o main/coro/coro_core.lo  -MMD -MF main/coro/coro_core.dep -MT main/coro/coro_core.lo
-include main/coro/coro_hook.dep
main/coro/coro_hook.lo: /sddata/DEV/php/php-8.6.0co/main/coro/coro_hook.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/coro/ -I/sddata/DEV/php/php-8.6.0co/main/coro/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/coro/coro_hook.c -o main/coro/coro_hook.lo  -MMD -MF main/coro/coro_hook.dep -MT main/coro/coro_hook.lo
-include main/coro/coro_debug.dep
main/coro/coro_debug.lo: /sddata/DEV/php/php-8.6.0co/main/coro/coro_debug.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/coro/ -I/sddata/DEV/php/php-8.6.0co/main/coro/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/coro/coro_debug.c -o main/coro/coro_debug.lo  -MMD -MF main/coro/coro_debug.dep -MT main/coro/coro_debug.lo
-include main/streams/cast.dep
main/streams/cast.lo: /sddata/DEV/php/php-8.6.0co/main/streams/cast.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/cast.c -o main/streams/cast.lo  -MMD -MF main/streams/cast.dep -MT main/streams/cast.lo
-include main/streams/filter.dep
main/streams/filter.lo: /sddata/DEV/php/php-8.6.0co/main/streams/filter.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/filter.c -o main/streams/filter.lo  -MMD -MF main/streams/filter.dep -MT main/streams/filter.lo
-include main/streams/glob_wrapper.dep
main/streams/glob_wrapper.lo: /sddata/DEV/php/php-8.6.0co/main/streams/glob_wrapper.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/glob_wrapper.c -o main/streams/glob_wrapper.lo  -MMD -MF main/streams/glob_wrapper.dep -MT main/streams/glob_wrapper.lo
-include main/streams/memory.dep
main/streams/memory.lo: /sddata/DEV/php/php-8.6.0co/main/streams/memory.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/memory.c -o main/streams/memory.lo  -MMD -MF main/streams/memory.dep -MT main/streams/memory.lo
-include main/streams/mmap.dep
main/streams/mmap.lo: /sddata/DEV/php/php-8.6.0co/main/streams/mmap.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/mmap.c -o main/streams/mmap.lo  -MMD -MF main/streams/mmap.dep -MT main/streams/mmap.lo
-include main/streams/plain_wrapper.dep
main/streams/plain_wrapper.lo: /sddata/DEV/php/php-8.6.0co/main/streams/plain_wrapper.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/plain_wrapper.c -o main/streams/plain_wrapper.lo  -MMD -MF main/streams/plain_wrapper.dep -MT main/streams/plain_wrapper.lo
-include main/streams/stream_errors.dep
main/streams/stream_errors.lo: /sddata/DEV/php/php-8.6.0co/main/streams/stream_errors.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/stream_errors.c -o main/streams/stream_errors.lo  -MMD -MF main/streams/stream_errors.dep -MT main/streams/stream_errors.lo
-include main/streams/streams.dep
main/streams/streams.lo: /sddata/DEV/php/php-8.6.0co/main/streams/streams.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/streams.c -o main/streams/streams.lo  -MMD -MF main/streams/streams.dep -MT main/streams/streams.lo
-include main/streams/transports.dep
main/streams/transports.lo: /sddata/DEV/php/php-8.6.0co/main/streams/transports.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/transports.c -o main/streams/transports.lo  -MMD -MF main/streams/transports.dep -MT main/streams/transports.lo
-include main/streams/userspace.dep
main/streams/userspace.lo: /sddata/DEV/php/php-8.6.0co/main/streams/userspace.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/userspace.c -o main/streams/userspace.lo  -MMD -MF main/streams/userspace.dep -MT main/streams/userspace.lo
-include main/streams/xp_socket.dep
main/streams/xp_socket.lo: /sddata/DEV/php/php-8.6.0co/main/streams/xp_socket.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/streams/ -I/sddata/DEV/php/php-8.6.0co/main/streams/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c /sddata/DEV/php/php-8.6.0co/main/streams/xp_socket.c -o main/streams/xp_socket.lo  -MMD -MF main/streams/xp_socket.dep -MT main/streams/xp_socket.lo
-include main/internal_functions.dep
main/internal_functions.lo: main/internal_functions.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c main/internal_functions.c -o main/internal_functions.lo  -MMD -MF main/internal_functions.dep -MT main/internal_functions.lo
-include main/internal_functions_cli.dep
main/internal_functions_cli.lo: main/internal_functions_cli.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -Imain/ -I/sddata/DEV/php/php-8.6.0co/main/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -c main/internal_functions_cli.c -o main/internal_functions_cli.lo  -MMD -MF main/internal_functions_cli.dep -MT main/internal_functions_cli.lo
-include Zend/Optimizer/block_pass.dep
Zend/Optimizer/block_pass.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/block_pass.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/block_pass.c -o Zend/Optimizer/block_pass.lo  -MMD -MF Zend/Optimizer/block_pass.dep -MT Zend/Optimizer/block_pass.lo
-include Zend/Optimizer/compact_literals.dep
Zend/Optimizer/compact_literals.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/compact_literals.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/compact_literals.c -o Zend/Optimizer/compact_literals.lo  -MMD -MF Zend/Optimizer/compact_literals.dep -MT Zend/Optimizer/compact_literals.lo
-include Zend/Optimizer/compact_vars.dep
Zend/Optimizer/compact_vars.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/compact_vars.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/compact_vars.c -o Zend/Optimizer/compact_vars.lo  -MMD -MF Zend/Optimizer/compact_vars.dep -MT Zend/Optimizer/compact_vars.lo
-include Zend/Optimizer/dce.dep
Zend/Optimizer/dce.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/dce.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/dce.c -o Zend/Optimizer/dce.lo  -MMD -MF Zend/Optimizer/dce.dep -MT Zend/Optimizer/dce.lo
-include Zend/Optimizer/dfa_pass.dep
Zend/Optimizer/dfa_pass.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/dfa_pass.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/dfa_pass.c -o Zend/Optimizer/dfa_pass.lo  -MMD -MF Zend/Optimizer/dfa_pass.dep -MT Zend/Optimizer/dfa_pass.lo
-include Zend/Optimizer/escape_analysis.dep
Zend/Optimizer/escape_analysis.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/escape_analysis.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/escape_analysis.c -o Zend/Optimizer/escape_analysis.lo  -MMD -MF Zend/Optimizer/escape_analysis.dep -MT Zend/Optimizer/escape_analysis.lo
-include Zend/Optimizer/nop_removal.dep
Zend/Optimizer/nop_removal.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/nop_removal.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/nop_removal.c -o Zend/Optimizer/nop_removal.lo  -MMD -MF Zend/Optimizer/nop_removal.dep -MT Zend/Optimizer/nop_removal.lo
-include Zend/Optimizer/optimize_func_calls.dep
Zend/Optimizer/optimize_func_calls.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/optimize_func_calls.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/optimize_func_calls.c -o Zend/Optimizer/optimize_func_calls.lo  -MMD -MF Zend/Optimizer/optimize_func_calls.dep -MT Zend/Optimizer/optimize_func_calls.lo
-include Zend/Optimizer/optimize_temp_vars_5.dep
Zend/Optimizer/optimize_temp_vars_5.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/optimize_temp_vars_5.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/optimize_temp_vars_5.c -o Zend/Optimizer/optimize_temp_vars_5.lo  -MMD -MF Zend/Optimizer/optimize_temp_vars_5.dep -MT Zend/Optimizer/optimize_temp_vars_5.lo
-include Zend/Optimizer/pass1.dep
Zend/Optimizer/pass1.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/pass1.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/pass1.c -o Zend/Optimizer/pass1.lo  -MMD -MF Zend/Optimizer/pass1.dep -MT Zend/Optimizer/pass1.lo
-include Zend/Optimizer/pass3.dep
Zend/Optimizer/pass3.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/pass3.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/pass3.c -o Zend/Optimizer/pass3.lo  -MMD -MF Zend/Optimizer/pass3.dep -MT Zend/Optimizer/pass3.lo
-include Zend/Optimizer/sccp.dep
Zend/Optimizer/sccp.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/sccp.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/sccp.c -o Zend/Optimizer/sccp.lo  -MMD -MF Zend/Optimizer/sccp.dep -MT Zend/Optimizer/sccp.lo
-include Zend/Optimizer/scdf.dep
Zend/Optimizer/scdf.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/scdf.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/scdf.c -o Zend/Optimizer/scdf.lo  -MMD -MF Zend/Optimizer/scdf.dep -MT Zend/Optimizer/scdf.lo
-include Zend/Optimizer/zend_call_graph.dep
Zend/Optimizer/zend_call_graph.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_call_graph.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_call_graph.c -o Zend/Optimizer/zend_call_graph.lo  -MMD -MF Zend/Optimizer/zend_call_graph.dep -MT Zend/Optimizer/zend_call_graph.lo
-include Zend/Optimizer/zend_cfg.dep
Zend/Optimizer/zend_cfg.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_cfg.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_cfg.c -o Zend/Optimizer/zend_cfg.lo  -MMD -MF Zend/Optimizer/zend_cfg.dep -MT Zend/Optimizer/zend_cfg.lo
-include Zend/Optimizer/zend_dfg.dep
Zend/Optimizer/zend_dfg.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_dfg.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_dfg.c -o Zend/Optimizer/zend_dfg.lo  -MMD -MF Zend/Optimizer/zend_dfg.dep -MT Zend/Optimizer/zend_dfg.lo
-include Zend/Optimizer/zend_dump.dep
Zend/Optimizer/zend_dump.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_dump.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_dump.c -o Zend/Optimizer/zend_dump.lo  -MMD -MF Zend/Optimizer/zend_dump.dep -MT Zend/Optimizer/zend_dump.lo
-include Zend/Optimizer/zend_func_info.dep
Zend/Optimizer/zend_func_info.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_func_info.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_func_info.c -o Zend/Optimizer/zend_func_info.lo  -MMD -MF Zend/Optimizer/zend_func_info.dep -MT Zend/Optimizer/zend_func_info.lo
-include Zend/Optimizer/zend_inference.dep
Zend/Optimizer/zend_inference.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_inference.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_inference.c -o Zend/Optimizer/zend_inference.lo  -MMD -MF Zend/Optimizer/zend_inference.dep -MT Zend/Optimizer/zend_inference.lo
-include Zend/Optimizer/zend_optimizer.dep
Zend/Optimizer/zend_optimizer.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_optimizer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_optimizer.c -o Zend/Optimizer/zend_optimizer.lo  -MMD -MF Zend/Optimizer/zend_optimizer.dep -MT Zend/Optimizer/zend_optimizer.lo
-include Zend/Optimizer/zend_ssa.dep
Zend/Optimizer/zend_ssa.lo: /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_ssa.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/Optimizer/zend_ssa.c -o Zend/Optimizer/zend_ssa.lo  -MMD -MF Zend/Optimizer/zend_ssa.dep -MT Zend/Optimizer/zend_ssa.lo
-include Zend/zend_alloc.dep
Zend/zend_alloc.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_alloc.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_alloc.c -o Zend/zend_alloc.lo  -MMD -MF Zend/zend_alloc.dep -MT Zend/zend_alloc.lo
-include Zend/zend_API.dep
Zend/zend_API.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_API.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_API.c -o Zend/zend_API.lo  -MMD -MF Zend/zend_API.dep -MT Zend/zend_API.lo
-include Zend/zend_ast.dep
Zend/zend_ast.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_ast.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_ast.c -o Zend/zend_ast.lo  -MMD -MF Zend/zend_ast.dep -MT Zend/zend_ast.lo
-include Zend/zend_atomic.dep
Zend/zend_atomic.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_atomic.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_atomic.c -o Zend/zend_atomic.lo  -MMD -MF Zend/zend_atomic.dep -MT Zend/zend_atomic.lo
-include Zend/zend_attributes.dep
Zend/zend_attributes.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_attributes.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_attributes.c -o Zend/zend_attributes.lo  -MMD -MF Zend/zend_attributes.dep -MT Zend/zend_attributes.lo
-include Zend/zend_autoload.dep
Zend/zend_autoload.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_autoload.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_autoload.c -o Zend/zend_autoload.lo  -MMD -MF Zend/zend_autoload.dep -MT Zend/zend_autoload.lo
-include Zend/zend_builtin_functions.dep
Zend/zend_builtin_functions.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_builtin_functions.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_builtin_functions.c -o Zend/zend_builtin_functions.lo  -MMD -MF Zend/zend_builtin_functions.dep -MT Zend/zend_builtin_functions.lo
-include Zend/zend_call_stack.dep
Zend/zend_call_stack.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_call_stack.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_call_stack.c -o Zend/zend_call_stack.lo  -MMD -MF Zend/zend_call_stack.dep -MT Zend/zend_call_stack.lo
-include Zend/zend_closures.dep
Zend/zend_closures.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_closures.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_closures.c -o Zend/zend_closures.lo  -MMD -MF Zend/zend_closures.dep -MT Zend/zend_closures.lo
-include Zend/zend_compile.dep
Zend/zend_compile.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_compile.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_compile.c -o Zend/zend_compile.lo  -MMD -MF Zend/zend_compile.dep -MT Zend/zend_compile.lo
-include Zend/zend_constants.dep
Zend/zend_constants.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_constants.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_constants.c -o Zend/zend_constants.lo  -MMD -MF Zend/zend_constants.dep -MT Zend/zend_constants.lo
-include Zend/zend_cpuinfo.dep
Zend/zend_cpuinfo.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_cpuinfo.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_cpuinfo.c -o Zend/zend_cpuinfo.lo  -MMD -MF Zend/zend_cpuinfo.dep -MT Zend/zend_cpuinfo.lo
-include Zend/zend_default_classes.dep
Zend/zend_default_classes.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_default_classes.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_default_classes.c -o Zend/zend_default_classes.lo  -MMD -MF Zend/zend_default_classes.dep -MT Zend/zend_default_classes.lo
-include Zend/zend_dtrace.dep
Zend/zend_dtrace.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_dtrace.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_dtrace.c -o Zend/zend_dtrace.lo  -MMD -MF Zend/zend_dtrace.dep -MT Zend/zend_dtrace.lo
-include Zend/zend_enum.dep
Zend/zend_enum.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_enum.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_enum.c -o Zend/zend_enum.lo  -MMD -MF Zend/zend_enum.dep -MT Zend/zend_enum.lo
-include Zend/zend_exceptions.dep
Zend/zend_exceptions.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_exceptions.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_exceptions.c -o Zend/zend_exceptions.lo  -MMD -MF Zend/zend_exceptions.dep -MT Zend/zend_exceptions.lo
-include Zend/zend_execute_API.dep
Zend/zend_execute_API.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_execute_API.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_execute_API.c -o Zend/zend_execute_API.lo  -MMD -MF Zend/zend_execute_API.dep -MT Zend/zend_execute_API.lo
-include Zend/zend_execute.dep
Zend/zend_execute.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_execute.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_execute.c -o Zend/zend_execute.lo  -MMD -MF Zend/zend_execute.dep -MT Zend/zend_execute.lo
-include Zend/zend_extensions.dep
Zend/zend_extensions.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_extensions.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_extensions.c -o Zend/zend_extensions.lo  -MMD -MF Zend/zend_extensions.dep -MT Zend/zend_extensions.lo
-include Zend/zend_fibers.dep
Zend/zend_fibers.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_fibers.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_fibers.c -o Zend/zend_fibers.lo  -MMD -MF Zend/zend_fibers.dep -MT Zend/zend_fibers.lo
-include Zend/zend_float.dep
Zend/zend_float.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_float.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_float.c -o Zend/zend_float.lo  -MMD -MF Zend/zend_float.dep -MT Zend/zend_float.lo
-include Zend/zend_frameless_function.dep
Zend/zend_frameless_function.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_frameless_function.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_frameless_function.c -o Zend/zend_frameless_function.lo  -MMD -MF Zend/zend_frameless_function.dep -MT Zend/zend_frameless_function.lo
-include Zend/zend_gc.dep
Zend/zend_gc.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_gc.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_gc.c -o Zend/zend_gc.lo  -MMD -MF Zend/zend_gc.dep -MT Zend/zend_gc.lo
-include Zend/zend_gdb.dep
Zend/zend_gdb.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_gdb.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_gdb.c -o Zend/zend_gdb.lo  -MMD -MF Zend/zend_gdb.dep -MT Zend/zend_gdb.lo
-include Zend/zend_generators.dep
Zend/zend_generators.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_generators.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_generators.c -o Zend/zend_generators.lo  -MMD -MF Zend/zend_generators.dep -MT Zend/zend_generators.lo
-include Zend/zend_hash.dep
Zend/zend_hash.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_hash.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_hash.c -o Zend/zend_hash.lo  -MMD -MF Zend/zend_hash.dep -MT Zend/zend_hash.lo
-include Zend/zend_highlight.dep
Zend/zend_highlight.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_highlight.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_highlight.c -o Zend/zend_highlight.lo  -MMD -MF Zend/zend_highlight.dep -MT Zend/zend_highlight.lo
-include Zend/zend_hrtime.dep
Zend/zend_hrtime.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_hrtime.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_hrtime.c -o Zend/zend_hrtime.lo  -MMD -MF Zend/zend_hrtime.dep -MT Zend/zend_hrtime.lo
-include Zend/zend_inheritance.dep
Zend/zend_inheritance.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_inheritance.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_inheritance.c -o Zend/zend_inheritance.lo  -MMD -MF Zend/zend_inheritance.dep -MT Zend/zend_inheritance.lo
-include Zend/zend_ini_parser.dep
Zend/zend_ini_parser.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_ini_parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_ini_parser.c -o Zend/zend_ini_parser.lo  -MMD -MF Zend/zend_ini_parser.dep -MT Zend/zend_ini_parser.lo
-include Zend/zend_ini_scanner.dep
Zend/zend_ini_scanner.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_ini_scanner.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_ini_scanner.c -o Zend/zend_ini_scanner.lo  -MMD -MF Zend/zend_ini_scanner.dep -MT Zend/zend_ini_scanner.lo
-include Zend/zend_ini.dep
Zend/zend_ini.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_ini.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_ini.c -o Zend/zend_ini.lo  -MMD -MF Zend/zend_ini.dep -MT Zend/zend_ini.lo
-include Zend/zend_interfaces.dep
Zend/zend_interfaces.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_interfaces.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_interfaces.c -o Zend/zend_interfaces.lo  -MMD -MF Zend/zend_interfaces.dep -MT Zend/zend_interfaces.lo
-include Zend/zend_iterators.dep
Zend/zend_iterators.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_iterators.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_iterators.c -o Zend/zend_iterators.lo  -MMD -MF Zend/zend_iterators.dep -MT Zend/zend_iterators.lo
-include Zend/zend_language_parser.dep
Zend/zend_language_parser.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_language_parser.c -o Zend/zend_language_parser.lo  -MMD -MF Zend/zend_language_parser.dep -MT Zend/zend_language_parser.lo
-include Zend/zend_language_scanner.dep
Zend/zend_language_scanner.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_language_scanner.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_language_scanner.c -o Zend/zend_language_scanner.lo  -MMD -MF Zend/zend_language_scanner.dep -MT Zend/zend_language_scanner.lo
-include Zend/zend_lazy_objects.dep
Zend/zend_lazy_objects.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_lazy_objects.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_lazy_objects.c -o Zend/zend_lazy_objects.lo  -MMD -MF Zend/zend_lazy_objects.dep -MT Zend/zend_lazy_objects.lo
-include Zend/zend_list.dep
Zend/zend_list.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_list.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_list.c -o Zend/zend_list.lo  -MMD -MF Zend/zend_list.dep -MT Zend/zend_list.lo
-include Zend/zend_llist.dep
Zend/zend_llist.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_llist.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_llist.c -o Zend/zend_llist.lo  -MMD -MF Zend/zend_llist.dep -MT Zend/zend_llist.lo
-include Zend/zend_max_execution_timer.dep
Zend/zend_max_execution_timer.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_max_execution_timer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_max_execution_timer.c -o Zend/zend_max_execution_timer.lo  -MMD -MF Zend/zend_max_execution_timer.dep -MT Zend/zend_max_execution_timer.lo
-include Zend/zend_multibyte.dep
Zend/zend_multibyte.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_multibyte.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_multibyte.c -o Zend/zend_multibyte.lo  -MMD -MF Zend/zend_multibyte.dep -MT Zend/zend_multibyte.lo
-include Zend/zend_object_handlers.dep
Zend/zend_object_handlers.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_object_handlers.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_object_handlers.c -o Zend/zend_object_handlers.lo  -MMD -MF Zend/zend_object_handlers.dep -MT Zend/zend_object_handlers.lo
-include Zend/zend_objects_API.dep
Zend/zend_objects_API.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_objects_API.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_objects_API.c -o Zend/zend_objects_API.lo  -MMD -MF Zend/zend_objects_API.dep -MT Zend/zend_objects_API.lo
-include Zend/zend_objects.dep
Zend/zend_objects.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_objects.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_objects.c -o Zend/zend_objects.lo  -MMD -MF Zend/zend_objects.dep -MT Zend/zend_objects.lo
-include Zend/zend_observer.dep
Zend/zend_observer.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_observer.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_observer.c -o Zend/zend_observer.lo  -MMD -MF Zend/zend_observer.dep -MT Zend/zend_observer.lo
-include Zend/zend_opcode.dep
Zend/zend_opcode.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_opcode.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_opcode.c -o Zend/zend_opcode.lo  -MMD -MF Zend/zend_opcode.dep -MT Zend/zend_opcode.lo
-include Zend/zend_operators.dep
Zend/zend_operators.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_operators.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_operators.c -o Zend/zend_operators.lo  -MMD -MF Zend/zend_operators.dep -MT Zend/zend_operators.lo
-include Zend/zend_partial.dep
Zend/zend_partial.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_partial.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_partial.c -o Zend/zend_partial.lo  -MMD -MF Zend/zend_partial.dep -MT Zend/zend_partial.lo
-include Zend/zend_property_hooks.dep
Zend/zend_property_hooks.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_property_hooks.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_property_hooks.c -o Zend/zend_property_hooks.lo  -MMD -MF Zend/zend_property_hooks.dep -MT Zend/zend_property_hooks.lo
-include Zend/zend_ptr_stack.dep
Zend/zend_ptr_stack.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_ptr_stack.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_ptr_stack.c -o Zend/zend_ptr_stack.lo  -MMD -MF Zend/zend_ptr_stack.dep -MT Zend/zend_ptr_stack.lo
-include Zend/zend_signal.dep
Zend/zend_signal.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_signal.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_signal.c -o Zend/zend_signal.lo  -MMD -MF Zend/zend_signal.dep -MT Zend/zend_signal.lo
-include Zend/zend_smart_str.dep
Zend/zend_smart_str.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_smart_str.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_smart_str.c -o Zend/zend_smart_str.lo  -MMD -MF Zend/zend_smart_str.dep -MT Zend/zend_smart_str.lo
-include Zend/zend_sort.dep
Zend/zend_sort.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_sort.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_sort.c -o Zend/zend_sort.lo  -MMD -MF Zend/zend_sort.dep -MT Zend/zend_sort.lo
-include Zend/zend_stack.dep
Zend/zend_stack.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_stack.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_stack.c -o Zend/zend_stack.lo  -MMD -MF Zend/zend_stack.dep -MT Zend/zend_stack.lo
-include Zend/zend_stream.dep
Zend/zend_stream.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_stream.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_stream.c -o Zend/zend_stream.lo  -MMD -MF Zend/zend_stream.dep -MT Zend/zend_stream.lo
-include Zend/zend_string.dep
Zend/zend_string.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_string.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_string.c -o Zend/zend_string.lo  -MMD -MF Zend/zend_string.dep -MT Zend/zend_string.lo
-include Zend/zend_strtod.dep
Zend/zend_strtod.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_strtod.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_strtod.c -o Zend/zend_strtod.lo  -MMD -MF Zend/zend_strtod.dep -MT Zend/zend_strtod.lo
-include Zend/zend_system_id.dep
Zend/zend_system_id.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_system_id.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_system_id.c -o Zend/zend_system_id.lo  -MMD -MF Zend/zend_system_id.dep -MT Zend/zend_system_id.lo
-include Zend/zend_variables.dep
Zend/zend_variables.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_variables.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_variables.c -o Zend/zend_variables.lo  -MMD -MF Zend/zend_variables.dep -MT Zend/zend_variables.lo
-include Zend/zend_virtual_cwd.dep
Zend/zend_virtual_cwd.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_virtual_cwd.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_virtual_cwd.c -o Zend/zend_virtual_cwd.lo  -MMD -MF Zend/zend_virtual_cwd.dep -MT Zend/zend_virtual_cwd.lo
-include Zend/zend_vm_opcodes.dep
Zend/zend_vm_opcodes.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_vm_opcodes.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_vm_opcodes.c -o Zend/zend_vm_opcodes.lo  -MMD -MF Zend/zend_vm_opcodes.dep -MT Zend/zend_vm_opcodes.lo
-include Zend/zend_weakrefs.dep
Zend/zend_weakrefs.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend_weakrefs.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend_weakrefs.c -o Zend/zend_weakrefs.lo  -MMD -MF Zend/zend_weakrefs.dep -MT Zend/zend_weakrefs.lo
-include Zend/zend.dep
Zend/zend.lo: /sddata/DEV/php/php-8.6.0co/Zend/zend.c
	$(LIBTOOL) --tag=CC --mode=compile $(CC) -IZend/ -I/sddata/DEV/php/php-8.6.0co/Zend/ $(COMMON_FLAGS) $(CFLAGS_CLEAN) $(EXTRA_CFLAGS) -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -DSHADOW_STACK_SYSCALL=0 -c /sddata/DEV/php/php-8.6.0co/Zend/zend.c -o Zend/zend.lo  -MMD -MF Zend/zend.dep -MT Zend/zend.lo
