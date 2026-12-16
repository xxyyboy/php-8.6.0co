<?php
// mixed：先 CPU 约 8ms，再 IO ms，再 CPU 约 8ms。贴近真实业务的比例。
require __DIR__ . '/_common.php';
$ms = (int)($_GET['ms'] ?? 100);
$h = 'x';
for ($i = 0; $i < 50000; $i++) { $h = md5($h); }
$c = curl_init(upstream("/delay?ms=$ms"));
curl_setopt_array($c, [CURLOPT_RETURNTRANSFER => true, CURLOPT_TIMEOUT => 20, CURLOPT_NOSIGNAL => true]);
$b = curl_exec($c);
for ($i = 0; $i < 50000; $i++) { $h = md5($h); }
out(['case' => 'mixed', 'ms' => $ms, 'bytes' => is_string($b) ? strlen($b) : -1, 'h' => substr($h, 0, 8)]);
