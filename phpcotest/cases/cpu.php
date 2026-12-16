<?php
// cpu：纯计算，约 16ms/请求。协程是协作式的，CPU 型不应有收益，也不应明显退化。
require __DIR__ . '/_common.php';
$n = (int)($_GET['n'] ?? 100000);
$h = 'x';
for ($i = 0; $i < $n; $i++) { $h = md5($h); }
out(['case' => 'cpu', 'n' => $n, 'h' => substr($h, 0, 8)]);
