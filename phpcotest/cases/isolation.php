<?php
// isolation：校验并发请求之间的全局状态不串。每个请求写入自己的标记，
// 经过一次 IO 让出后读回，再核对静态变量、全局变量、常量、$_GET、ini_set。
require __DIR__ . '/_common.php';
$id = $_GET['id'] ?? 'none';
$ms = (int)($_GET['ms'] ?? 100);

function counter() { static $n = 0; return ++$n; }

$GLOBALS['mark'] = $id;
counter();
ini_set('precision', (string)(10 + ((int)$id % 5)));
$want_precision = ini_get('precision');
$_SERVER['X_MARK'] = $id;
$arr = [];
for ($i = 0; $i < 1000; $i++) { $arr[] = $id . ':' . $i; }

$c = curl_init(upstream("/delay?ms=$ms"));
curl_setopt_array($c, [CURLOPT_RETURNTRANSFER => true, CURLOPT_TIMEOUT => 20, CURLOPT_NOSIGNAL => true]);
curl_exec($c);

$ok = $GLOBALS['mark'] === $id
    && counter() === 2
    && ini_get('precision') === $want_precision
    && ($_SERVER['X_MARK'] ?? '') === $id
    && ($_GET['id'] ?? '') === $id
    && $arr[999] === $id . ':999';
out(['case' => 'isolation', 'id' => $id, 'ok' => $ok, 'precision' => ini_get('precision')]);
