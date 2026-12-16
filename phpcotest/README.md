# phpcotest：协程 PHP 的性能与正确性测试

本目录包含 FPM 集成、C 层回归和性能基准。`results/` 中的原版 8.6.0（ZTS）报告是历史性能基线，不代表当前协程版的结果。协程版本支持每个 worker 配置 1 或 2 个连接协程；运行记录和待验证范围见 [checklist.md](../checklist.md)。

`test_chain_identity.py` 是链路一致性测试：同一个 worker 里 A、B 两个请求并发，各自经历 MySQL、Redis 与让出点，核对读回的始终是自己的连接与状态（持久连接、非持久连接，可选 phpredis 的阻塞 `BRPOP`）。只使用会话级状态和一个带 15 秒过期的唯一键，不写业务表；不要对 phpredis 自带的 `tests/` 跑 `run-tests.php`（会清库）。

```bash
PHP86=/data/app/php86 MYSQL_HOST=<host> MYSQL_USER=<user> MYSQL_PASS=<pass> \
REDIS_HOST=127.0.0.1 REDIS_PORT=6379 [REDIS_EXT=/path/redis.so] \
python3 phpcotest/test_chain_identity.py
```

`bench.py` 的上游端口默认 18766，被本机其它服务占用时用 `PHPCOTEST_UP_PORT` 指定。

## 目录

| 文件 | 作用 |
|---|---|
| `cases/*.php` | 被测 PHP 脚本。**全部是普通同步写法，不含任何协程 API**，这正是要验证的前提：用户代码零改动 |
| `upstream.py` | 本地上游 HTTP 服务：`/delay?ms=N` 延迟返回，`/stats` 返回上游观测到的**峰值并发** |
| `fcgi_client.py` | asyncio 版最小 FastCGI 客户端（本机没有 `cgi-fcgi`/`ab`/`wrk`），可开数百并发连接 |
| `bench.py` | 驱动：清理旧进程、启动上游与 FPM、按矩阵跑 case、采集指标、写 JSON |
| `report.py` | 把 JSON 生成 Markdown 报告；传两份结果则生成对比 |
| `run.sh` | 一键：`bench.py` 加 `report.py` |
| `results/` | 结果 JSON 与报告 |

## 用例

| 用例 | 脚本 | 考察点 |
|---|---|---|
| `sleep_c*` | `sleep.php` | `usleep`，并发度 1、8、64 |
| `curl_c*` | `curl.php` | `curl_exec`，阻塞在 libcurl 内部；并发 1、8、64、256 |
| `stream_c64` | `http_stream.php` | `file_get_contents(http://)`，走 PHP 流层 |
| `fsock_c64` | `fsock.php` | `fsockopen`、`fwrite`、`fread` |
| `multi_c32` | `multi_io.php` | 单请求内串行 3 次 IO，考察"多请求并发"而非"请求内并行" |
| `mixed_c64` | `mixed.php` | 约 16ms CPU 加 100ms IO，贴近真实业务比例 |
| `cpu_c1`、`cpu_c64` | `cpu.php` | 纯 CPU 对照：协程不应带来收益，也不应明显退化 |
| `session_same` | `session.php` | 同一个 sid 并发（死锁探针，见 `PHPCO.md` 14.4） |
| `session_diff` | `session.php` | 不同 sid 并发 |
| `dns_c32` | `dns.php` | 按主机名连接，量化 DNS 不协程化的代价 |
| `isolation` | `isolation.php` | 并发请求间静态变量、全局变量、`ini_set`、`$_SERVER`、`$_GET` 是否串扰 |
| `fatal_mix` | `fatal.php` | 异常、致命错误、`exit` 混入，worker 是否存活 |

## 运行

```bash
cd /sddata/DEV/php/php-8.6.0co/phpcotest

# 基线：原版 ZTS（约 5 分钟）
./run.sh /sddata/DEV/php/build-orig-zts/inst baseline-zts-w1 --workers 1

# 协程版：同样 worker 数，每个 worker 允许两个连接协程
./run.sh /sddata/DEV/php/php860co co-w1-c2 --workers 1 --coroutines 2 \
         --vs results/baseline-zts-w1.json

# 回归基线：协程版但并发上限为 1，应与原版一致
./run.sh /sddata/DEV/php/php860co co-w1-c1 --workers 1 --coroutines 1 \
         --vs results/baseline-zts-w1.json

./run.sh <前缀> <标签> --quick            # 快速冒烟（样本约 40%）
python3 bench.py ... --cases curl_c64,session_same   # 只跑指定用例
```

驱动启动前会自动清理上一轮遗留的 `upstream.py` 与使用 `/tmp/phpco_run` 配置的 FPM。
默认端口：上游 `18766`，FPM `19100`；临时文件在 `/tmp/phpco_run`。

## 指标与读法

| 指标 | 含义 |
|---|---|
| 总耗时、rps | 整批墙钟耗时；成功请求数除以总耗时 |
| p50、p95、p99 | 单请求延迟（ms），从发起连接到收完响应 |
| 失败 | HTTP 非 200、超时、连接错误；`fatal_mix` 里的 500 是预期的 |
| 重叠度 | 理论最短耗时 × 成功数 ÷ 总耗时。**1.0 表示完全串行**，越大表示等待重叠越多。只看这个值就能判断并发是否生效，不依赖基线 |
| 上游峰值并发 | 上游服务独立观测到的同时在途请求数，**独立佐证请求确实同时发出**，不靠客户端计时 |
| RSS 峰值、CPU | 压测期间 FPM 全部进程的 RSS 峰值与 CPU 秒 |

**验收口径**

- 用同配置原版、协程构建的 `pm.max_coroutines=1` 和 `=2` 对照。`*_c64` 中的 64 是客户端并发数，不是 worker 容量；单 worker 在 `=2` 时，上游峰值最多为 2。
- I/O 测试分别看上游峰值、重叠度、延迟与排队超时；大量客户端仍可能排队，不以“所有负载零超时”代替容量分析。
- `session_same` 不死锁、`isolation` 无违规、`fatal_mix` 后仍可服务；CPU 测试检查是否退化，不要求提升。

## 基线结果解读（原版 8.6.0 ZTS，`pm.max_children=1`，2026-11-24）

完整表格见 `results/REPORT_baseline-zts-w1.md`。摘要：

| 现象 | 数据 | 说明 |
|---|---|---|
| 单 worker 完全串行 | `sleep/curl/stream/fsock` 的 rps 恒为 5.0，重叠度 0.99 | 200ms 的请求每秒只能处理 5 个，与并发度无关 |
| 并发越高延迟越差 | `curl` p50：并发 1 为 201ms，并发 8 为 1609ms，并发 64 为 12899ms | 请求排队等 worker，延迟随队列线性增长 |
| 上游峰值并发恒为 1 | 所有 IO 用例 `peak_up=1` | 上游服务从未同时看到两个在途请求，这是并发是否生效的**独立证据** |
| 高并发下出现超时 | `curl_c256`：失败 289/512，全部为客户端 45 秒超时 | 排队时间超过 45 秒；这是原版单 worker 的真实表现，不是测试脚本错误 |
| 请求内串行 IO 更差 | `multi_c32`：rps 3.3，p50 9669ms | 每个请求要 300ms |
| CPU 型不受影响 | `cpu_c1` 与 `cpu_c64` 的 rps 都约 62 至 64 | 单 worker 的计算吞吐上限，协程不应改变它 |
| session 不死锁 | `session_same` 16/16 完成，每请求约 54ms | 原版一个 worker 同时只有一个请求，所以不会死锁；并发后才会出现，见 `PHPCO.md` 14.4 |
| 隔离与存活性 | 隔离违规 0；崩溃混入后服务存活 | 作为协程版的回归基线 |

## 已知局限

- 上游和压测客户端与 FPM 在同一台机器上，会争用 CPU；CPU 对照用例（`cpu_c*`）受此影响最小，延迟类用例受影响很小。数据适合同机对比，不是绝对性能数字。
- 数据库场景没有覆盖：本机有 `mysqld` 但没有现成实例，也没有 `mysqli`/`pdo_mysql` 的压测用例。`pdo_mysql` 已编入基线，后续可补一个起临时 MySQL 实例的 case。
- `fatal_mix` 里 `exit(3)` 返回 HTTP 200（空响应体），`throw` 与未定义函数返回 500，这是 PHP 原有行为，不是缺陷。
- 每个 case 只跑一轮；基线数据未做多轮取中位数。稳定性可由 `sleep_c1`（p50 200.7ms，p99 200.9ms）看出波动很小，但正式对比前建议各跑 3 轮。
- 测试时间约 5 分钟，大部分耗在 `curl_c256`（90 秒，含超时）。

ASan 检查的运行方式（`checklist.md` 的“ASan 环境说明与遗留观察”有完整说明）：

```bash
export ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=0:allocator_may_return_null=1
export CORO_TEST_CFLAGS=-fsanitize=address     # 仅 C 层脚本需要
PREFIX=<ASan 版安装前缀> bash phpcotest/c/run_coro_hook.sh
PHP_PREFIX=<ASan 版安装前缀> PHP_FPM_CASES=-trace_safe_point python3 phpcotest/test_fpm_sigquit.py
```

`trace_safe_point` 对快照映射的 RSS 做精确断言，只在协程 debug 构建上成立，Release 和 ASan 版运行集成时要排除。
