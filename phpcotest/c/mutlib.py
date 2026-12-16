"""变异定义与底层辅助（由 run_mutations.py 使用）。

每个变异 = (说明, 原文, 替换文, 预期哪类测试应当失败)。原文必须在源文件里恰好出现一次，否则该变异被跳过并报告，
这样源码改动导致变异"打空"时不会被误当成"测试没抓到"。
"""
import hashlib
import os
import shutil
import signal
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = "/sddata/DEV/php/php-8.6.0co"
BUILD = "/sddata/DEV/php/build-co-dbg"
PREFIX = BUILD + "/inst"
DEPS = "/sddata/DEV/php/build-deps"
OUT = os.environ.get("OUT", "/tmp/phpco_mut")
UPSTREAM = os.path.normpath(os.path.join(HERE, "..", "upstream.py"))
TIMEOUT = int(os.environ.get("MUT_TIMEOUT", "50"))

TARGETS = {
    "hook": (SRC + "/main/coro/coro_hook.c", "test_coro_hook", [UPSTREAM]),
    "core": (SRC + "/main/coro/coro_core.c", "test_coro_core", []),
}

MUTATIONS = {
    "hook": {
        "flock_nopoll": (
            "flock 直接透传阻塞版（不轮询）",
            "if ((op & (LOCK_NB | LOCK_UN)) || !co_hooks_on() || !php_coro_can_yield()) {",
            "if (1) { /* MUTATION */",
            "第 5、7 节：同进程两个 open 的 flock 死锁",
        ),
        "waitpid_nopoll": (
            "waitpid 直接透传阻塞版",
            "if ((options & WNOHANG) || !co_hooks_on() || !php_coro_can_yield()) {",
            "if (1) { /* MUTATION */",
            "第 5 节：waitpid 阻塞整个 worker，6 个子进程串行",
        ),
        "fcntl_nohide": (
            "F_GETFL 不再隐藏我们加上的 O_NONBLOCK",
            "r &= ~O_NONBLOCK;\t\t/* hide what we did */",
            "/* MUTATION: leave O_NONBLOCK visible */",
            "第 3 节：fcntl 虚拟化",
        ),
        "no_rcvtimeo": (
            "setsockopt(SO_RCVTIMEO) 不再记录",
            "if (r == 0 && level == SOL_SOCKET && (opt == SO_RCVTIMEO || opt == SO_SNDTIMEO)",
            "if (0 /* MUTATION */ && r == 0 && level == SOL_SOCKET && (opt == SO_RCVTIMEO || opt == SO_SNDTIMEO)",
            "第 3 节：SO_RCVTIMEO 不被兑现",
        ),
        "fcntl_setfl_ignored": (
            "F_SETFL 不再记录用户设置的 O_NONBLOCK",
            "h->user_nb = (arg & O_NONBLOCK) != 0;",
            "/* MUTATION: user_nb never recorded */",
            "第 3 节：程序自己设非阻塞后应得到 EAGAIN，却被钩子当阻塞等待",
        ),
        "write_not_waiting": (
            "write 遇到 EAGAIN 不等待",
            "CO_RETRY(fd, POLLOUT, tmo, real_write(fd, (const char *) buf + done, n - done))",
            "({ ssize_t _x = real_write(fd, (const char *) buf + done, n - done); _x; /* MUTATION: no wait on EAGAIN */ })",
            "第 4 节：512KB 大块写写不够",
        ),
        "close_no_notify": (
            "close 不再通知调度器",
            "\t\tphp_coro_fd_closed(fd);\n\t\thfd_forget(fd);\n\t}\n\treturn real_close(fd);",
            "\t\t/* MUTATION: no php_coro_fd_closed */\n\t\thfd_forget(fd);\n\t}\n\treturn real_close(fd);",
            "第 4 节：fd 被别的协程 close，等待者永远不被唤醒",
        ),
        "hfd_stale_ptr": (
            "写循环里每轮重新读 h->snd_ms（让出后 h 可能悬空）",
            "\tconst int tmo = h->snd_ms;\t\t\t\t/* h may dangle once we yield (see hfd_slot), copy what we need */\n\n\twhile (done < n) {\n\t\tssize_t r = CO_RETRY(fd, POLLOUT, tmo, real_write(",
            "\twhile (done < n) {\n\t\tssize_t r = CO_RETRY(fd, POLLOUT, h->snd_ms, real_write(",
            "第 4 节：写期间 fd 表 realloc，读已释放内存（结果可能不稳定）",
        ),
        "poll_no_recheck": (
            "poll 醒来后不再问内核，直接当作就绪",
            "\t\t/* READY, or CANCEL (an fd was closed, so poll() reports POLLNVAL for it): look at the kernel again */",
            "\t\tresult = 1; break; /* MUTATION: trust the wake-up without asking the kernel */",
            "第 2 节：revents 没有被填充",
        ),
    },
    "core": {
        "core_no_tsrm_switch": (
            "切换时不换 TSRM 上下文",
            "\tif (from->rc != to->rc) {\n\t\ttsrm_ctx_switch(to->rc);\n\t}",
            "\t/* MUTATION */",
            "第 1 节：各请求的 EG/CG 串在一起，几乎所有用例",
        ),
        "core_no_stack_limit": (
            "协程入口不设置栈限制",
            "\tco_set_stack_limit(self);",
            "\t/* MUTATION */",
            "第 4 节：深递归不再得到 Error，或栈检查指向线程栈",
        ),
        "core_stale_timer_kept": (
            "过期的定时器不被识别为作废",
            "\treturn t->gen != t->co->gen || t->co->state != CO_WAITING;",
            "\treturn false; /* MUTATION: never treat a timer as stale */",
            "定时器堆只增不减；co_wake 见目标不是 WAITING 就丢弃，功能上等价（见 PHPCO.md 4.13.4）",
        ),
        "core_forked_ignored": (
            "子进程里仍然允许让出",
            "\treturn co_inited && !co_forked && co_cur != NULL && pthread_equal(pthread_self(), co_thread);",
            "\treturn co_inited && co_cur != NULL && pthread_equal(pthread_self(), co_thread); /* MUTATION */",
            "第 5c 节：协程里 fork 出的子进程必须拒绝让出",
        ),
    },
}


def md5(path):
    return hashlib.md5(open(path, "rb").read()).hexdigest()


def sh(cmd):
    return subprocess.run(cmd, shell=True, capture_output=True, text=True)


def rebuild():
    sh("cd %s && STEP=make ./build.sh %s %s %s --enable-zts --enable-debug --enable-embed=shared --enable-coroutine"
       % (DEPS, SRC, BUILD, PREFIX))
    return open(BUILD + "/done.flag").read().split("\n")[0].strip()


def compile_test(test):
    inc = " ".join("-I%s/include/php%s" % (PREFIX, d) for d in ("", "/main", "/TSRM", "/Zend", "/ext", "/sapi/embed"))
    r = sh("gcc -g -O0 -D_GNU_SOURCE %s %s/%s.c -o %s/%s -L%s/lib -lphp -lpthread -Wl,-rpath,%s/lib -Wl,-rpath,%s/lib"
           % (inc, HERE, test, OUT, test, PREFIX, PREFIX, DEPS))
    return r.returncode == 0, r.stderr


def reap_upstream():
    """测试被杀后它 fork 的 upstream.py 可能残留：只按命令行精确回收本套测试用的 18766 端口实例。"""
    for line in sh("ps -eo pid,args").stdout.splitlines()[1:]:
        pid, _, cmd = line.strip().partition(" ")
        if "upstream.py" in cmd and "18766" in cmd:
            try:
                os.kill(int(pid), signal.SIGTERM)
            except (ProcessLookupError, ValueError):
                pass


def run_test(test, args):
    """独立进程组运行，超时后整组 SIGKILL。返回 dict。"""
    outp, errp = OUT + "/mut.out", OUT + "/mut.err"
    timed_out = False
    with open(outp, "w") as fo, open(errp, "w") as fe:
        p = subprocess.Popen([OUT + "/" + test] + args, stdout=fo, stderr=fe, start_new_session=True)
        try:
            p.wait(timeout=TIMEOUT)
        except subprocess.TimeoutExpired:
            timed_out = True
            try:
                os.killpg(p.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
            p.wait()
    reap_upstream()
    out = open(outp, errors="replace").read()
    err = open(errp, errors="replace").read()
    return {"rc": p.returncode, "pass": out.count("[PASS]"), "fail": out.count("[FAIL]"),
            "timeout": timed_out, "out": out, "err": err,
            "crash": (p.returncode is not None and p.returncode < 0) or "Assertion" in err or "corrupt" in err}


def first_fails(out, n=3):
    return [l.strip()[:110] for l in out.splitlines() if "[FAIL]" in l][:n]


def backup(file, name):
    os.makedirs(OUT, exist_ok=True)
    good = OUT + "/" + name + ".good"
    shutil.copy(file, good)
    return good, md5(file)
