#!/bin/sh

unset $(env | cut -d= -f1)
export TEST_PHP_EXECUTABLE='/sddata/DEV/php/php-8.6.0co/sapi/cli/php'
export CC='cc -fPIC'
export TEST_PHP_SRCDIR='/sddata/DEV/php/php-8.6.0co'
export CONDA_SHLVL='1'
export NVM_DIR='/root/.nvm'
export LD_LIBRARY_PATH='/usr/local/cuda-13.5/lib64/'
export LS_COLORS='rs=0:di=38;5;33:ln=38;5;51:mh=00:pi=40;38;5;11:so=38;5;13:do=38;5;5:bd=48;5;232;38;5;11:cd=48;5;232;38;5;3:or=48;5;232;38;5;9:mi=01;05;37;41:su=48;5;196;38;5;15:sg=48;5;11;38;5;16:ca=48;5;196;38;5;226:tw=48;5;10;38;5;16:ow=48;5;10;38;5;21:st=48;5;21;38;5;15:ex=38;5;40:*.tar=38;5;9:*.tgz=38;5;9:*.arc=38;5;9:*.arj=38;5;9:*.taz=38;5;9:*.lha=38;5;9:*.lz4=38;5;9:*.lzh=38;5;9:*.lzma=38;5;9:*.tlz=38;5;9:*.txz=38;5;9:*.tzo=38;5;9:*.t7z=38;5;9:*.zip=38;5;9:*.z=38;5;9:*.dz=38;5;9:*.gz=38;5;9:*.lrz=38;5;9:*.lz=38;5;9:*.lzo=38;5;9:*.xz=38;5;9:*.zst=38;5;9:*.tzst=38;5;9:*.bz2=38;5;9:*.bz=38;5;9:*.tbz=38;5;9:*.tbz2=38;5;9:*.tz=38;5;9:*.deb=38;5;9:*.rpm=38;5;9:*.jar=38;5;9:*.war=38;5;9:*.ear=38;5;9:*.sar=38;5;9:*.rar=38;5;9:*.alz=38;5;9:*.ace=38;5;9:*.zoo=38;5;9:*.cpio=38;5;9:*.7z=38;5;9:*.rz=38;5;9:*.cab=38;5;9:*.wim=38;5;9:*.swm=38;5;9:*.dwm=38;5;9:*.esd=38;5;9:*.jpg=38;5;13:*.jpeg=38;5;13:*.mjpg=38;5;13:*.mjpeg=38;5;13:*.gif=38;5;13:*.bmp=38;5;13:*.pbm=38;5;13:*.pgm=38;5;13:*.ppm=38;5;13:*.tga=38;5;13:*.xbm=38;5;13:*.xpm=38;5;13:*.tif=38;5;13:*.tiff=38;5;13:*.png=38;5;13:*.svg=38;5;13:*.svgz=38;5;13:*.mng=38;5;13:*.pcx=38;5;13:*.mov=38;5;13:*.mpg=38;5;13:*.mpeg=38;5;13:*.m2v=38;5;13:*.mkv=38;5;13:*.webm=38;5;13:*.ogm=38;5;13:*.mp4=38;5;13:*.m4v=38;5;13:*.mp4v=38;5;13:*.vob=38;5;13:*.qt=38;5;13:*.nuv=38;5;13:*.wmv=38;5;13:*.asf=38;5;13:*.rm=38;5;13:*.rmvb=38;5;13:*.flc=38;5;13:*.avi=38;5;13:*.fli=38;5;13:*.flv=38;5;13:*.gl=38;5;13:*.dl=38;5;13:*.xcf=38;5;13:*.xwd=38;5;13:*.yuv=38;5;13:*.cgm=38;5;13:*.emf=38;5;13:*.ogv=38;5;13:*.ogx=38;5;13:*.aac=38;5;45:*.au=38;5;45:*.flac=38;5;45:*.m4a=38;5;45:*.mid=38;5;45:*.midi=38;5;45:*.mka=38;5;45:*.mp3=38;5;45:*.mpc=38;5;45:*.ogg=38;5;45:*.ra=38;5;45:*.wav=38;5;45:*.oga=38;5;45:*.opus=38;5;45:*.spx=38;5;45:*.xspf=38;5;45:'
export CONDA_EXE='/data/anaconda3/bin/conda'
export SSH_CONNECTION='30.19.33.59 55439 9.134.66.62 36000'
export MODULES_RUN_QUARANTINE='LD_LIBRARY_PATH LD_PRELOAD'
export LANG='en_US.UTF-8'
export HISTCONTROL='ignoredups'
export HOSTNAME='VM-66-62-tencentos'
export OLDPWD='/sddata/DEV/php'
export MAKE_TERMOUT='/dev/pts/0'
export CONDA_PREFIX='/data/anaconda3'
export _CONDA_EXE='/data/anaconda3/bin/conda'
export MAMBA_EXE='/data/anaconda3/envs/base2/bin/mamba'
export S_COLORS='auto'
export which_declare='declare -f'
export XDG_SESSION_ID='207762'
export MODULES_CMD='/usr/share/Modules/libexec/modulecmd.tcl'
export USER='root'
export GOPATH='/root/go'
export PWD='/sddata/DEV/php/php-8.6.0co'
export HOME='/root'
export GOROOT='/usr/local/go'
export CONDA_PYTHON_EXE='/data/anaconda3/bin/python'
export SSH_CLIENT='30.19.33.59 55439 36000'
export GSETTINGS_SCHEMA_DIR='/data/anaconda3/share/glib-2.0/schemas'
export CONDA_PROMPT_MODIFIER='(base) '
export SSH_TTY='/dev/pts/0'
export MAIL='/var/spool/mail/root'
export _CONDA_ROOT='/data/anaconda3'
export TERM='xterm-256color'
export SHELL='/bin/bash'
export MAMBA_ROOT_PREFIX='/root/.local/share/mamba'
export NVM_BIN='/root/.nvm/versions/node/v18.20.7/bin'
export MAKELEVEL='1'
export SHLVL='2'
export MAKE_TERMERR='/dev/pts/0'
export MANPATH='/root/.nvm/versions/node/v18.20.7/share/man::'
export MODULEPATH='/etc/scl/modulefiles:/usr/share/Modules/modulefiles:/etc/modulefiles:/usr/share/modulefiles'
export LOGNAME='root'
export DBUS_SESSION_BUS_ADDRESS='unix:path=/run/user/0/bus'
export XDG_RUNTIME_DIR='/run/user/0'
export MODULEPATH_modshare='/usr/share/Modules/modulefiles:2:/etc/modulefiles:2:/usr/share/modulefiles:2'
export QT_XCB_GL_INTEGRATION='none'
export PATH='/usr/local/cuda-13.5/bin:/root/.local/bin:/root/.cargo/bin:/root/.bun/bin:/root/.local/bin:/root/.nvm/versions/node/v18.20.7/bin:/data/anaconda3/bin:/data/anaconda3/condabin:/usr/share/Modules/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/root/.ft:/usr/local/go/bin:/root/go/bin:/root/bin:/data/anaconda3/bin/:/sddata/ffmpeg/ffmpeg-4.4-amd64-static/'
export DEBUGINFOD_URLS='https://debuginfod.centos.org/ '
export MODULESHOME='/usr/share/Modules'
export CONDA_DEFAULT_ENV='base'
export NVM_INC='/root/.nvm/versions/node/v18.20.7/include/node'
export HISTSIZE='1000'
export BUN_INSTALL='/root/.bun'
export LESSOPEN='||/usr/bin/lesspipe.sh %s'
export BASH_FUNC_which%%='() {  ( alias;
 eval ${which_declare} ) | /usr/bin/which --tty-only --read-alias --read-functions --show-tilde --show-dot $@
}'
export BASH_FUNC_module%%='() {  _module_raw "$@" 2>&1
}'
export BASH_FUNC__module_raw%%='() {  unset _mlshdbg;
 if [ "${MODULES_SILENT_SHELL_DEBUG:-0}" = '\''1'\'' ]; then
 case "$-" in 
 *v*x*)
 set +vx;
 _mlshdbg='\''vx'\''
 ;;
 *v*)
 set +v;
 _mlshdbg='\''v'\''
 ;;
 *x*)
 set +x;
 _mlshdbg='\''x'\''
 ;;
 *)
 _mlshdbg='\'''\''
 ;;
 esac;
 fi;
 unset _mlre _mlIFS;
 if [ -n "${IFS+x}" ]; then
 _mlIFS=$IFS;
 fi;
 IFS='\'' '\'';
 for _mlv in ${MODULES_RUN_QUARANTINE:-};
 do
 if [ "${_mlv}" = "${_mlv##*[!A-Za-z0-9_]}" -a "${_mlv}" = "${_mlv#[0-9]}" ]; then
 if [ -n "`eval '\''echo ${'\''$_mlv'\''+x}'\''`" ]; then
 _mlre="${_mlre:-}${_mlv}_modquar='\''`eval '\''echo ${'\''$_mlv'\''}'\''`'\'' ";
 fi;
 _mlrv="MODULES_RUNENV_${_mlv}";
 _mlre="${_mlre:-}${_mlv}='\''`eval '\''echo ${'\''$_mlrv'\'':-}'\''`'\'' ";
 fi;
 done;
 if [ -n "${_mlre:-}" ]; then
 eval `eval ${_mlre} /usr/bin/tclsh /usr/share/Modules/libexec/modulecmd.tcl bash '\''"$@"'\''`;
 else
 eval `/usr/bin/tclsh /usr/share/Modules/libexec/modulecmd.tcl bash "$@"`;
 fi;
 _mlstatus=$?;
 if [ -n "${_mlIFS+x}" ]; then
 IFS=$_mlIFS;
 else
 unset IFS;
 fi;
 unset _mlre _mlv _mlrv _mlIFS;
 if [ -n "${_mlshdbg:-}" ]; then
 set -$_mlshdbg;
 fi;
 unset _mlshdbg;
 return $_mlstatus
}'
export BASH_FUNC_switchml%%='() {  typeset swfound=1;
 if [ "${MODULES_USE_COMPAT_VERSION:-0}" = '\''1'\'' ]; then
 typeset swname='\''main'\'';
 if [ -e /usr/share/Modules/libexec/modulecmd.tcl ]; then
 typeset swfound=0;
 unset MODULES_USE_COMPAT_VERSION;
 fi;
 else
 typeset swname='\''compatibility'\'';
 if [ -e /usr/share/Modules/libexec/modulecmd-compat ]; then
 typeset swfound=0;
 MODULES_USE_COMPAT_VERSION=1;
 export MODULES_USE_COMPAT_VERSION;
 fi;
 fi;
 if [ $swfound -eq 0 ]; then
 echo "Switching to Modules $swname version";
 source /usr/share/Modules/init/bash;
 else
 echo "Cannot switch to Modules $swname version, command not found";
 return 1;
 fi
}'
export BASH_FUNC_scl%%='() {  if [ "$1" = "load" -o "$1" = "unload" ]; then
 eval "module $@";
 else
 /usr/bin/scl "$@";
 fi
}'
export BASH_FUNC_ml%%='() {  module ml "$@"
}'
export _='/sddata/DEV/php/php-8.6.0co/sapi/cli/php'
export TEMP='/tmp'
export TEST_PHP_SHARED_CACHE_DIR='/tmp/php-run-tests-b75388053a96aeec'
export SKIP_ONLINE_TESTS='1'
export TEST_PHP_EXECUTABLE_ESCAPED=''\''/sddata/DEV/php/php-8.6.0co/sapi/cli/php'\'''
export TEST_PHP_CGI_EXECUTABLE='/sddata/DEV/php/php-8.6.0co/sapi/cgi/php-cgi'
export TEST_PHP_CGI_EXECUTABLE_ESCAPED=''\''/sddata/DEV/php/php-8.6.0co/sapi/cgi/php-cgi'\'''
export TEST_PHPDBG_EXECUTABLE='/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg'
export TEST_PHPDBG_EXECUTABLE_ESCAPED=''\''/sddata/DEV/php/php-8.6.0co/sapi/phpdbg/phpdbg'\'''
export REDIRECT_STATUS='1'
export PATH_TRANSLATED='/sddata/DEV/php/php-8.6.0co/ext/opcache/tests/opt/verify_return_type.php'
export SCRIPT_FILENAME='/sddata/DEV/php/php-8.6.0co/ext/opcache/tests/opt/verify_return_type.php'
export REQUEST_METHOD='GET'
export TEST_PHP_EXTRA_ARGS=''\''-n'\'' '\''-c'\'' '\''/sddata/DEV/php/php-8.6.0co/tmp-php.ini'\''  -d "opcache.cache_id=worker7" -d "output_handler=" -d "open_basedir=" -d "disable_functions=" -d "output_buffering=Off" -d "error_reporting=30719" -d "fatal_error_backtraces=Off" -d "display_errors=1" -d "display_startup_errors=1" -d "error_include_args=0" -d "log_errors=0" -d "html_errors=0" -d "track_errors=0" -d "report_zend_debug=0" -d "docref_root=" -d "docref_ext=.html" -d "error_prepend_string=" -d "error_append_string=" -d "auto_prepend_file=" -d "auto_append_file=" -d "ignore_repeated_errors=0" -d "precision=14" -d "serialize_precision=-1" -d "memory_limit=128M" -d "opcache.fast_shutdown=0" -d "opcache.file_update_protection=0" -d "opcache.revalidate_freq=0" -d "opcache.jit_hot_loop=1" -d "opcache.jit_hot_func=1" -d "opcache.jit_hot_return=1" -d "opcache.jit_hot_side_exit=1" -d "opcache.jit_max_root_traces=100000" -d "opcache.jit_max_side_traces=100000" -d "opcache.jit_max_exit_counters=100000" -d "opcache.protect_memory=1" -d "zend.assertions=1" -d "zend.exception_ignore_args=0" -d "zend.exception_string_param_max_len=15" -d "short_open_tag=0" -d "date.timezone=UTC" -d "extension_dir=/sddata/DEV/php/php-8.6.0co/modules/" -d "session.auto_start=0" -d "zlib.output_compression=Off" -d "opcache.enable=1" -d "opcache.enable_cli=1" -d "opcache.optimization_level=-1" -d "opcache.opt_debug_level=0x20000" -d "opcache.preload="'

case "$1" in
"gdb")
    shift
    exec gdb -ex 'unset environment LINES' -ex 'unset environment COLUMNS' "$@" --args '/sddata/DEV/php/php-8.6.0co/sapi/cli/php' '-n' '-c' '/sddata/DEV/php/php-8.6.0co/tmp-php.ini' '-d' 'opcache.cache_id=worker7' '-d' 'output_handler=' '-d' 'open_basedir=' '-d' 'disable_functions=' '-d' 'output_buffering=Off' '-d' 'error_reporting=30719' '-d' 'fatal_error_backtraces=Off' '-d' 'display_errors=1' '-d' 'display_startup_errors=1' '-d' 'error_include_args=0' '-d' 'log_errors=0' '-d' 'html_errors=0' '-d' 'track_errors=0' '-d' 'report_zend_debug=0' '-d' 'docref_root=' '-d' 'docref_ext=.html' '-d' 'error_prepend_string=' '-d' 'error_append_string=' '-d' 'auto_prepend_file=' '-d' 'auto_append_file=' '-d' 'ignore_repeated_errors=0' '-d' 'precision=14' '-d' 'serialize_precision=-1' '-d' 'memory_limit=128M' '-d' 'opcache.fast_shutdown=0' '-d' 'opcache.file_update_protection=0' '-d' 'opcache.revalidate_freq=0' '-d' 'opcache.jit_hot_loop=1' '-d' 'opcache.jit_hot_func=1' '-d' 'opcache.jit_hot_return=1' '-d' 'opcache.jit_hot_side_exit=1' '-d' 'opcache.jit_max_root_traces=100000' '-d' 'opcache.jit_max_side_traces=100000' '-d' 'opcache.jit_max_exit_counters=100000' '-d' 'opcache.protect_memory=1' '-d' 'zend.assertions=1' '-d' 'zend.exception_ignore_args=0' '-d' 'zend.exception_string_param_max_len=15' '-d' 'short_open_tag=0' '-d' 'date.timezone=UTC' '-d' 'extension_dir=/sddata/DEV/php/php-8.6.0co/modules/' '-d' 'session.auto_start=0' '-d' 'zlib.output_compression=Off' '-d' 'opcache.enable=1' '-d' 'opcache.enable_cli=1' '-d' 'opcache.optimization_level=-1' '-d' 'opcache.opt_debug_level=0x20000' '-d' 'opcache.preload=' '-f' '/sddata/DEV/php/php-8.6.0co/ext/opcache/tests/opt/verify_return_type.php' 2>&1
    ;;
"lldb")
    shift
    exec lldb "$@" -- '/sddata/DEV/php/php-8.6.0co/sapi/cli/php' '-n' '-c' '/sddata/DEV/php/php-8.6.0co/tmp-php.ini' '-d' 'opcache.cache_id=worker7' '-d' 'output_handler=' '-d' 'open_basedir=' '-d' 'disable_functions=' '-d' 'output_buffering=Off' '-d' 'error_reporting=30719' '-d' 'fatal_error_backtraces=Off' '-d' 'display_errors=1' '-d' 'display_startup_errors=1' '-d' 'error_include_args=0' '-d' 'log_errors=0' '-d' 'html_errors=0' '-d' 'track_errors=0' '-d' 'report_zend_debug=0' '-d' 'docref_root=' '-d' 'docref_ext=.html' '-d' 'error_prepend_string=' '-d' 'error_append_string=' '-d' 'auto_prepend_file=' '-d' 'auto_append_file=' '-d' 'ignore_repeated_errors=0' '-d' 'precision=14' '-d' 'serialize_precision=-1' '-d' 'memory_limit=128M' '-d' 'opcache.fast_shutdown=0' '-d' 'opcache.file_update_protection=0' '-d' 'opcache.revalidate_freq=0' '-d' 'opcache.jit_hot_loop=1' '-d' 'opcache.jit_hot_func=1' '-d' 'opcache.jit_hot_return=1' '-d' 'opcache.jit_hot_side_exit=1' '-d' 'opcache.jit_max_root_traces=100000' '-d' 'opcache.jit_max_side_traces=100000' '-d' 'opcache.jit_max_exit_counters=100000' '-d' 'opcache.protect_memory=1' '-d' 'zend.assertions=1' '-d' 'zend.exception_ignore_args=0' '-d' 'zend.exception_string_param_max_len=15' '-d' 'short_open_tag=0' '-d' 'date.timezone=UTC' '-d' 'extension_dir=/sddata/DEV/php/php-8.6.0co/modules/' '-d' 'session.auto_start=0' '-d' 'zlib.output_compression=Off' '-d' 'opcache.enable=1' '-d' 'opcache.enable_cli=1' '-d' 'opcache.optimization_level=-1' '-d' 'opcache.opt_debug_level=0x20000' '-d' 'opcache.preload=' '-f' '/sddata/DEV/php/php-8.6.0co/ext/opcache/tests/opt/verify_return_type.php' 2>&1
    ;;
"valgrind")
    export USE_ZEND_ALLOC=0
    shift
    exec valgrind "$@" '/sddata/DEV/php/php-8.6.0co/sapi/cli/php' '-n' '-c' '/sddata/DEV/php/php-8.6.0co/tmp-php.ini' '-d' 'opcache.cache_id=worker7' '-d' 'output_handler=' '-d' 'open_basedir=' '-d' 'disable_functions=' '-d' 'output_buffering=Off' '-d' 'error_reporting=30719' '-d' 'fatal_error_backtraces=Off' '-d' 'display_errors=1' '-d' 'display_startup_errors=1' '-d' 'error_include_args=0' '-d' 'log_errors=0' '-d' 'html_errors=0' '-d' 'track_errors=0' '-d' 'report_zend_debug=0' '-d' 'docref_root=' '-d' 'docref_ext=.html' '-d' 'error_prepend_string=' '-d' 'error_append_string=' '-d' 'auto_prepend_file=' '-d' 'auto_append_file=' '-d' 'ignore_repeated_errors=0' '-d' 'precision=14' '-d' 'serialize_precision=-1' '-d' 'memory_limit=128M' '-d' 'opcache.fast_shutdown=0' '-d' 'opcache.file_update_protection=0' '-d' 'opcache.revalidate_freq=0' '-d' 'opcache.jit_hot_loop=1' '-d' 'opcache.jit_hot_func=1' '-d' 'opcache.jit_hot_return=1' '-d' 'opcache.jit_hot_side_exit=1' '-d' 'opcache.jit_max_root_traces=100000' '-d' 'opcache.jit_max_side_traces=100000' '-d' 'opcache.jit_max_exit_counters=100000' '-d' 'opcache.protect_memory=1' '-d' 'zend.assertions=1' '-d' 'zend.exception_ignore_args=0' '-d' 'zend.exception_string_param_max_len=15' '-d' 'short_open_tag=0' '-d' 'date.timezone=UTC' '-d' 'extension_dir=/sddata/DEV/php/php-8.6.0co/modules/' '-d' 'session.auto_start=0' '-d' 'zlib.output_compression=Off' '-d' 'opcache.enable=1' '-d' 'opcache.enable_cli=1' '-d' 'opcache.optimization_level=-1' '-d' 'opcache.opt_debug_level=0x20000' '-d' 'opcache.preload=' '-f' '/sddata/DEV/php/php-8.6.0co/ext/opcache/tests/opt/verify_return_type.php' 2>&1
    ;;
"strace")
    shift
    exec strace "$@" '/sddata/DEV/php/php-8.6.0co/sapi/cli/php' '-n' '-c' '/sddata/DEV/php/php-8.6.0co/tmp-php.ini' '-d' 'opcache.cache_id=worker7' '-d' 'output_handler=' '-d' 'open_basedir=' '-d' 'disable_functions=' '-d' 'output_buffering=Off' '-d' 'error_reporting=30719' '-d' 'fatal_error_backtraces=Off' '-d' 'display_errors=1' '-d' 'display_startup_errors=1' '-d' 'error_include_args=0' '-d' 'log_errors=0' '-d' 'html_errors=0' '-d' 'track_errors=0' '-d' 'report_zend_debug=0' '-d' 'docref_root=' '-d' 'docref_ext=.html' '-d' 'error_prepend_string=' '-d' 'error_append_string=' '-d' 'auto_prepend_file=' '-d' 'auto_append_file=' '-d' 'ignore_repeated_errors=0' '-d' 'precision=14' '-d' 'serialize_precision=-1' '-d' 'memory_limit=128M' '-d' 'opcache.fast_shutdown=0' '-d' 'opcache.file_update_protection=0' '-d' 'opcache.revalidate_freq=0' '-d' 'opcache.jit_hot_loop=1' '-d' 'opcache.jit_hot_func=1' '-d' 'opcache.jit_hot_return=1' '-d' 'opcache.jit_hot_side_exit=1' '-d' 'opcache.jit_max_root_traces=100000' '-d' 'opcache.jit_max_side_traces=100000' '-d' 'opcache.jit_max_exit_counters=100000' '-d' 'opcache.protect_memory=1' '-d' 'zend.assertions=1' '-d' 'zend.exception_ignore_args=0' '-d' 'zend.exception_string_param_max_len=15' '-d' 'short_open_tag=0' '-d' 'date.timezone=UTC' '-d' 'extension_dir=/sddata/DEV/php/php-8.6.0co/modules/' '-d' 'session.auto_start=0' '-d' 'zlib.output_compression=Off' '-d' 'opcache.enable=1' '-d' 'opcache.enable_cli=1' '-d' 'opcache.optimization_level=-1' '-d' 'opcache.opt_debug_level=0x20000' '-d' 'opcache.preload=' '-f' '/sddata/DEV/php/php-8.6.0co/ext/opcache/tests/opt/verify_return_type.php' 2>&1
    ;;
"rr")
    exec rr record $2 '/sddata/DEV/php/php-8.6.0co/sapi/cli/php' '-n' '-c' '/sddata/DEV/php/php-8.6.0co/tmp-php.ini' '-d' 'opcache.cache_id=worker7' '-d' 'output_handler=' '-d' 'open_basedir=' '-d' 'disable_functions=' '-d' 'output_buffering=Off' '-d' 'error_reporting=30719' '-d' 'fatal_error_backtraces=Off' '-d' 'display_errors=1' '-d' 'display_startup_errors=1' '-d' 'error_include_args=0' '-d' 'log_errors=0' '-d' 'html_errors=0' '-d' 'track_errors=0' '-d' 'report_zend_debug=0' '-d' 'docref_root=' '-d' 'docref_ext=.html' '-d' 'error_prepend_string=' '-d' 'error_append_string=' '-d' 'auto_prepend_file=' '-d' 'auto_append_file=' '-d' 'ignore_repeated_errors=0' '-d' 'precision=14' '-d' 'serialize_precision=-1' '-d' 'memory_limit=128M' '-d' 'opcache.fast_shutdown=0' '-d' 'opcache.file_update_protection=0' '-d' 'opcache.revalidate_freq=0' '-d' 'opcache.jit_hot_loop=1' '-d' 'opcache.jit_hot_func=1' '-d' 'opcache.jit_hot_return=1' '-d' 'opcache.jit_hot_side_exit=1' '-d' 'opcache.jit_max_root_traces=100000' '-d' 'opcache.jit_max_side_traces=100000' '-d' 'opcache.jit_max_exit_counters=100000' '-d' 'opcache.protect_memory=1' '-d' 'zend.assertions=1' '-d' 'zend.exception_ignore_args=0' '-d' 'zend.exception_string_param_max_len=15' '-d' 'short_open_tag=0' '-d' 'date.timezone=UTC' '-d' 'extension_dir=/sddata/DEV/php/php-8.6.0co/modules/' '-d' 'session.auto_start=0' '-d' 'zlib.output_compression=Off' '-d' 'opcache.enable=1' '-d' 'opcache.enable_cli=1' '-d' 'opcache.optimization_level=-1' '-d' 'opcache.opt_debug_level=0x20000' '-d' 'opcache.preload=' '-f' '/sddata/DEV/php/php-8.6.0co/ext/opcache/tests/opt/verify_return_type.php' 2>&1
    ;;
*)
    exec '/sddata/DEV/php/php-8.6.0co/sapi/cli/php' '-n' '-c' '/sddata/DEV/php/php-8.6.0co/tmp-php.ini' '-d' 'opcache.cache_id=worker7' '-d' 'output_handler=' '-d' 'open_basedir=' '-d' 'disable_functions=' '-d' 'output_buffering=Off' '-d' 'error_reporting=30719' '-d' 'fatal_error_backtraces=Off' '-d' 'display_errors=1' '-d' 'display_startup_errors=1' '-d' 'error_include_args=0' '-d' 'log_errors=0' '-d' 'html_errors=0' '-d' 'track_errors=0' '-d' 'report_zend_debug=0' '-d' 'docref_root=' '-d' 'docref_ext=.html' '-d' 'error_prepend_string=' '-d' 'error_append_string=' '-d' 'auto_prepend_file=' '-d' 'auto_append_file=' '-d' 'ignore_repeated_errors=0' '-d' 'precision=14' '-d' 'serialize_precision=-1' '-d' 'memory_limit=128M' '-d' 'opcache.fast_shutdown=0' '-d' 'opcache.file_update_protection=0' '-d' 'opcache.revalidate_freq=0' '-d' 'opcache.jit_hot_loop=1' '-d' 'opcache.jit_hot_func=1' '-d' 'opcache.jit_hot_return=1' '-d' 'opcache.jit_hot_side_exit=1' '-d' 'opcache.jit_max_root_traces=100000' '-d' 'opcache.jit_max_side_traces=100000' '-d' 'opcache.jit_max_exit_counters=100000' '-d' 'opcache.protect_memory=1' '-d' 'zend.assertions=1' '-d' 'zend.exception_ignore_args=0' '-d' 'zend.exception_string_param_max_len=15' '-d' 'short_open_tag=0' '-d' 'date.timezone=UTC' '-d' 'extension_dir=/sddata/DEV/php/php-8.6.0co/modules/' '-d' 'session.auto_start=0' '-d' 'zlib.output_compression=Off' '-d' 'opcache.enable=1' '-d' 'opcache.enable_cli=1' '-d' 'opcache.optimization_level=-1' '-d' 'opcache.opt_debug_level=0x20000' '-d' 'opcache.preload=' '-f' '/sddata/DEV/php/php-8.6.0co/ext/opcache/tests/opt/verify_return_type.php' 2>&1
    ;;
esac