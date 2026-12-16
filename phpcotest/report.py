#!/usr/bin/env python3
"""把 bench.py 产生的 JSON 结果生成 Markdown 报告。

用法:
  report.py results/baseline-zts-w1.json                       # 单份报告
  report.py results/baseline-zts-w1.json results/co-w1-c64.json --out REPORT.md   # 对比报告
  第一个文件是基线，第二个是被比较对象；比较表给出 吞吐倍数、p50 与 p99 倍数、重叠度。

重叠度 = (每个请求的理论最短耗时 × 请求数) / 整批耗时。
  1.0 表示请求完全串行，越大说明等待越重叠。它与基线、并发度无关，直接说明并发是否生效。
"""
import json
import sys


def load(p):
    with open(p) as f:
        return json.load(f)


def overlap(r):
    if not r.get("floor_ms") or not r.get("total_s"):
        return None
    return (r["floor_ms"] / 1000.0 * r["ok"]) / r["total_s"] if r["ok"] else None


def fmt(x, nd=1):
    return "-" if x is None else ("%.*f" % (nd, x))


def ratio(a, b):
    if not a or not b:
        return "-"
    return "%.2fx" % (b / a)


def env_block(d):
    m = d["meta"]
    return [
        "| 项 | 值 |", "|---|---|",
        "| 标签 | `%s` |" % m["label"],
        "| PHP | %s |" % m["php"],
        "| 安装前缀 | `%s` |" % m["prefix"],
        "| FPM worker 数 (`pm.max_children`) | %d |" % m["workers"],
        "| 协程并发上限 (`pm.max_coroutines`) | %s |" % (m["coroutines"] or "未配置（原版）"),
        "| 样本量 | %s |" % ("快速模式（约 40%）" if m["quick"] else "完整"),
        "| CPU | %s，%d 核 |" % (m["cpu_model"], m["cpus"]),
        "| 内核 | %s |" % m["kernel"],
        "| 运行时间 | %s，耗时 %.0f 秒 |" % (m["date"], m["duration_s"]),
    ]


def single(d):
    L = ["### 结果明细", "",
         "| case | 说明 | 请求数 | 并发 | 成功 | 失败 | 总耗时(s) | rps | p50(ms) | p95(ms) | p99(ms) | 重叠度 | 上游峰值并发 | RSS峰值(MB) | CPU(s) |",
         "|---|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|"]
    for r in d["results"]:
        L.append("| %s | %s | %d | %d | %d | %d | %.2f | %.1f | %.1f | %.1f | %.1f | %s | %s | %.1f | %.2f |" % (
            r["name"], r["desc"], r["n"], r["conc"], r["ok"], r["err"], r["total_s"], r["rps"],
            r["p50"], r["p95"], r["p99"], fmt(overlap(r), 2), r["peak_up"], r["rss_mb"], r["cpu_s"]))
    return L


def compare(b, c):
    bm = {r["name"]: r for r in b["results"]}
    L = ["### 对比（基线 `%s` → 对象 `%s`）" % (b["meta"]["label"], c["meta"]["label"]), "",
         "吞吐倍数 = 对象 rps ÷ 基线 rps；延迟倍数 = 基线 ÷ 对象（大于 1 表示对象更快）。", "",
         "| case | 并发 | 基线 rps | 对象 rps | 吞吐倍数 | 基线 p50 | 对象 p50 | p50 倍数 | 基线 p99 | 对象 p99 | p99 倍数 | 基线失败 | 对象失败 | 基线重叠度 | 对象重叠度 | 上游峰值(基线→对象) |",
         "|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|"]
    for r in c["results"]:
        o = bm.get(r["name"])
        if not o:
            continue
        L.append("| %s | %d | %.1f | %.1f | %s | %.1f | %.1f | %s | %.1f | %.1f | %s | %d | %d | %s | %s | %s→%s |" % (
            r["name"], r["conc"], o["rps"], r["rps"], ratio(o["rps"], r["rps"]),
            o["p50"], r["p50"], ratio(r["p50"], o["p50"]), o["p99"], r["p99"], ratio(r["p99"], o["p99"]),
            o["err"], r["err"], fmt(overlap(o), 2), fmt(overlap(r), 2), o["peak_up"], r["peak_up"]))
    return L


def checks(d):
    """正确性与存活性检查，独立于性能。"""
    L = ["### 正确性检查", "", "| 检查项 | 结果 | 说明 |", "|---|---|---|"]
    rs = {r["name"]: r for r in d["results"]}
    iso = rs.get("isolation")
    if iso:
        v = iso.get("isolation_violations", -1)
        L.append("| 并发请求间全局状态隔离 | %s | %d 个请求发现状态串扰（静态变量、全局变量、`ini_set`、`$_SERVER`、`$_GET`、数组） |" % ("通过" if v == 0 else "**失败**", v))
    f = rs.get("fatal_mix")
    if f:
        exp_fail = sum(1 for i in range(f["n"]) if i % 3 in (0, 1, 2))
        L.append("| 请求崩溃不影响 worker | %s | %d 个故意崩溃的请求；压测后探测请求%s |" % (
            "通过" if f["alive_after"] else "**失败**", exp_fail, "成功" if f["alive_after"] else "失败"))
    allalive = all(r["alive_after"] for r in d["results"])
    L.append("| 每个 case 结束后服务仍可响应 | %s | %d 个 case |" % ("通过" if allalive else "**失败**", len(d["results"])))
    bad = sum(r["bad_body"] for r in d["results"])
    L.append("| 响应内容校验 | %s | 共 %d 个响应内容不符 |" % ("通过" if bad == 0 else "**失败**", bad))
    s = rs.get("session_same")
    if s:
        L.append("| 同 sid 并发不死锁 | %s | %d/%d 个请求完成 |" % ("通过" if s["err"] == 0 else "**失败**", s["ok"], s["n"]))
    return L


def main():
    a = [x for x in sys.argv[1:] if not x.startswith("--")]
    out = None
    if "--out" in sys.argv:
        out = sys.argv[sys.argv.index("--out") + 1]
        a = [x for x in a if x != out]
    if not a:
        raise SystemExit(__doc__)
    docs = [load(p) for p in a]
    L = ["# phpcotest 性能测试报告", ""]
    for i, d in enumerate(docs):
        L += ["## %s：%s" % ("基线" if i == 0 else "对象", d["meta"]["label"]), ""] + env_block(d) + [""] + single(d) + [""] + checks(d) + [""]
    if len(docs) >= 2:
        L += ["## 对比", ""] + compare(docs[0], docs[1]) + [""]
    text = "\n".join(L) + "\n"
    if out:
        with open(out, "w") as f:
            f.write(text)
        print("已写入", out)
    else:
        print(text)


if __name__ == "__main__":
    main()
