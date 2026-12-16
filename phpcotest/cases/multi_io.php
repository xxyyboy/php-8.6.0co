<?php
// multi_io：同一请求内串行调用 3 次上游（各 ms）。协程化后单请求内仍是串行，
// 用来衡量"请求内串行 IO"在多请求并发下的收益（FPM 并发），而不是请求内并行。
require __DIR__ . '/_common.php';
$ms = (int)($_GET['ms'] ?? 100);
$tot = 0;
for ($i = 0; $i < 3; $i++) {
    $c = curl_init(upstream("/delay?ms=$ms"));
    curl_setopt_array($c, [CURLOPT_RETURNTRANSFER => true, CURLOPT_TIMEOUT => 20, CURLOPT_NOSIGNAL => true]);
    $b = curl_exec($c);
    $tot += is_string($b) ? strlen($b) : 0;
}
out(['case' => 'multi_io', 'ms' => $ms, 'calls' => 3, 'bytes' => $tot]);
