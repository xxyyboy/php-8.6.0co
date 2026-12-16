<?php
// sleep：纯定时等待。劫持 sleep/usleep 后应当并发。参数 ms（默认 200）。
require __DIR__ . '/_common.php';
function fpm_parallel_slowlog_alpha()
{
    for ($i = 0; $i < 120; $i++) {
        usleep(50000);
    }
}
function fpm_parallel_slowlog_beta()
{
    for ($i = 0; $i < 120; $i++) {
        usleep(50000);
    }
}
$ms = (int)($_GET['ms'] ?? 200);
$timeLimit = (int)($_GET['time_limit'] ?? 0);
if ($timeLimit > 0) {
    set_time_limit($timeLimit);
}
if (($_GET['fpm_trace'] ?? '') === 'parallel-alpha') {
    fpm_parallel_slowlog_alpha();
} elseif (($_GET['fpm_trace'] ?? '') === 'parallel-beta') {
    fpm_parallel_slowlog_beta();
} elseif (($_GET['fpm_trace'] ?? '') === 'loop') {
    for ($i = 0; $i < 60; $i++) {
        usleep(50000);
    }
} elseif (($_GET['fpm_trace'] ?? '') === 'terminate-loop') {
    $GLOBALS['fpm_terminate_destructor'] = new class {
        public function __destruct()
        {
            echo 'FPM_COOPERATIVE_TERMINATE_DESTRUCTOR';
        }
    };
    register_shutdown_function(static function () {
        echo 'FPM_COOPERATIVE_TERMINATE_SHUTDOWN';
    });
    try {
        for ($i = 0; $i < 60; $i++) {
            usleep(50000);
        }
    } catch (Throwable $error) {
        echo 'FPM_COOPERATIVE_TERMINATE_CAUGHT';
    } finally {
        echo 'FPM_COOPERATIVE_TERMINATE_FINALLY';
    }
} elseif (($_GET['fpm_trace'] ?? '') === 'terminate-sleep') {
    $GLOBALS['fpm_terminate_destructor'] = new class {
        public function __destruct()
        {
            echo 'FPM_COOPERATIVE_TERMINATE_DESTRUCTOR';
        }
    };
    register_shutdown_function(static function () {
        echo 'FPM_COOPERATIVE_TERMINATE_SHUTDOWN';
    });
    try {
        usleep(30000000);
    } catch (Throwable $error) {
        echo 'FPM_COOPERATIVE_TERMINATE_CAUGHT';
    } finally {
        echo 'FPM_COOPERATIVE_TERMINATE_FINALLY';
    }
} elseif (($_GET['fpm_trace'] ?? '') === 'terminate-shutdown-throw') {
    set_exception_handler(static function (Throwable $error) {
        echo 'FPM_TERMINATE_SHUTDOWN_EXCEPTION_HANDLED';
    });
    register_shutdown_function(static function () {
        echo 'FPM_TERMINATE_SHUTDOWN_THROW';
        throw new RuntimeException('shutdown handler exception');
    });
    register_shutdown_function(static function () {
        echo 'FPM_TERMINATE_SHUTDOWN_AFTER_THROW';
    });
    for ($i = 0; $i < 60; $i++) {
        usleep(50000);
    }
} elseif (($_GET['fpm_trace'] ?? '') === 'terminate-destructor-throw') {
    set_exception_handler(static function (Throwable $error) {
        echo 'FPM_TERMINATE_DESTRUCTOR_EXCEPTION_HANDLED';
    });
    $GLOBALS['fpm_terminate_throwing_destructor'] = new class {
        public function __destruct()
        {
            echo 'FPM_TERMINATE_DESTRUCTOR_THROW';
            throw new RuntimeException('destructor failure');
        }
    };
    register_shutdown_function(static function () {
        echo 'FPM_TERMINATE_SHUTDOWN_BEFORE_DESTRUCTOR';
    });
    for ($i = 0; $i < 60; $i++) {
        usleep(50000);
    }
} elseif (($_GET['fpm_trace'] ?? '') === 'terminate-catch-bailout') {
    $caught = zend_test_catch_bailout(static function () {
        for ($i = 0; $i < 60; $i++) {
            usleep(50000);
        }
    });
    echo $caught ? 'FPM_TERMINATE_BAILOUT_CAUGHT_BY_EXTENSION' : 'FPM_TERMINATE_BAILOUT_NOT_CAUGHT';
    echo 'FPM_TERMINATE_AFTER_EXTENSION_CATCH';
} elseif (($_GET['fpm_trace'] ?? '') === 'request-cpu-status') {
    register_shutdown_function(static function () {
        usleep(1200000);
        error_log('FPM_REQUEST_CPU_SHUTDOWN_DONE');
    });
    $spin = 0;
    $deadline = hrtime(true) + 250_000_000;
    while (hrtime(true) < $deadline) {
        $spin++;
    }
    out(['case' => 'request-cpu-status', 'ms' => $ms]);
    fastcgi_finish_request();
    return;
} elseif (($_GET['fpm_trace'] ?? '') === 'fastcgi-finished') {
    out(['case' => 'fastcgi-finished', 'ms' => $ms]);
    fastcgi_finish_request();
    for ($i = 0; $i < 60; $i++) {
        usleep(50000);
    }
    error_log('FPM_FASTCGI_FINISHED_CONTINUATION_DONE');
    return;
} elseif (($_GET['fpm_trace'] ?? '') === 'terminate-finished') {
    register_shutdown_function(static function () {
        for ($i = 0; $i < 60; $i++) {
            usleep(50000);
        }
        echo 'FPM_TRACK_FINISHED_SHUTDOWN_DONE';
    });
} elseif (($_GET['fpm_trace'] ?? '') === 'spin') {
    $spin = 0;
    $deadline = hrtime(true) + 4_000_000_000;
    while (hrtime(true) < $deadline) {
        $spin++;
    }
} elseif (($_GET['fpm_trace'] ?? '') === 'body-read') {
    register_shutdown_function(static function () {
        echo 'FPM_COOPERATIVE_BODY_READ_SHUTDOWN';
    });
    $body = file_get_contents('php://input');
    echo 'FPM_COOPERATIVE_BODY_READ_RETURNED:' . strlen((string) $body);
} else {
    if (($_GET['outbound_port'] ?? '') !== '') {
        // An outbound client socket before waiting. Its fd number is the one the FPM listener was dup()ed from
        // before the scheduler started; the worker must still accept and serve the next connection afterwards.
        $outbound = @stream_socket_client('tcp://127.0.0.1:' . (int) $_GET['outbound_port'], $outbound_errno, $outbound_error, 2);
    }
    usleep($ms * 1000);
}
out(['case' => 'sleep', 'ms' => $ms]);
