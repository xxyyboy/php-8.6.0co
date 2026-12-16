<?php
// session：session_start 加写入，同一 sid 复用。session 文件锁是并发 FPM 的死锁高危点。
// 参数 sid（固定则所有请求争用同一把锁）、hold（持锁期间 usleep 的 ms，模拟持锁做 IO）。
require __DIR__ . '/_common.php';
$sid = preg_replace('/[^a-z0-9]/i', '', $_GET['sid'] ?? 'shared');
$hold = (int)($_GET['hold'] ?? 50);
session_save_path(getenv('SESSION_DIR') ?: '/tmp/phpco_sess');
@mkdir(session_save_path(), 0777, true);
session_id($sid);
session_start();
$_SESSION['n'] = ($_SESSION['n'] ?? 0) + 1;
usleep($hold * 1000);
$n = $_SESSION['n'];
session_write_close();
out(['case' => 'session', 'sid' => $sid, 'hold' => $hold, 'n' => $n]);
