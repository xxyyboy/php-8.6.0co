<?php
// dns：按主机名连接，触发 getaddrinfo。第一版 DNS 不协程化，用来量化其代价。
require __DIR__ . '/_common.php';
$ms = (int)($_GET['ms'] ?? 50);
$t = microtime(true);
$ip = gethostbyname('localhost');
$resolve_ms = round((microtime(true) - $t) * 1000, 2);
$b = @file_get_contents("http://localhost:" . (getenv('UPSTREAM_PORT') ?: '18766') . "/delay?ms=$ms");
out(['case' => 'dns', 'ms' => $ms, 'ip' => $ip, 'resolve_ms' => $resolve_ms, 'bytes' => $b === false ? -1 : strlen($b)]);
