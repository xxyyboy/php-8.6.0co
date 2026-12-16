# PHP 8.6.0co：原生协程改造原理

---

## 1. 要解决的问题

PHP-FPM 的 worker 是单线程进程，一个 worker 同一时刻只处理一个请求。请求里只要有一行代码在等 I/O（`curl_exec`、MySQL 查询、Redis、`file_get_contents('http://…')`、`sleep`），整个进程就停在内核的等待队列里，什么也不做。

常规解法是多开 worker，但每个 worker 都要占一份内存，而且进程数与“同时在等 I/O 的请求数”绑定。协程的思路是：**I/O 等待期间不让进程睡着，而是把 CPU 让给同一进程里的另一个请求**，等 I/O 就绪再切回来。

### 1.1 改造约束

| 约束 | 含义 |
|---|---|
| 业务 PHP 代码零改动 | 不新增必须调用的函数、类或语法，`sleep`、`curl_exec`、`mysqli->query` 照常写 |
| 尽量少改源码 | 不逐个改扩展；非协程构建的行为必须与原版一致 |
| 请求之间严格隔离 | A 用户的请求在让出前后，看到的始终是 A 的 `EG`、连接、session、INI，不能串到 B |
| 不引入新依赖 | 不用 libevent、libco、libuv，只用 PHP 8.6 自带的基础设施 |

---

## 2. 总体思路

改造可以概括为一句话：**在最底层拦住会阻塞的 libc 调用，把“阻塞等待”换成“挂起当前请求、切换到另一个请求”。**

要做到这一点，需要解决四个层层递进的问题：

| 层 | 要解决的问题 | 手段 | 代码位置 |
|---|---|---|---|
| ① 劫持层 | 在哪里拦？ | 在 PHP 可执行文件里定义与 libc 同名的函数 | `main/coro/coro_hook.c` |
| ② 调度器 | 拦下之后谁来运行、何时切回？ | 单线程调度器 + epoll + 定时器堆 | `main/coro/coro_core.c` |
| ③ 上下文切换 | 切换时要换掉什么？ | 独立 C 栈（boost.context 汇编）+ 独立 TSRM 上下文 | `main/coro/coro_core.c`、`TSRM/TSRM.c` |
| ④ FPM 接入 | 一个请求怎样变成一个协程？ | 监听 fd 进调度器，每条连接一个协程 | `sapi/fpm/`、`main/fastcgi.c` |

```
            nginx ──FastCGI──▶ php-fpm worker（单线程）
                                   │
   ┌───────────────────────────────┼───────────────────────────────┐
   │  请求 A 的协程            请求 B 的协程            调度器（主栈） │
   │  独立 C 栈 + TSRM 上下文  独立 C 栈 + TSRM 上下文  不执行 PHP   │
   │       │                        │                     ▲         │
   │       │ curl_exec() → poll()   │ sleep() → usleep()  │         │
   │       ▼                        ▼                     │         │
   │  ┌──────────── libc 劫持层（与 libc 同名函数）──────────┐      │
   │  │ 协程内且会让进程阻塞 ⇒ 登记等待、让出               │      │
   │  │ 其余情况           ⇒ 原样转给真正的 libc           │      │
   │  └──────────────────────────────┬──────────────────────┘      │
   │                                 ▼                             │
   │  ┌────────── 调度器：就绪队列 + 定时器最小堆 + epoll ─────────┐│
   │  │ epoll_wait 等任意 fd 就绪或定时器到期，再唤醒对应协程      ││
   │  └────────────────────────────────────────────────────────────┘│
   └───────────────────────────────────────────────────────────────┘
```

这一切由编译开关 `--enable-coroutine` 控制（要求 `--enable-zts`、Linux、boost.context 汇编）。不打开时，`main/coro/` 不参与编译，其余改动都在 `#ifdef PHP_COROUTINE` 内，产物就是原版 PHP。

---

## 3. 第一层：libc 符号劫持

### 3.1 为什么选在 libc 这一层

PHP 里一次网络 I/O 可能来自很多地方：`main/streams` 的 socket 流、mysqlnd、libcurl、libssl、ext/sockets、ftp。如果逐个扩展去改，工作量大，而且 `libcurl.so`、`libssl.so` 是外部库，源码不在 PHP 树里。

但它们最终都要调用 libc 的同一小组函数：`poll`、`select`、`read`、`recv`、`write`、`send`、`connect`、`accept`、`sleep`……只要在这一层拦截，上层全部自动受益。这也是 Swoole、libco 这类项目的做法。

一个有利的事实：PHP 的流层本身就是“非阻塞尝试 → `EAGAIN` → `poll` 等待 → 重试”。所以**劫持 `poll()` 就覆盖了绝大多数路径**；`read/recv/write/send` 的劫持主要兜底无限超时和第三方库内部直接读写的场景。

### 3.2 劫持的原理：符号插入

ELF 动态链接器解析函数名时，**可执行文件导出的符号优先于共享库**。因此只要在 `php-fpm` 里定义一个叫 `poll` 的函数并导出，那么：

- PHP 自身代码、静态编入的扩展、`libcurl.so`、`libssl.so` 里的 `poll` 调用，全部先进入我们的版本；
- 我们的版本用 `dlsym(RTLD_NEXT, "poll")` 找到排在后面的真正 libc 实现，在不需要接管时原样调用。

`php-fpm` 的链接命令本来就带 `-export-dynamic`，所以不需要改链接参数。劫持函数用 `CO_HOOK`（`visibility("default")`）保证被导出。

```c
/* main/coro/coro_hook.c */
#define CO_HOOK __attribute__((visibility("default")))

static int (*real_poll)(struct pollfd *, nfds_t, int);
/* 首次调用时才解析，不依赖静态构造顺序 */
CO_RESOLVE(poll); CO_RESOLVE(select); CO_RESOLVE(read); CO_RESOLVE(write); ...
```

当前劫持了 29 个函数：

| 类别 | 函数 |
|---|---|
| 睡眠 | `sleep` `usleep` `nanosleep` `clock_nanosleep` |
| 多路等待 | `poll` `__poll_chk` `select` |
| 读 | `read` `readv` `recv` `recvfrom` `recvmsg` |
| 写 | `write` `writev` `send` `sendto` `sendmsg` |
| 连接 | `connect` `accept` `accept4` |
| fd 生命周期与属性 | `close` `dup` `dup2` `dup3` `fcntl` `ioctl` `setsockopt` |
| 锁与子进程 | `flock` `waitpid` |

`__poll_chk` 是 glibc 在 `_FORTIFY_SOURCE` 下生成的变体，系统自带的 libcurl 直接调用它，不劫持就会绕过劫持层。

### 3.3 每个劫持函数的开场白：三态判定

所有劫持函数都遵循同一个判断顺序：

```
调用进入
 ├─ 不是调度线程（如 libcurl 的 DNS 线程）或开关关闭 ⇒ ① 原样转给 libc
 ├─ 当前不在协程里（调度器主栈、fork 出的子进程）    ⇒ ① 原样转给 libc
 └─ 在协程里，且 fd 是 socket / 管道，程序认为它是阻塞的 ⇒ ② 接管
```

“是否在协程里”由 `php_coro_can_yield()` 判断：

```c
/* main/coro/coro_core.c */
PHPAPI bool php_coro_can_yield(void)
{
	return co_inited && !co_forked && co_cur != NULL && pthread_equal(pthread_self(), co_thread);
}
```

这四个条件各有来历：

- `!co_forked`：`proc_open` / `popen` 会 fork。子进程与父进程共享同一个 epoll 实例，子进程若在 `close()` 钩子里做 `epoll_ctl(DEL)`，会悄悄改掉**父进程**在等什么。所以用 `pthread_atfork` 在子进程里置位，之后钩子一律透传。
- `pthread_equal(pthread_self(), co_thread)`：调度器的状态全部是普通 `static` 变量，不属于任何请求。判断“是不是调度线程”也只用 `pthread_self()`，**不读写任何线程局部变量**——因为整段 TLS 会在上下文切换时被换掉（见第 5 节），钩子里一旦碰 TLS，读到的可能是别的请求的值。

不变量 ①“不在协程内时行为与原版完全一致”就靠这段开场白保证。

### 3.4 把阻塞 fd 变成非阻塞，再向程序“假装”它仍是阻塞的

要让 I/O 等待可以被调度器接管，fd 在内核里必须是非阻塞的，这样 `EAGAIN` 才能把控制权交回用户态。但上层代码（PHP 流层、mysqlnd、libcurl）都以为自己拿到的是阻塞 fd。劫持层用两件事让两边都成立：

**(1) 惰性登记。** 不在 `socket()` / `pipe()` 创建时登记（那会把 `proc_open` 子进程继承的那一端也变成非阻塞），而是在协程内**首次读写、`connect`、`accept`** 时登记：

```c
/* main/coro/coro_hook.c，hfd_lookup()，节选 */
if (fstat(fd, &st) != 0 || (!S_ISSOCK(st.st_mode) && !S_ISFIFO(st.st_mode))) {
	return NULL;					/* 普通文件、终端等：无法 poll，保持阻塞 */
}
const int fl = real_fcntl(fd, F_GETFL);
...
h->user_nb = user_nb;					/* 记下程序自己是否设了非阻塞 */
if (!h->user_nb && real_fcntl(fd, F_SETFL, fl | O_NONBLOCK) != 0) {
	return NULL;
}
h->reg = true;
```

登记时顺带读出 `SO_RCVTIMEO` / `SO_SNDTIMEO` 作为初始超时。程序自己设了 `O_NONBLOCK` 的 fd 不接管（它本来就不阻塞）。

**(2) 虚拟化 `O_NONBLOCK`。** 程序查询和设置 flags 都经过劫持的 `fcntl`：

```c
/* main/coro/coro_hook.c，fcntl()，节选 */
if (cmd == F_GETFL) {
	int r = real_fcntl(fd, cmd);
	if (r >= 0 && ((h && !h->user_nb) || ...)) {
		r &= ~O_NONBLOCK;			/* 隐藏我们加上的标志 */
	}
	return r;
}
...
case F_SETFL:
	if (h) {
		/* 内核里的标志始终保持打开，只记录用户的意图 */
		int r = real_fcntl(fd, cmd, (int) (arg | O_NONBLOCK));
		if (r == 0) {
			hfd_set_user_nb(h, (arg & O_NONBLOCK) != 0);
		}
		return r;
	}
```

PHP 的 `SET_SOCKET_BLOCKING_MODE` 是“`F_GETFL` 保存 → 加 `O_NONBLOCK` → 用完按保存值还原”。经过虚拟化后，保存的值不含 `O_NONBLOCK`，还原后仍是“用户视角阻塞、内核非阻塞”，劫持层可以继续接管。

### 3.5 读写类钩子的骨架

`read` 钩子只有 10 行，核心是一个重试宏：

```c
/* main/coro/coro_hook.c */
CO_HOOK ssize_t read(int fd, void *buf, size_t n)
{
	co_hook_init();
	if (n == 0) {
		return real_read(fd, buf, n);
	}
	co_hfd *h = co_hooks_on() ? hfd_lookup(fd) : NULL;
	if (!h || h->user_nb) {
		return real_read(fd, buf, n);		/* 不接管 */
	}
	return CO_RETRY(fd, POLLIN, h->rcv_ms, real_read(fd, buf, n));
}
```

`CO_RETRY` 的逻辑：先做真实的 `read`；返回 `EAGAIN` 时调用 `co_io_wait()` 等待可读；等待成功后重试，直到读到数据或超时。

```c
/* main/coro/coro_hook.c，co_io_wait()，节选 */
if (php_coro_can_yield()) {
	co_hstats.yields++;
	switch (php_coro_wait_fd_interruptible(fd,
		ev == POLLIN ? PHP_POLL_READ : PHP_POLL_WRITE, ms)) {
		case PHP_CORO_READY:   return 1;
		case PHP_CORO_TIMEOUT: return 0;
		case PHP_CORO_CANCEL:  errno = EBADF; return -1;
		case PHP_CORO_SIGNAL:  errno = EINTR; return -2;
		default: break;		/* 调度器无法接受此 fd：按原来的方式等待 */
	}
}
/* 调用方不能让出（调度器栈、fork 子进程）：fd 在内核里是非阻塞的，
 * 用真实的 poll() 把“阻塞”的行为还给调用方 */
struct pollfd p = { fd, ev, 0 };
int r = real_poll(&p, 1, ms);
```

注意最后的回退分支。已登记的 fd 在内核里是非阻塞的，如果此时调用方恰好不能让出（例如调度器自己读 FastCGI 请求头），直接透传会让调用方收到意外的 `EAGAIN`。所以这里用真实 `poll()` 同步等待，保证语义不变。

超时按一次调用计算一个**绝对截止时间**，循环内每一段进展都不重置它。这样 `SO_RCVTIMEO` 的语义与阻塞 fd 一致：分多次到达的数据不会把超时无限延长。

### 3.6 `poll` 钩子

`poll` 是覆盖面最广的一个钩子，流程是：

1. `timeout == 0` 或不能让出：直接转给真实的 `poll`。
2. 否则调用 `co_poll_wait()`：先做一次零超时的真实 `poll`（fd 可能已就绪，也可能含有 epoll 不接受的 fd，如普通文件）；未就绪则为每个 fd 登记等待并挂起。
3. 被唤醒后，**再用零超时的真实 `poll` 读取 `revents`**，保证 `POLLHUP`、`POLLNVAL` 等状态以内核为准。
4. 超时返回 0；被取消返回 `-1/ECANCELED`；被信号打断返回 `-1/EINTR`。

`select` 被转换成 `pollfd` 数组走同一条路径，结果再转回 `fd_set`。

### 3.7 不经过 fd 的阻塞：轮询加退避

有些阻塞没有 fd 可以等，例如 `flock(LOCK_EX)`、`fcntl(F_SETLKW)`、`waitpid()`。两个请求各自 `open` 同一个 session 文件时，如果 `flock` 真的阻塞，持锁的那个请求就永远得不到调度，整个 worker 死锁。

处理办法是把“阻塞版”换成“非阻塞版 + 可中断睡眠”：

```c
/* main/coro/coro_hook.c，flock()，节选 */
int delay = 1;
for (;;) {
	int r = real_flock(fd, op | LOCK_NB);
	if (r == 0 || errno != EWOULDBLOCK) {
		return r;
	}
	int sleep_result = co_h_sleep_ms_interruptible(delay);	/* 让出 */
	if (sleep_result == PHP_CORO_SIGNAL)  { errno = EINTR;    return -1; }
	if (sleep_result == PHP_CORO_CANCEL)  { errno = ECANCELED; return -1; }
	if (delay < 20) {
		delay *= 2;					/* 1、2、4…20 ms 退避 */
	}
}
```

`waitpid` 同理改用 `WNOHANG` 轮询。锁的互斥语义不变，只是等待方式变了。

### 3.8 刻意不劫持的

| 不劫持 | 原因 |
|---|---|
| `pthread_getspecific` / `pthread_setspecific` | ZTS 的 `tsrm_tls_get()` 就是 `pthread_getspecific`，劫持它会破坏 TSRM 上下文切换（libco 劫持它是为了做协程私有数据，不适用于 PHP） |
| `epoll_*` | 调度器自己使用 |
| `pthread_mutex_*`、`pthread_cond_*`、信号量 | 协程内持锁让出会死锁；PHP 请求路径上不使用这些原语，作为已知限制 |
| 普通文件读写 | 磁盘文件无法 epoll，保持阻塞 |
| `getaddrinfo` | glibc 内部调用不可插入的内部符号，劫持不到，另行处理（见 6.2） |

---

## 4. 第二层：调度器

### 4.1 模型

- **一个协程 = 一个请求**。协程里从头到尾执行一个完整的请求：`php_request_startup()` → 执行脚本 → `php_request_shutdown()`。
- **调度器运行在线程自己的栈上**，使用线程的主 TSRM 上下文，**从不执行 PHP 代码**。协程让出 = 切回调度器；调度器决定下一个恢复谁。
- **协作式、单线程**：没有抢占，协程只在 I/O 等待和睡眠处让出。

对外接口只有少数几个（`main/coro/php_coro.h`）：

```c
PHPAPI php_coro *php_coro_spawn(php_coro_fn fn, void *arg);	/* 创建请求协程 */
PHPAPI void php_coro_run(void);					/* 运行调度器 */
PHPAPI bool php_coro_can_yield(void);
PHPAPI int  php_coro_sleep_ms(int ms);
PHPAPI int  php_coro_wait_fd(int fd, uint32_t events, int timeout_ms);	/* READY / TIMEOUT / CANCEL / ERROR */
PHPAPI int  php_coro_wait_fds(php_coro_waitfd *w, int n, int timeout_ms);	/* poll/select 用 */
PHPAPI zend_result php_coro_watch_fd(int fd, uint32_t events, php_coro_watch_cb cb, void *arg);	/* FPM 监听 fd 用 */
```

### 4.2 C 栈切换

栈切换直接使用 `Zend/asm` 里已有的 `make_fcontext` / `jump_fcontext`（boost.context 汇编，与 `zend_fibers.c` 用的同一份）。

没有复用 Fiber 的 `zend_fiber_switch_context()`，原因有三点，都是在实现中确认的：

1. **不需要保存/恢复 `EG` 子集。** Fiber 的各个 Fiber 共用同一个 `EG`，所以切换时要 `zend_fiber_capture_vm_state`。协程则各有一份 `EG`（见第 5 节），换 TSRM 上下文就换了整套。
2. **Fiber 的 trampoline 从 TLS 取参数。** `zend_fiber_trampoline` 首次进入时读 `ZEND_TLS zend_fiber_transfer *transfer_data`，而这个变量会随上下文被换掉。协程内核自己写 trampoline，参数通过 `jump_fcontext` 的返回值传递。
3. **调度器状态不能放在 TLS 里，也不能用 `emalloc`。** 前者会被换走，后者的内存属于“当时正在运行的请求的堆”。所以调度器状态全部是普通 `static`，内存用 `malloc/free`。

切换函数是整个改造里最核心的十几行：

```c
/* main/coro/coro_core.c */
static void co_transfer(php_coro *from, php_coro *to)
{
	const int saved_errno = errno;

	if (from->rc != to->rc) {
		tsrm_ctx_switch(to->rc);		/* 先换整套上下文（含整段 TLS） */
	}
	/* （此处省略 ASan 构建专用的栈切换通知） */
	co_xfer x = jump_fcontext(to->handle, from);	/* 再跳转，把自己传过去 */

	/* 被唤醒后运行到这里。x.data 是唤醒我的那个协程，记下它的恢复点 */
	php_coro *resumer = (php_coro *) x.data;
	resumer->handle = x.handle;
	errno = saved_errno;
}
```

顺序是“**先切 TSRM、再跳转**”。这样被唤醒的一方一开始运行，`EG()` 和全部线程局部状态就已经是它自己的。

`errno` 是线程局部变量，所有协程在同一线程上，所以让出前保存、醒来后恢复，避免被其他请求改写。

协程栈由 `mmap` 分配（默认 8 MB，带一页保护页，`MAP_NORESERVE` 惰性提交）。协程入口会按**本协程的栈**重新设置 `EG(stack_base)` / `EG(stack_limit)`，否则沿用线程栈的地址范围会让栈溢出检查恒为真。栈映射有池化复用，因为每个请求都是一个新协程，而新栈首次触页的代价不低。

### 4.3 调度循环

```c
/* main/coro/coro_core.c，php_coro_run()，节选 */
while (!co_stop) {
	php_coro *t;
	int ready_budget = 64;

	while (ready_budget-- > 0 && !co_stop && (t = co_ready_pop()) != NULL) {
		co_resume(t);			/* 运行到让出或结束；结束则回收栈、归还上下文 */
	}
	co_fire_timers(co_now_ns());		/* 触发已到期的定时器 */
	if (co_live == 0 && co_nwatch == 0) {
		break;
	}

	/* timeout = 最近定时器的剩余时间；没有则为 NULL（永久） */
	int n = php_poll_wait(co_poll, events, 128, tsp);	/* 唯一真正阻塞的地方 */
	if (n < 0) {
		if (errno == EINTR) {
			co_interrupt_one_wait();	/* 唤醒一个可被信号中断的等待，让它返回 EINTR */
			continue;
		}
		break;
	}
	for (int i = 0; i < n; i++) {
		co_dispatch(&events[i], event_generations[i], &wake_queue);
	}
	/* 整批事件分发完之后再统一唤醒，避免提前摘掉协程在其他 fd 上的等待记录 */
	while (wake_queue) { ... co_wake(c, PHP_CORO_READY); }
}
```

几个要点：

- **事件循环复用 PHP 8.6 自带的 `main/poll`**（`php_poll_ctx`，epoll 后端），没有引入 libevent。
- **就绪队列有预算（64）**。持续有协程只让出 1 ms 的情况下，也保证定时器、fd 事件和调度器 watcher 能被处理。
- **定时器是最小堆**，`CLOCK_MONOTONIC`。每个协程最多一个定时器，并在协程里记录它在堆中的下标。被 fd 事件提前唤醒时，按下标把定时器从堆里删掉。这一点是必须的：堆里存的是 `php_coro *`，协程结束后会被释放，残留的定时器项会造成释放后访问。
- **fd 等待表**按 fd 下标索引，每个 fd 一条等待者链表，同一个 fd 上读等待者和写等待者可以并存。epoll 使用水平触发，每次唤醒后按剩余等待者重新计算监听事件。
- **等待记录放在等待者自己的栈上**。协程挂起期间栈仍然有效，所以不需要额外分配。
- fd 表项永不释放，并带有 generation 计数：epoll 返回的一批事件里可能还引用着某个表项，而对应的 fd 可能已被关闭、编号被复用。

### 4.4 为什么不看 `zend_fiber_switch_blocked()`

这是第一次运行测试时暴露的问题。`zend_fiber_shutdown()` 在**每个请求结束时**调用 `zend_fiber_switch_block()`，直到下一个请求的 `zend_fiber_init()` 才清除。于是池中复用的上下文，在 `php_request_startup()` 之前和 `php_request_shutdown()` 之后都显示“禁止切换”——而 FPM 恰好要在这两个窗口里让出（读 FastCGI 请求头、写响应）。

如果 `php_coro_can_yield()` 参考这个标志，复用的上下文在这些阶段会悄悄退化成同步等待。结果仍然“正确”，但并发失效，很难发现。当时的失败现象完全吻合：池里正好有 6 个上下文，前 6 个协程全部拿不到并发，第 7 个起（新建的上下文）才正常。

Fiber 需要这个标志是因为多个 Fiber 共用一个执行器。协程之间不共享执行器，所以判定只看 3.3 节的四个条件。

---

## 5. 第三层：请求状态隔离

这是整个改造里最“不显然”的部分。C 栈切换只解决了“执行到哪里”的问题，没有解决“数据是谁的”问题。

### 5.1 问题：全局状态只有一份

PHP 内核和扩展大量使用全局状态：`EG`（执行器）、`CG`（编译器）、`PG`（核心）、`SG`（SAPI）、各扩展的 `MG`/`PG`……非 ZTS 构建里它们是进程唯一的全局变量。两个请求在同一进程里交错执行时，请求 B 会看到请求 A 的函数表、符号表、`ini_set` 结果、当前目录。

所以协程版**要求 ZTS 构建**。ZTS 把这些全局放进 TSRM 条目（一个条目相当于一个“虚拟线程”的全部 PHP 状态）。但是 ZTS 的条目是以**线程**为键的：同一线程只有一个“当前条目”。而我们需要在**同一线程上有多个条目**，并在切换协程时换入换出。

### 5.2 `EG`、`CG`、`PG`、`SG` 这些宏是什么

理解隔离方案之前，需要先看清这几个宏在 PHP 里是怎样展开的。它们不是变量，而是访问“当前线程的那份全局结构”的快捷方式。

**非 ZTS 构建**：宏就是普通全局变量的字段，整个进程只有一份。

```c
# define EG(v) (executor_globals.v)		/* EG(x) 就是 executor_globals.x */
# define CG(v) (compiler_globals.v)
```

**ZTS 构建**：宏展开为“当前 TSRM 条目的指针 + 一个偏移量”。

```c
/* Zend/zend_globals_macros.h */
# define EG(v) ZEND_TSRMG_FAST(ZEND_EG_OFFSET, zend_executor_globals *, v)
# define CG(v) ZEND_TSRMG_FAST(ZEND_CG_OFFSET, zend_compiler_globals *, v)
/* main/php_globals.h、main/SAPI.h */
# define PG(v) ZEND_TSRMG_FAST(core_globals_offset, php_core_globals *, v)
# define SG(v) ZEND_TSRMG_FAST(sapi_globals_offset, sapi_globals_struct *, v)
/* TSRM/TSRM.h，最终展开 */
#define TSRMG_FAST_BULK(offset, type)  ((type) (((char*) tsrm_get_ls_cache())+(offset)))
```

以 `EG(current_execute_data)` 为例，它实际计算的是：

```c
((zend_executor_globals *)((char *)tsrm_get_ls_cache() + ZEND_EG_OFFSET))->current_execute_data
```

其中 `tsrm_get_ls_cache()` 返回“当前线程的 TSRM 条目”的指针。**条目是一块内存，里面装有这个线程的全套 PHP 状态。** 宏本身没有变过，改造前后完全一样；改变的只是这个指针指向哪个条目。

#### 条目的内存布局

一个条目是一整块内存，分三段：

```
entry 指针 ──▶┌──────────────────────────┬─────────────────────────────┬──────────────────┐
               │ 前部保留区               │ tsrm_tls_entry              │ 后部保留区       │
               │ [EG][CG]                 │ storage[] count thread_id … │ [PG][SG]         │
               └──────────────────────────┴─────────────────────────────┴──────────────────┘
                 ▲ 偏移为负（编译期常量）     ▲ tsrm_get_ls_cache() 返回这里  ▲ 偏移为正（启动时确定）

storage[i] ──▶ 各扩展自己的全局结构（OG、各扩展的 MG 等），单独分配，不在条目块内
```

| 宏 | 结构体 | 存放方式 | 主要内容 |
|---|---|---|---|
| `EG` | `zend_executor_globals` | 条目块内，条目指针之前的固定偏移 | 函数表、类表、常量表、全局符号表（`$GLOBALS` 等）、当前调用栈 `current_execute_data`、VM 栈、INI 表、`vm_interrupt`、`timed_out` |
| `CG` | `zend_compiler_globals` | 同上，紧挨着 `EG` | 编译过程中的状态、错误信息 |
| `PG` | `php_core_globals` | 条目块内，条目指针之后 | `display_errors`、`include_path`、`memory_limit`、`max_execution_time`、文件上传相关设置 |
| `SG` | `sapi_globals_struct` | 同上 | `request_info`（URI、请求方法）、`server_context`、`headers_sent`、`cookies` |
| `OG` | `zend_output_globals` | 条目块外，经 `storage[]` 数组间接访问 | 输出缓冲区链表 |
| 各扩展的全局宏（`MG`、扩展自己的 `PG` 等） | 各扩展的模块全局 | 同 `OG`，每个扩展占 `storage[]` 的一项 | 扩展自己的状态 |

`EG`、`CG`、`PG`、`SG` 属于“快资源”：位置在条目块内的固定偏移上，访问时不需要查表。`OG` 和各扩展的全局属于普通资源：先从 `storage[id - 1]` 取出结构体的地址，再访问字段。两种方式有一个共同点：**都以“当前条目”为起点**。

#### “当前条目”存在哪里

条目指针本身不存放在条目里，而是存放在线程级的位置：

- **线程的 TLS 存储槽位**（一个 pthread key）：这是权威存放处，`tsrm_get_ls_cache()` 读的就是它。
- **每个目标文件各有一份的 `_tsrm_ls_cache`**：引擎和 `ext/standard` 的大部分文件编译时开启了 `ZEND_ENABLE_STATIC_TSRMLS_CACHE`，在这些文件里 `EG()` 不调用函数，而是直接读这个 `__thread` 变量。它的值在函数入口处由 `ZEND_TSRMLS_CACHE_UPDATE()` 从上一项刷新。

也就是说，同一个“当前条目”指针，在线程里可能有几十份拷贝：一份在 pthread key 里，其余散布在各个目标文件的 `_tsrm_ls_cache` 里。而 `_tsrm_ls_cache` 是 `__thread` 变量，位于线程的 TLS 段内。

#### 切换时发生了什么

有了上面的结构，切换的原理就很简单：

1. **条目指针换掉，所有宏就都指向了另一个请求。** `tsrm_ctx_install()` 把 pthread key 和 TSRM 自己那份 `_tsrm_ls_cache` 改成目标条目的地址。此后任何 `EG(...)`、`PG(...)`、`OG(...)` 读写的都是目标请求的那份结构。
2. **其他目标文件里的 `_tsrm_ls_cache` 拷贝，由整段 TLS 换入换出带过去。** 这些拷贝位于 TLS 段内，属于“线程”而不属于条目。每个上下文在被切出时保存了自己那一整段 TLS，切回时原样载入，其中的 `_tsrm_ls_cache` 拷贝自然就是这个上下文的条目。
3. **不经过条目的线程局部变量，同样靠整段 TLS 换入换出处理。** `alloc_globals`、`language_scanner_globals`、`spl_autoload_extensions` 这类直接声明为 `ZEND_TLS` 的变量不在任何条目里，宏换指针管不到它们，只有整段替换才能覆盖。

所以第 5.5 节的 `tsrm_ctx_switch()` 做的其实是三件事：保存当前上下文的 TLS 段、载入目标上下文的 TLS 段、把“当前条目”指针改成目标条目。前两件处理 TLS 段里的所有变量（包括各处的 `_tsrm_ls_cache` 拷贝），第三件保证权威的指针与它们一致。

这也解释了切换顺序为什么必须是“先切 TSRM、再跳转”：目标协程恢复执行后的第一段代码就会读 `EG()`（例如入口处设置 `EG(stack_limit)`），此时 `EG()` 必须已经指向它自己的结构。

对业务代码来说，这意味着请求 A 在让出前后看到的 `$GLOBALS`（`EG(symbol_table)`）、`$_SERVER` 的来源（`SG(request_info)`）、`ini_set` 的结果（`EG(ini_directives)`）、尚未输出的内容（`OG`）都来自 A 自己的条目。

### 5.3 `tsrm_ctx_*`：同一线程上的多套上下文

`TSRM/TSRM.c` 新增了一组接口（全部在 `#ifdef ZTS` 内，对原有函数只有三处最小改动）：

```c
void *tsrm_ctx_current(void);		/* 当前上下文 */
void *tsrm_ctx_new(void);			/* 新建一个条目，不放进线程表 */
void  tsrm_ctx_switch(void *ctx);	/* 切换到指定上下文 */
bool  tsrm_ctx_free(void *ctx);
```

`tsrm_ctx_new()` 的做法与“创建一个新线程”等价：把当前 TLS 段保存起来，载入模块的初始映像，然后调用 `allocate_new_resource()` 跑一遍全部资源的构造函数（这会创建该上下文自己的 Zend 内存堆、自己的函数表和类表副本），再把结果保存为新上下文的映像，最后恢复调用者。

### 5.4 难点：不在 TSRM 条目里的线程局部变量

只换 TSRM 条目还不够。源码里有一批变量直接用 `ZEND_TLS` / `__thread` 声明，它们属于**线程**而不属于条目：

| 变量 | 位置 | 性质 |
|---|---|---|
| `alloc_globals`（`mm_heap`） | `Zend/zend_alloc.c` | Zend 内存管理器的当前堆 |
| `language_scanner_globals` | `Zend/zend_language_scanner.c` | 词法扫描器状态 |
| `zend_class_autoload_functions` | `Zend/zend_autoload.c` | 请求级，自动加载回调 |
| `spl_autoload_extensions` | `ext/spl/php_spl.c` | 请求级 |
| pcre 的上下文与缓冲 | `ext/pcre/php_pcre.c` | 缓存，其分配走 `emalloc` |
| lexbor（uri 扩展）的全局 | `ext/uri/uri_parser_whatwg.c` | 每条目一份 |

最初的实现只切换了通过 `ts_allocate_tls_id` 登记的两块（`alloc_globals`、`language_scanner_globals`）。第一次真实运行就崩溃了，报 `zend_mm_heap corrupted`：请求 B 调用 `spl_autoload_extensions()` 时，释放了 A 留在 `spl_autoload_extensions` 里的旧指针。那个指针属于 A 的堆，却被 B 用自己的堆去 `efree`。根因就是其余二十来个 `ZEND_TLS` 变量没有被切换。

逐个变量去切换既容易遗漏，也不可靠：`ZEND_TLS` 的清单会随代码演变。所以采用的办法是——**整段 TLS 换入换出**。

### 5.5 整段 TLS 换入换出

实现位于 `TSRM/TSRM.c`：

1. **运行时定位 TLS 段**。用 `dl_iterate_phdr` 找到包含 TSRM 代码的模块（`libphp.so`，或静态链接的 `php-fpm` 自身），读出它的 `PT_TLS` 的大小、初始映像和 `dlpi_tls_modid`。静态 `php-fpm` 主程序测得约 988 字节。不写死任何偏移。
2. **块基址用 `__tls_get_addr({modid, 0})` 取得**。
3. **切换时交换的是块的内容，不是块的地址**：

```c
/* TSRM/TSRM.c */
TSRM_API void tsrm_ctx_switch(void *ctx)
{
	tsrm_ctx *to = (tsrm_ctx *) ctx;
	tsrm_ctx *from = (tsrm_ctx *) tsrm_ctx_current();
	...
	tsrm_tls_save(from);			/* 当前段 → from 的映像 */
	tsrm_tls_load(to);				/* to 的映像 → 当前段 */
	tsrm_ctx_install(to);			/* pthread key 与 _tsrm_ls_cache 指向 to 的条目 */
}
```

因为地址不变，编译器缓存的 TLS 地址、`storage[]` 里保存的 `&alloc_globals` 都继续有效，不需要修改任何扩展的代码。

4. **描述线程本身的变量不随上下文换**。`tsrm_ctx_cur`、`in_main_thread`、`is_thread_shutdown`、`_tsrm_ls_cache` 这四个变量描述的是线程而不是请求，每次载入映像前后单独保存并写回。

TSRM 有两条独立的“当前条目”路径——快路径 `_tsrm_ls_cache`（一个 `__thread` 变量，`EG()` 等宏走它）和慢路径 `pthread_getspecific`。两条必须同步切换，否则会出现状态分裂。`tsrm_ctx_install()` 同时更新两者。

5. **销毁上下文时先换入再析构**。`alloc_globals_dtor` 释放的是“当前 `__thread` 块里的堆”。如果销毁 A 的上下文时当前装的是 B 的堆，就会错释放。所以 `tsrm_ctx_free()` 先切换到目标上下文，再跑析构函数。

### 5.6 由上下文隔离引出的三处配套修改

每个协程是一个全新的 TSRM 条目，它的初始状态相当于“一个刚启动的线程”。有几样东西原版是“每线程初始化一次”的，需要补上：

| 问题 | 修改 |
|---|---|
| **信号处理表为空。** Zend 的 `SIGG(handlers)` 属于条目。新条目的表是空的，`SIGQUIT` 到达时延迟分发逻辑会把它当成 `SIG_DFL`，直接杀死 worker | 新增 `zend_signal_context_init()`，创建协程上下文时从进程启动时保存的表初始化（期间阻塞 `SIGQUIT`） |
| **INI 表没有继承 SAPI 的设置。** 新条目的 INI 表是模块默认值，没有 `php.ini` 和 FPM 配置的内容 | `zend_ini_copy_source_begin/end()`：以创建线程的 INI 表为模板复制，并对与注册值不同的条目重放一次激活回调（browscap 这类扩展把状态保存在每上下文的全局里，仅复制表不够） |
| **`max_execution_time` 的定时器信号找错请求。** 信号落在调度线程上，此时线程里装的可能是另一个请求的上下文。原版处理函数写的是“当前”的 `EG(timed_out)` | `zend_execute_API.c` 的 `zend_timeout_handler()` 改为由 `si_value` 反推出**定时器所属上下文**的 `EG`，对它置位，而不是当前上下文 |

另外，新上下文的函数表是在 `MINIT` 之后才创建的。调试函数的注册、以及任何“在 `MINIT` 之后向全局函数表加函数”的代码，需要保证新上下文也能拿到。当前的约束是：创建上下文之后不允许再注册新的 TSRM 资源，`dl()` 加载带全局的扩展会直接报错。

### 5.7 进程级状态：不隔离

以下状态属于进程，ZTS 管不到，并发请求之间会互相影响，属于已知限制：`putenv`/`getenv`、`setlocale`、`umask`、`chroot`、信号掩码。当前工作目录是例外：ZTS 使用虚拟 cwd，每个条目独立。

---

## 6. 第四层：接入 FPM

前三层提供了通用能力：协程内核、I/O 劫持、状态隔离。这一层回答“一个 FastCGI 请求怎样跑进协程”。

### 6.1 从“accept 循环”到“监听 fd 进调度器”

原版 worker 的主循环是同步的：

```
while (未达到 pm.max_requests) {
	fcgi_accept_request(request);		/* 阻塞在 accept */
	... php_request_startup(); php_execute_script(); php_request_shutdown(); ...
	fcgi_finish_request(request);
}
```

协程版把它改成事件驱动：

```
worker 启动
 └─ php_coro_init()：创建调度器（epoll）
 └─ php_coro_watch_fd(监听 fd, READ, fpm_coro_listener_ready)   ← 调度器级 watcher
 └─ php_coro_run()

监听 fd 可读（回调运行在调度器上，不在任何请求里）
 └─ fcgi_accept_transport()：非阻塞 accept，得到“原始连接”
 └─ 放入 worker 的连接槽（pending FIFO）；达到 pm.max_coroutines 后取消监听
 └─ fpm_coro_dispatch_one()：有空闲执行槽则立即分发
      └─ fcgi_request_adopt_transport()：把连接交给一个新的 fcgi_request
      └─ php_coro_spawn(fpm_coro_connection, slot)

连接协程（在自己的 TSRM 上下文里）
 └─ fcgi_read_request()：读 FastCGI 记录，数据未到则让出
 └─ fpm_handle_request()：php_request_startup → 执行脚本 → php_request_shutdown
 └─ fcgi_finish_request()：写响应，对端缓冲区满则让出
 └─ keepalive：在“本连接有新请求”和“有新连接等待接入”之间同时等待
 └─ 连接结束：释放槽位、恢复监听、分发下一个 pending 连接
```

配套的改动：

- **监听 fd 设为非阻塞**。多个 worker 共享同一个监听 fd 的打开文件描述，所以必须在 fork 之前统一设置。
- **`fcgi_accept_request()` 拆成两步**：`fcgi_accept_conn()`（单次非阻塞 accept + 白名单检查）和 `fcgi_read_request()`（解析记录，由连接协程调用）。旧函数保留给非协程构建。
- **请求处理体提取为 `fpm_handle_request()`**。原来是 accept 循环里的一大段代码，现在是一个函数，`primary_script`、`zend_file_handle` 这些值成为该协程调用帧上的局部变量，天然按请求隔离。
- **原先的进程级静态变量按归属拆开**：`request_body_fd` 改为 `ZEND_TLS`（随上下文切换）；客户端地址从全局 `client_sa` 移入各自的 `fcgi_request`；访问日志用的流从静态改为每次调用的局部变量。
- **FastCGI 回调带上请求身份**。`fcgi_init_request_ex()` 的回调接收触发事件的 `fcgi_request *`，scoreboard 的更新函数变为 `fpm_request_*_for(request)`。协程构建下，不带身份的旧式调用会被拒绝并回收 worker，防止某个请求的生命周期事件写到另一个请求的记录上。

### 6.2 `pm.max_coroutines`

新增一个 FPM 配置项，默认 `1`：

| 值 | 行为 |
|---|---|
| `1`（默认） | 与原版 FPM 行为一致，作为回归基线 |
| `2` | 同一 worker 可同时执行两个请求（各自在一条 FastCGI 连接上） |

上限是 2，因为 scoreboard 里每个 worker 固定有两个请求槽，超时、慢日志、状态页都按这两个槽建模。不支持单连接上的 FastCGI multiplexing。

### 6.3 每请求一份的管理状态

FPM 的很多机制默认“一个 worker 同时只有一个请求”。并发后必须改成按请求区分：

| 机制 | 改造 |
|---|---|
| **scoreboard** | 每个 worker 增加两个带代际编号（generation key）的请求槽。每个有效的 `BEGIN_REQUEST` 分配一个新编号，请求的阶段、URI、时长都写在自己的槽里。旧的进程级字段保留为兼容视图；两个槽同时占用时，进程级状态显示为 `Unknown`，不把某个请求的状态冒充成整个进程的 |
| **`pm` 状态统计** | worker 的 busy/idle 按“忙碌连接数 0↔1”的边沿更新，同一条 keepalive 连接上的连续请求不重复计数 |
| **`pm.max_requests`** | 按已处理的应用请求数计数，达到阈值后停止接收新连接，等在途请求完成后回收 worker |
| **慢日志** | 见 6.4 |
| **`request_terminate_timeout`** | 见 6.5 |
| **SIGQUIT（平滑停止）** | 信号处理函数只设置标志。调度器里的 monitor 协程每 20 ms 检查一次，取消监听、关闭尚未接入的连接；正在执行的请求完成并写出响应后才退出 |
| **访问日志** | `%R`（客户端 IP）从当前请求对象读取，而不是全局变量 |

代际编号是这一块的核心概念。它是一个单调递增的整数，用来回答“这条记录还是不是同一个请求”：槽位会被复用，`fcgi_request *` 指针可能被回收后重新分配，只有编号能可靠地区分“第 N 个请求”和“第 N+1 个请求”。所有跨协程、跨进程的 mailbox 都以它为键。

### 6.4 慢日志：不暂停进程也能抓栈

原版慢日志的做法是 master 用 `ptrace` 暂停 worker，读取它的 Zend 栈。并发时暂停整个进程会连带冻结同 worker 的其他请求，而且此时进程里有多份 `EG`，master 不知道该读哪一份。

协程版改用协作式快照：

```
master 心跳：发现请求超过 request_slowlog_timeout
 └─ 在该请求的 scoreboard 槽里写入 trace mailbox（带请求编号）

worker 的 monitor 协程（每 20 ms）
 └─ 发现 mailbox，向该请求所属上下文的 EG(vm_interrupt) 置位

该请求的协程：运行到 Zend VM 的安全点
 └─ 中断回调检查“有没有发给我的 mailbox”
 └─ 在自己的上下文里遍历 EG(current_execute_data)，把最多 32 帧的函数名、文件、行号
    复制成不含任何指针的纯数据，写入共享内存

master：从共享内存读出快照，格式化写入慢日志
```

关键在于快照是**由请求自己、在自己的上下文里**采集的，所以读到的必然是正确的 `EG`。master 只处理共享内存里的纯数据，不解引用 worker 的任何指针。

保底路径：如果请求在 CPU 上死循环，调度器得不到运行，`request_slowlog_trace_grace`（默认 2 s）之后回退到 `ptrace`。回退时按请求编号从 scoreboard 里取出该上下文的 `EG` 地址去读。

### 6.5 `request_terminate_timeout`：协作式取消

默认行为与原版相同：超时后回收整个 worker。开启 `request_terminate_timeout_cooperative = yes` 后，对正在等待 I/O 的请求可以只取消这一个请求：

1. master 在该请求的槽里写入 terminate mailbox。
2. monitor 协程向请求所属上下文的 `EG(vm_interrupt)` 置位。
3. 请求到达 VM 安全点后执行 `zend_bailout()`，走正常的请求结束和关闭流程。
4. worker 保留，继续服务其他请求。

为此，劫持层的等待被改成**最多 20 ms 一片**，每片结束时检查是否有发给本请求的取消。否则一个正在等 MySQL 返回（可能等很久）的请求，要等 I/O 返回后才能到达安全点。`curl_exec()` 另外用 libcurl 的进度回调中止传输，因为 libcurl 收到 `ECANCELED` 后的处理是改用零超时反复重试。

取消传播还需要上层配合：读取被取消时必须返回失败，不能把“读了一半”当成“读完了”。这解释了为什么有一批扩展有少量改动：

| 位置 | 取消时的行为 |
|---|---|
| `file_get_contents`、`fgetcsv`、`file()`、`readfile`、`fpassthru`、`stream_get_contents` | 返回 `false` / `-1`，不把已读的前缀当作完整结果 |
| `SplFileObject` | 抛出读取异常，不当作迭代结束 |
| PDO 的 LOB 参数、`SQLite3Stmt` 的 BLOB 绑定 | 语句执行失败，不把截断的内容绑定为 `NULL` |
| `Dom\HTMLDocument::createFromFile()` | 抛异常，不返回由残缺 HTML 构造的文档 |
| OpenSSL TLS 流 | 传播取消并恢复 socket 的阻塞状态 |
| SOAP、FTP、Tidy | 响应体未读完时按读取失败处理 |

这些改动都在 `#ifdef PHP_COROUTINE` 内，只在取消发生时才有不同的返回值。

### 6.6 DNS

`getaddrinfo` 在 glibc 内部使用不可插入的内部符号，无法劫持。协程构建下，经过 `php_network_getaddresses()` 的解析（`fsockopen`、流、curl 的 PHP 侧路径）会交给一个后台线程执行，协程等待完成管道，不阻塞调度器。

---

## 7. 扩展兼容性

| 分类 | 扩展 / 路径 | 说明 |
|---|---|---|
| **无需修改，自动受益** | mysqlnd（mysqli、pdo_mysql）、curl、openssl、sockets、ftp、pgsql、HTTP 流 | 它们的等待最终落到被劫持的 `poll`/`read`/`write` 上 |
| **轮询加退避** | session 文件锁、`flock()`、`proc_close` | `flock` / `F_SETLKW` / `waitpid` 钩子 |
| **取消传播适配** | 标准扩展的文件读取、PDO、Spl、Dom、SOAP、Tidy、FTP、OpenSSL、curl | 只在协作式取消开启且取消实际发生时才有不同行为 |
| **保持阻塞，不让出** | 普通文件读写、`include`、sqlite3 / pdo_sqlite、`gethostbyname` 旧接口 | 没有可以等待的 fd |
| **纯计算** | mbstring、dom、json、hash 等 | 不涉及 I/O |

mysqlnd、curl、openssl 都走 PHP 的流层或直接调用 libc，所以没有为协程修改它们的连接逻辑。

---

## 8. 两个请求的完整时序

以 `pm.max_coroutines = 2`、同一 worker 先后接到请求 A 和 B 为例，A 里执行 `mysqli->query()`，B 里执行 `curl_exec()`：

```
时间 ─────────────────────────────────────────────────────────────────▶

调度器     运行A ──▶ 运行B ──▶ epoll_wait ──▶ 运行A ──▶ epoll_wait ──▶ 运行B ──▶ …

请求 A     发出查询 │           │             读到结果，      │              │
                    └─ recv 让出│             继续执行并结束  │              │
                                │                            │              │
请求 B                          发出请求                      │              读到响应，
                                └─ poll 让出 ─────────────────┼────────────▶ 继续
                                                              │
事件                                             MySQL 响应到达   上游响应到达
```

逐步说明：

1. 调度器恢复 A。A 的 `query()` 通过流层发出 SQL，然后 `recv`。MySQL 还没返回，`recv` 返回 `EAGAIN`。
2. `recv` 钩子调用 `co_io_wait()` → `php_coro_wait_fd_interruptible()`。调度器在 fd 表里记下“A 在等这个 fd 可读”，把 A 的状态置为等待，`co_transfer(A, 调度器)`。此时 A 的整个 C 栈（从 PHP 脚本到 `recv` 的每一层调用帧）和它的 TSRM 上下文都原样保留。
3. 调度器从就绪队列取出 B 并恢复。`tsrm_ctx_switch(B)` 之后，`EG()` 指向 B 的执行器。B 执行 `curl_exec()`，libcurl 在内部调用 `poll()`，同样让出。
4. 没有可运行的协程，调度器进入 `epoll_wait`。进程此时确实在睡眠，但原因是“所有请求都在等 I/O”，而不是“一个请求在等，其他请求排队”。
5. MySQL 的响应到达，epoll 报告 A 等待的 fd 可读。调度器唤醒 A：取消它的定时器、从 fd 等待链表摘除、放入就绪队列。
6. 调度器恢复 A。`tsrm_ctx_switch(A)`，跳转到 A 的栈，`co_io_wait()` 返回“就绪”，`recv` 钩子重试真实的 `recv`，拿到数据，沿着原来的调用栈逐层返回到 PHP 脚本。对脚本来说，`query()` 只是花了一些时间才返回。

A 的查询结果只会出现在 A 的连接上：MySQL 连接是 A 的请求里的资源，属于 A 的上下文；A 让出期间没有任何代码在 A 的上下文里运行。这也是“链路一致性”的保证方式——不是靠给数据打标签，而是靠**每个请求有独立的全部状态**。

---

## 9. 改动范围

相对原版的源码改动（不含测试和构建产物）：

| 位置 | 规模 | 内容 |
|---|---|---|
| `main/coro/`（新增） | 约 3900 行 | `coro_core.c` 调度器与切换、`coro_hook.c` 劫持层、`coro_debug.c` 仅调试构建的测试函数、`php_coro.h` |
| `TSRM/TSRM.c`、`TSRM.h` | +465 行 | `tsrm_ctx_*`，整段 TLS 换入换出 |
| `main/fastcgi.c`、`fastcgi.h` | +920 行 | 非阻塞 accept、分步读请求、带请求身份的回调、原始连接所有权接口 |
| `sapi/fpm/fpm/fpm_main.c` | +2460 行 | 监听 watcher、连接协程、连接槽、shutdown monitor，以及仅在调试构建编译的自检代码 |
| `sapi/fpm/fpm/fpm_request.c`、`.h`、`fpm_scoreboard.h`、`fpm_status.c`、`.h` | +5000 行 | 按请求编号的 scoreboard 槽、状态页、慢日志和超时的 mailbox |
| `sapi/fpm/fpm/` 其余 | 约 +410 行 | `pm.max_coroutines` 配置、监听 fd 非阻塞、SIGQUIT、访问日志、慢日志读取、事件队列回滚 |
| `main/network.c`、`php_network.h`、`ext/standard/dns.c` | +416 行 | 后台 DNS 线程 |
| `main/streams/`、`main/io/`、`main/main.c` | 约 +230 行 | 取消传播、零拷贝发送的背压、调试函数注册 |
| `Zend/` | +107 行 | 信号处理表初始化、INI 表继承、超时信号定位所属上下文 |
| `ext/` 下的取消传播适配 | 约 +320 行 | 标准扩展、curl、openssl、ftp、dom、hash、pdo |
| `configure.ac` | +30 行 | `--enable-coroutine` 开关 |

`Zend` 虚拟机本身（`zend_vm_execute.h`、编译器、词法和语法文件）没有修改。

---

## 10. 验证

改造的正确性不能只靠“并发跑起来了”，还要证明“不协程时与原版一致”和“并发时请求不串”。主要的验证手段：

| 验证 | 做法 | 结果 |
|---|---|---|
| C 层单元测试 | `phpcotest/c/`，直接用 libc 调用和 `zend_eval_string`，不含任何协程 API | 协程核心 99/99、I/O 劫持 185 项断言、TSRM 69/69、FastCGI 220/220，零失败 |
| 变异测试 | 每次故意改坏一处（如去掉 `flock` 轮询、`F_GETFL` 不隐藏标志、切换时不换上下文），确认测试能发现 | 钩子层 9 条中 8 条被发现；内核 4 条全部被发现 |
| 全量 PHPT | 23836 个官方用例，逐用例与原版对比 | 18974 通过；13 个失败与原版完全相同，没有协程独有的失败 |
| 关闭协程的构建 | 用同一份源码不加 `--enable-coroutine` 编译并跑 FPM 测试 | 与原版一致 |
| FPM 集成 | `phpcotest/test_fpm_sigquit.py`：并发、超时隔离、`max_requests`、SIGQUIT、慢日志 | debug 69 项通过；Release 安装目录 62 项通过 |
| 链路一致性 | `phpcotest/test_chain_identity.py`：真实 MySQL 与 Redis，同一 worker 内 A、B 两个请求并发，中间穿插让出点 | 连接 ID、会话变量、键前后一致，互不串扰；phpredis 的阻塞 `BRPOP` 让出期间另一请求完成 |
| 内存安全 | AddressSanitizer 构建 + valgrind | ASan 零报告；valgrind 下 worker 0 个内存错误块 |
| 压测 | 8 客户端混合请求 90 s | 7188 个请求零失败，worker RSS 约 34 MB 且趋稳 |

吞吐方面，单 worker 在 I/O 等待类请求上约为原版的 2 倍（上限即 `pm.max_coroutines = 2`），CPU 密集类请求没有退化。

有一项需要如实说明：一处“让出前把 fd 表字段复制到局部变量”的修复，变异测试**发现不了**。它防的是 fd 表扩容后的悬空指针，而被释放的内存往往仍映射着、内容还是旧值，功能上看不出异常。这一处只能靠代码审查和 ASan 保证。

---

## 11. 边界与已知限制

**设计如此：**

- 只有经过劫持层的等待才会让出。CPU 密集计算、普通磁盘文件读写、不经过 libc 的阻塞调用不会让出，会让同 worker 的其他请求等到它结束。
- `pm.max_coroutines` 最大为 2；不支持单连接 multiplexing；没有提供给 PHP 代码的协程 API。
- 进程级状态（环境变量、locale、信号掩码）在并发请求之间不隔离。
- 两个请求并发时慢日志不抓栈（有意的保守选择）；worker 级强制终止会波及同一 worker 的其他请求。

**平台与构建：**

- 仅支持 Linux + ZTS + boost.context 汇编，不支持 CET shadow stack。
- 扩展必须静态编入。共享扩展有自己的 TLS 段和自己的 `_tsrm_ls_cache` 副本，不会被切换。phpredis 的 `.so` 经链路一致性测试验证可用，但它属于例外而非通则。
- 创建上下文之后不能再 `dl()` 加载带全局的扩展。
- 二进制要求 glibc ≥ 2.27，即 CentOS / RHEL 8 及以上。

**协作式取消的限制：**

- `zend_bailout()` 不是异常展开：`finally` 块会被跳过，不能依赖它释放事务或锁。
- 如果扩展在自己的 `zend_try` 里捕获了 bailout，FPM 无法识别，请求可能继续执行。因此该选项默认关闭，只适用于扩展集合经过审计的 pool。
- 不让出的请求在 `request_terminate_timeout_grace` 之后仍然回收整个 worker。

**未覆盖：**

- `--enable-embed=shared` 布局下，ASan 观察到一处 worker 退出时的释放后访问，根因未定位。正式安装不使用该布局。
- 后台 DNS 线程的取消路径、macOS 非 Linux 回退路径没有专项测试。

---

## 12. 设计取舍回顾

| 决策 | 选择 | 放弃的方案及原因 |
|---|---|---|
| 拦截位置 | libc 符号 | 改各扩展：工作量大，覆盖不到 libcurl/libssl。改 syscalls（`LD_PRELOAD` 或 seccomp）：需要额外部署步骤 |
| 上下文切换 | 直接用 `make_fcontext` / `jump_fcontext` | 复用 Fiber 的切换函数：它依赖 TLS 传参，并且要保存 `EG` 子集，而协程各有一份 `EG` |
| 状态隔离 | ZTS + 每请求一个 TSRM 上下文，整段 TLS 换入换出 | 手工切换 `EG` 子集：无法枚举完整，极易遗漏。逐个切换 `ZEND_TLS` 变量：首次运行即堆损坏 |
| 事件循环 | 复用 `main/poll` | 引入 libevent：增加依赖，而 PHP 8.6 已有 epoll 封装 |
| 请求粒度 | 一个请求 = 一个协程 | 在请求内部提供 `go()` 式 API：需要业务代码改写，违背“零改动” |
| fd 登记 | 协程内首次使用时惰性登记 | 创建时登记：会把 `proc_open` 子进程继承的管道端也变成非阻塞 |
| 让出判定 | 只看“是否在协程内、是否调度线程、是否 fork 子进程” | 参考 Fiber 的禁止切换标志：复用的上下文在请求前后窗口会悄悄失去并发 |
| 慢日志 | 请求在自己的上下文里采集快照 | 继续 `ptrace`：会暂停整个 worker，且无法确定读哪份 `EG` |
| 并发上限 | 2 | 更大的上限：scoreboard、超时、慢日志都按两个请求槽建模，扩大上限需要重新设计这些部分 |

贯穿全部决策的原则有两条。第一，**能复用的就不新写**：栈切换用 Fiber 的汇编，事件循环用 `main/poll`，状态隔离用 ZTS 的条目机制，改动集中在这三者之间的连接处。第二，**不确定的地方宁可保守**：身份不明的生命周期调用、计数对不上的连接账本、无法确定归属的慢日志，一律拒绝并回收 worker，而不是猜测着继续执行。
