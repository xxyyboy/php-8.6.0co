
[中文]
基于原版的PHP8.6修改的。

`编译`：
'/sddata/DEV/php/php-8.6.0/configure' CFLAGS="-fPIE -O2"  LDFLAGS="-pie"   '--prefix=/data/app/php86' '--enable-fpm' '--enable-shared' '--enable-static' '--with-pdo_mysql' '--enable-cli' '--enable-sockets' '--enable-dom' '--enable-fileinfo' '--enable-xml' '--enable-calendar' '--with-openssl' '--enable-mbstring' '--with-curl' '--with-zlib' 'CURL_CFLAGS=-I/usr/include' 'CURL_LIBS=-L/sddata/DEV/php/build-deps/lib -lcurl' '--enable-zts' '--enable-coroutine'  '--enable-soap' '--enable-ftp'  'PKG_CONFIG_PATH=/sddata/DEV/php/build-deps/pkgconfig:/lib64/pkgconfig'

`关键`：'--enable-zts' '--enable-coroutine' 需要这两个同时开启。

`www.conf`  配置：
下面这个配置个人可以修改，最大pm.max_coroutines为1000

配置 修改为 pm = static 

pm.max_children = 16        ; 水平扩展维度，按 CPU 与内存定

pm.max_coroutines = 200       ; 每 worker 的 I/O 重叠倍数


压测数据如下：
并发128
| 场景 | php8.6原版峰值 RPS（出现并发） | php8.6co协程版峰值 RPS（出现并发） | 倍数 | 原版开始饱和的并发 | 协程版开始饱和的并发 |
| --- | --- | --- | --- | --- | --- |
| 直返，无 I/O | 14,488（128） | 12,884（32） | 0.89× | 32 | 32 |
| cURL 请求后台 HTTP | 499（16） | 3,623（128） | 7.26× | 16 | 128 |
| PDO MySQL 持久连接 | 522（128） | 3,705（128） | 7.09× | 16 | 128 |
| Redis RESP ECHO | 13,754（16） | 11,767（128） | 0.86× | 16 | 16 |
| cURL → MySQL → Redis → stream 链路 | 168（16） | 1,297（128） | 7.71× | 16 | 128 |
| TCP 后台 sleep 后返回 | 496（64） | 3,637（128） | 7.34× | 16 | 128 |

并发512
|场景|	原版 RPS|	协程版 RPS|	倍数|	协程版 p50|	原版 p50|
| --- | --- | --- | --- | --- | --- |
|cURL 请求后台 HTTP|	501	|11,258	|22.5×	|42.5 ms|	1,026 ms|
|PDO MySQL 持久连接	|522	|13,631	|26.1×	|33.8 ms	|979 ms|
|TCP 后台 sleep 后返回	|499|	11,588|	23.2×	|40.3 ms|	1,031 ms|
|cURL → MySQL → Redis → stream 链路|	170	|2,763|	16.2×	|169 ms|	2,998 ms|
|直返	|35,053	|32,030|	0.91×	|10.3 ms|	13.0 ms|
|Redis	|15,758	|15,180	|0.96×	|20.6 ms|	23.3 ms|

注明：因所有的部署都部署在同一台16核心的机器上，压测会互相影响，这里也是验证一个模拟数据参考。

欢迎提 issues，别问，问就是21年就想修改了，一直修改了一半，直到AI加持。


[English]
Based on the original PHP8.6 release; 

Build: 
'/sddata/DEV/php/php-8.6.0/configure' CFLAGS="-fPIE -O2" LDFLAGS="-pie" '--prefix=/data/app/php86' '--enable-fpm' '--enable-shared' '--enable-static' '--with-pdo_mysql' '--enable-cli' '--enable-sockets' '--enable-dom' '--enable-fileinfo' '--enable-xml' '--enable-calendar' '--with-openssl' '--enable-mbstring' '--with-curl' '--with-zlib' 'CURL_CFLAGS=-I/usr/include' 'CURL_LIBS=-L/sddata/DEV/php/build-deps/lib -lcurl' '--enable-zts' '--enable-coroutine' '--enable-soap' '--enable-ftp' 'PKG_CONFIG_PATH=/sddata/DEV/php/build-deps/pkgconfig:/lib64/pkgconfig'

Key point: '--enable-zts' and '--enable-coroutine' must both be enabled.

`www.conf` settings :

The following settings can be adjusted as needed; the maximum pm.max_coroutines is 1000.

Change the settings to pm = static 

pm.max_children = 16 ; horizontal scaling dimension, determined by CPU and memory

pm.max_coroutines = 200 ; I/O overlap multiplier per worker

Benchmark results:
Concurrency:128
| Scenario	| Stock PHP 8.6 peak RPS (concurrency)	| PHP 8.6co coroutine build peak RPS (concurrency)	| Ratio	| Concurrency at which stock saturates	| Concurrency at which coroutine build saturates| 
| --- | --- | --- | --- | --- | --- |
| Direct response, no I/O	| 14,488 (128)	| 12,884 (32)| 	0.89×	| 32| 	32| 
| cURL request to backend HTTP| 	499 (16)	| 3,623 (128)	| 7.26×	| 16	| 128| 
| PDO MySQL persistent connection| 	522 (128)| 	3,705 (128)| 	7.09×| 	16| 	128| 
| Redis RESP ECHO| 	13,754 (16)	| 11,767 (128)| 0.86×| 	16	| 16| 
| cURL → MySQL → Redis → stream chain	| 168 (16)| 	1,297 (128)| 	7.71×	| 16	128| 
| TCP backend returns after sleep| 	496 (64)| 	3,637 (128)| 	7.34×	| 16| 	128| 

Note: since all deployments run on the same 16-core machine, the benchmarks interfere with each other; these figures are intended only as simulated reference data.

Concurrency:512
|Scenario| Original RPS| Coroutine RPS| Multiple| Coroutine p50| Original p50|
| --- | --- | --- | --- | --- | --- |
|cURL 请求后台 HTTP|	501	|11,258	|22.5×	|42.5 ms|	1,026 ms|
|PDO MySQL 持久连接	|522	|13,631	|26.1×	|33.8 ms	|979 ms|
|TCP 后台 sleep 后返回	|499|	11,588|	23.2×	|40.3 ms|	1,031 ms|
|cURL → MySQL → Redis → stream 链路|	170	|2,763|	16.2×	|169 ms|	2,998 ms|
|直返	|35,053	|32,030|	0.91×	|10.3 ms|	13.0 ms|
|Redis	|15,758	|15,180	|0.96×	|20.6 ms|	23.3 ms|

Issues are welcome. And no questions, please — the short answer is I wanted to make these changes back in 2021, got halfway through and left it there, until AI gave me the push.



下面是原版的PHP的readme内容:

<div align="center">
    <a href="https://www.php.net">
        <img
            alt="PHP"
            src="https://www.php.net/images/logos/new-php-logo.svg"
            width="150">
    </a>
</div>

# The PHP Interpreter

PHP is a popular general-purpose scripting language that is especially suited to
web development. Fast, flexible and pragmatic, PHP powers everything from your
blog to the most popular websites in the world.

PHP is distributed under the [Modified BSD License](LICENSE)
(SPDX-License-Identifier: `BSD-3-Clause`).

[![Test](https://github.com/php/php-src/actions/workflows/test.yml/badge.svg)](https://github.com/php/php-src/actions/workflows/test.yml)
[![Fuzzing Status](https://oss-fuzz-build-logs.storage.googleapis.com/badges/php.svg)](https://issues.oss-fuzz.com/issues?q=project:php)

## Documentation

The PHP manual is available at [php.net/docs](https://www.php.net/docs).

## Installation

### Prebuilt packages and binaries

Prebuilt packages and binaries can be used to get up and running fast with PHP.

For Windows, the PHP binaries can be obtained from
[windows.php.net](https://windows.php.net). After extracting the archive the
`*.exe` files are ready to use.

For other systems, see the [installation chapter](https://www.php.net/install).

### Building PHP source code

*For Windows, see [Build your own PHP on Windows](https://wiki.php.net/internals/windows/stepbystepbuild_sdk_2).*

For a minimal PHP build from Git, you will need autoconf, bison, and re2c. For
a default build, you will additionally need libxml2 and libsqlite3.

On Ubuntu, you can install these using:

```shell
sudo apt install -y pkg-config build-essential autoconf bison re2c libxml2-dev libsqlite3-dev
```

On Fedora, you can install these using:

```shell
sudo dnf install re2c bison autoconf make ccache libxml2-devel sqlite-devel
```

On MacOS, you can install these using `brew`:

```shell
brew install autoconf bison re2c libiconv libxml2 sqlite
```

or with `MacPorts`:

```shell
sudo port install autoconf bison re2c libiconv libxml2 sqlite3
```

Generate configure:

```shell
./buildconf
```

Configure your build. `--enable-debug` is recommended for development, see
`./configure --help` for a full list of options.

```shell
# For development
./configure --enable-debug
# For production
./configure
```

Build PHP. To speed up the build, specify the maximum number of jobs using the
`-j` argument:

```shell
make -j4
```

The number of jobs should usually match the number of available cores, which
can be determined using `nproc`.

## Testing PHP source code

PHP ships with an extensive test suite, the command `make test` is used after
successful compilation of the sources to run this test suite.

Tests run in parallel by default, using up to 10 detected logical processors.
Set `-jN` in `TEST_PHP_ARGS` or `TESTS` to override the worker count:

```shell
make TEST_PHP_ARGS=-j4 test
```

This runs `make test` with a maximum of 4 concurrent jobs. Alternatively,
use `-j1` to run tests sequentially.

Use the `TEST_PHP_ARGS` or `TESTS` variable to test only specific directories:

```shell
make TESTS=tests/lang/ test
```

The [qa.php.net](https://qa.php.net) site provides more detailed info about
testing and quality assurance.

## Installing PHP built from source

After a successful build (and test), PHP may be installed with:

```shell
make install
```

Depending on your permissions and prefix, `make install` may need superuser
permissions.

## PHP extensions

Extensions provide additional functionality on top of PHP. PHP consists of many
essential bundled extensions. Additional extensions can be found on the
[PIE Extensions](https://packagist.org/extensions) list, and installed with
[🥧 PIE, the PHP Installer for Extensions](https://github.com/php/pie) or the
deprecated PHP Extension Community Library - [PECL](https://pecl.php.net).

## Contributing

The PHP source code is located in the Git repository at
[github.com/php/php-src](https://github.com/php/php-src). Contributions are most
welcome by forking the repository and sending a pull request.

Discussions are done on GitHub, but depending on the topic can also be relayed
to the official PHP developer mailing list internals@lists.php.net.

New features require an RFC and must be accepted by the developers. See
[Request for comments - RFC](https://wiki.php.net/rfc) and
[Voting on PHP features](https://wiki.php.net/rfc/voting) for more information
on the process.

Bug fixes don't require an RFC. If the bug has a GitHub issue, reference it in
the commit message using `GH-NNNNNN`. Use `#NNNNNN` for tickets in the old
[bugs.php.net](https://bugs.php.net) bug tracker.

    Fix GH-7815: php_uname doesn't recognise latest Windows versions
    Fix #55371: get_magic_quotes_gpc() throws deprecation warning

See [Git workflow](https://wiki.php.net/vcs/gitworkflow) for details on how pull
requests are merged.

### Guidelines for contributors

See further documents in the repository for more information on how to
contribute:

- [Contributing to PHP](/CONTRIBUTING.md)
- [PHP coding standards](/CODING_STANDARDS.md)
- [Internal documentation](https://php.github.io/php-src/)
- [Mailing list rules](/docs/mailinglist-rules.md)
- [PHP release process](/docs/release-process.md)

## Credits

For the list of people who've put work into PHP, please see the
[PHP credits page](https://www.php.net/credits.php).
