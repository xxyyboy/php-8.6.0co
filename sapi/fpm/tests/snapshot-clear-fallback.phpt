--TEST--
FPM: snapshot clear fallback selftest in debug builds
--SKIPIF--
<?php
include "skipif.inc";
if (!PHP_DEBUG) {
    die('skip requires a debug build');
}
?>
--FILE--
<?php
require_once "tester.inc";

$fpm = FPM\Tester::findExecutable();
if (!$fpm) {
    throw new RuntimeException('php-fpm executable not found');
}

if (PHP_OS_FAMILY === 'Darwin') {
    $probe = <<<C
#include <sys/mman.h>
#ifdef MADV_REMOVE
#error MADV_REMOVE is unexpectedly defined by the macOS system header
#endif
int main(void) { return 0; }
C;
    $descriptors = [
        0 => ['pipe', 'r'],
        1 => ['pipe', 'w'],
        2 => ['pipe', 'w'],
    ];
    $process = proc_open(['xcrun', 'clang', '-x', 'c', '-fsyntax-only', '-'], $descriptors, $pipes);
    if (!is_resource($process)) {
        throw new RuntimeException('unable to run the macOS system-header probe');
    }
    fwrite($pipes[0], $probe);
    fclose($pipes[0]);
    $probeStdout = stream_get_contents($pipes[1]);
    $probeStderr = stream_get_contents($pipes[2]);
    fclose($pipes[1]);
    fclose($pipes[2]);
    $probeStatus = proc_close($process);
    if ($probeStatus !== 0) {
        throw new RuntimeException("MADV_REMOVE absence probe failed: $probeStdout$probeStderr");
    }
}

putenv('PHP_FPM_SNAPSHOT_CLEAR_SELFTEST=1');
$descriptors = [
    0 => ['pipe', 'r'],
    1 => ['pipe', 'w'],
    2 => ['pipe', 'w'],
];
$process = proc_open([$fpm, '-n'], $descriptors, $pipes);
putenv('PHP_FPM_SNAPSHOT_CLEAR_SELFTEST');
if (!is_resource($process)) {
    throw new RuntimeException('unable to run php-fpm snapshot clear fallback selftest');
}
fclose($pipes[0]);
$fpmStdout = stream_get_contents($pipes[1]);
$fpmStderr = stream_get_contents($pipes[2]);
fclose($pipes[1]);
fclose($pipes[2]);
$fpmStatus = proc_close($process);
if ($fpmStatus !== 0) {
    throw new RuntimeException("php-fpm fallback selftest failed with status $fpmStatus: $fpmStdout$fpmStderr");
}
if (substr_count($fpmStderr, '[PASS] snapshot clear failure fallback check ') !== 6
    || !str_contains($fpmStderr, 'snapshot_clear_checks=6 fails=0')) {
    throw new RuntimeException("php-fpm fallback selftest did not report all checks: $fpmStdout$fpmStderr");
}
echo "PASS\n";
?>
--EXPECT--
PASS
