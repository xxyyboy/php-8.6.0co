#!/usr/bin/env python3
"""变异测试：每次只改一处源码、重编、运行 C 级测试，期望测试失败；结束后还原并复验回到全绿。

用来证明测试对被测机制是敏感的，而不只是碰巧通过。存活的变异 = 测试缺口，必须如实报告。

  ./run_mutations.py hook                 跑 coro_hook.c 的全部变异
  ./run_mutations.py core                 跑 coro_core.c 的全部变异
  ./run_mutations.py hook flock_nopoll    只跑指定的变异
  ./run_mutations.py --list

安全措施：
  * 开始前备份被改文件；结束时（含异常、Ctrl-C）一律还原，校验 md5，并重编一次，保证留下的是正确版本。
  * 变异版测试在独立进程组里运行，带 SIGKILL 超时（死锁类变异预期会挂住），超时后整组清理。
  * 不使用 pkill。
  * 只改 main/coro 下的一个文件，且每个变异的原文必须恰好出现一次，否则跳过并报告。
"""
import os
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mutlib import (MUTATIONS, OUT, TARGETS, TIMEOUT, backup, compile_test, first_fails, md5, rebuild, run_test)


def main():
    if "--list" in sys.argv:
        for w, d in MUTATIONS.items():
            for k, v in d.items():
                print("%s/%s: %s" % (w, k, v[0]))
        return 0
    if len(sys.argv) < 2 or sys.argv[1] not in TARGETS:
        print(__doc__)
        return 2

    which = sys.argv[1]
    file, test, args = TARGETS[which]
    names = sys.argv[2:] or list(MUTATIONS[which])
    for n in names:
        if n not in MUTATIONS[which]:
            print("未知变异: " + n)
            return 2

    good, good_md5 = backup(file, os.path.basename(file))
    good_src = open(good).read()
    results = []
    final_state = "未知"

    try:
        print("基线（未变异）：")
        print("  构建: " + rebuild())
        ok, err = compile_test(test)
        if not ok:
            print("  测试程序编译失败:\n" + err)
            return 3
        r = run_test(test, args)
        print("  rc=%s PASS=%d FAIL=%d timeout=%s" % (r["rc"], r["pass"], r["fail"], r["timeout"]))
        if r["rc"] != 0 or r["fail"]:
            print("  基线本身不绿，变异测试无意义，中止")
            return 3
        base_pass = r["pass"]

        for name in names:
            desc, old, new, expect = MUTATIONS[which][name]
            print("\n### %s: %s" % (name, desc))
            if good_src.count(old) != 1:
                print("  跳过：原文在源码中出现 %d 次（应恰好 1 次），变异定义需要更新" % good_src.count(old))
                results.append((name, "SKIP", "原文出现 %d 次" % good_src.count(old)))
                continue
            open(file, "w").write(good_src.replace(old, new))
            b = rebuild()
            print("  构建: " + b)
            if b != "BUILD_OK":
                results.append((name, "SKIP", "变异版本编译失败"))
                continue
            ok, err = compile_test(test)
            if not ok:
                results.append((name, "SKIP", "测试程序编译失败"))
                continue
            r = run_test(test, args)
            how = []
            if r["timeout"]:
                how.append("挂死(超时 %ds)" % TIMEOUT)
            elif r["crash"]:
                how.append("崩溃/断言(rc=%s)" % r["rc"])
            if r["fail"]:
                how.append("%d 项失败" % r["fail"])
            if r["rc"] != 0 and not how:
                how.append("退出码 %s" % r["rc"])
            killed = bool(how)
            print("  rc=%s PASS=%d(基线 %d) FAIL=%d  → %s" % (
                r["rc"], r["pass"], base_pass, r["fail"],
                "被抓到: " + ", ".join(how) if killed else "**存活：测试没有发现这个变异**"))
            for l in first_fails(r["out"]):
                print("    " + l)
            if not killed:
                print("    预期应抓到: " + expect)
            results.append((name, "KILLED" if killed else "SURVIVED", ", ".join(how)))
    finally:
        shutil.copy(good, file)
        restored = md5(file) == good_md5
        print("\n还原 %s: md5 %s" % (os.path.basename(file), "一致" if restored else "**不一致，请手工检查**"))
        if restored:
            b = rebuild()
            ok, _ = compile_test(test)
            r = run_test(test, args) if ok else None
            final_state = "构建 %s，测试 %s" % (
                b, ("rc=%s PASS=%d FAIL=%d" % (r["rc"], r["pass"], r["fail"])) if r else "编译失败")
            print("还原后复验: " + final_state)

    print("\n================ 汇总 (%s) ================" % which)
    for name, status, note in results:
        print("  %-24s %-9s %s" % (name, status, note))
    k = sum(1 for _, s, _ in results if s == "KILLED")
    sv = [n for n, s, _ in results if s == "SURVIVED"]
    sk = [n for n, s, _ in results if s == "SKIP"]
    print("  被抓到 %d / %d；存活 %d%s；跳过 %d" % (k, len(results), len(sv), (" " + str(sv)) if sv else "", len(sk)))
    return 0 if not sv else 1


if __name__ == "__main__":
    sys.exit(main())
