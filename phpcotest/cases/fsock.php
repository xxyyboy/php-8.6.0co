<?php
// fsock：fsockopen + fwrite + fread，手写 HTTP/1.0。覆盖 connect/send/recv。
require __DIR__ . '/_common.php';
$ms = (int)($_GET['ms'] ?? 200);
$h = getenv('UPSTREAM_HOST') ?: '127.0.0.1';
$p = (int)(getenv('UPSTREAM_PORT') ?: 18766);
$f = fsockopen($h, $p, $en, $es, 10);
$n = -1;
if ($f) {
    stream_set_timeout($f, 20);
    fwrite($f, "GET /delay?ms=$ms HTTP/1.0\r\nHost: x\r\n\r\n");
    $b = '';
    while (!feof($f)) { $b .= fread($f, 8192); }
    fclose($f);
    $n = strlen($b);
}
out(['case' => 'fsock', 'ms' => $ms, 'bytes' => $n]);
