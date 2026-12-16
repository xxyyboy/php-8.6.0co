<?php
// http_stream：file_get_contents 走 PHP 流层（php_pollfd_for + recv）。
require __DIR__ . '/_common.php';
$ms = (int)($_GET['ms'] ?? 200);
$ctx = stream_context_create(['http' => ['timeout' => 20]]);
$body = @file_get_contents(upstream("/delay?ms=$ms"), false, $ctx);
out(['case' => 'http_stream', 'ms' => $ms, 'bytes' => $body === false ? -1 : strlen($body)]);
