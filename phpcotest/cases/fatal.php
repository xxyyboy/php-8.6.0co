<?php
// fatal：请求内致命错误，校验"一个请求崩溃不影响其他请求，worker 存活"。
require __DIR__ . '/_common.php';
$mode = $_GET['mode'] ?? 'exception';
if ($mode === 'exit') { exit(3); }
if ($mode === 'fatal') { undefined_function_call(); }
throw new RuntimeException('boom');
