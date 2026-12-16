<?php
// 公共工具：所有 case 脚本都 require 本文件。被测逻辑是普通同步写法，不含任何协程 API。
// 上游服务地址由 FPM 的 env（或默认值）给出。
function upstream(string $path): string {
    $h = getenv('UPSTREAM_HOST') ?: '127.0.0.1';
    $p = getenv('UPSTREAM_PORT') ?: '18766';
    return "http://$h:$p$path";
}
function out(array $r): void {
    $r['pid'] = getmypid();
    $r['sapi'] = PHP_SAPI;
    $r['zts'] = PHP_ZTS;
    header('Content-Type: application/json');
    echo json_encode($r), "\n";
}
