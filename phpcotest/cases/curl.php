<?php
// curl：curl_exec 访问延迟上游。阻塞发生在 libcurl.so 内部，只能靠符号劫持覆盖。
require __DIR__ . '/_common.php';
$ms = (int)($_GET['ms'] ?? 200);
$c = curl_init(upstream("/delay?ms=$ms"));
curl_setopt_array($c, [CURLOPT_RETURNTRANSFER => true, CURLOPT_TIMEOUT => 20, CURLOPT_NOSIGNAL => true]);
$body = curl_exec($c);
$err = curl_errno($c);
out(['case' => 'curl', 'ms' => $ms, 'bytes' => is_string($body) ? strlen($body) : -1, 'err' => $err]);
