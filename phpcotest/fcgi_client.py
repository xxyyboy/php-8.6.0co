"""最小 FastCGI 客户端（本机没有 cgi-fcgi / ab / wrk）。asyncio 实现，可开上千并发连接。"""
import asyncio
import struct
import time

FCGI_BEGIN, FCGI_PARAMS, FCGI_STDIN, FCGI_STDOUT, FCGI_STDERR, FCGI_END = 1, 4, 5, 6, 7, 3


def _rec(t, rid, body):
    pad = (8 - len(body) % 8) % 8
    return struct.pack(">BBHHBB", 1, t, rid, len(body), pad, 0) + body + b"\0" * pad


def _nv(k, v):
    k, v = k.encode(), v.encode()

    def ln(n):
        return bytes([n]) if n < 128 else struct.pack(">I", n | 0x80000000)

    return ln(len(k)) + ln(len(v)) + k + v


def build(script, query="", extra=None):
    p = {
        "SCRIPT_FILENAME": script, "SCRIPT_NAME": "/x.php", "REQUEST_METHOD": "GET",
        "SERVER_PROTOCOL": "HTTP/1.1", "QUERY_STRING": query, "REQUEST_URI": "/x.php?" + query,
        "GATEWAY_INTERFACE": "CGI/1.1", "SERVER_NAME": "t", "SERVER_PORT": "80",
        "REMOTE_ADDR": "127.0.0.1",
    }
    p.update(extra or {})
    pb = b"".join(_nv(k, v) for k, v in p.items())
    return (_rec(FCGI_BEGIN, 1, struct.pack(">HB5x", 1, 0)) + _rec(FCGI_PARAMS, 1, pb)
            + _rec(FCGI_PARAMS, 1, b"") + _rec(FCGI_STDIN, 1, b""))


async def request(host, port, script, query="", timeout=60.0, extra=None):
    """返回 (耗时秒, 状态码, body, 错误字符串或 None)。"""
    t0 = time.perf_counter()
    w = None
    try:
        r, w = await asyncio.wait_for(asyncio.open_connection(host, port), timeout)
        w.write(build(script, query, extra))
        await w.drain()
        out = b""
        while True:
            h = await asyncio.wait_for(r.readexactly(8), timeout)
            _, t, _, ln, pad, _ = struct.unpack(">BBHHBB", h)
            body = await asyncio.wait_for(r.readexactly(ln + pad), timeout) if ln + pad else b""
            if t == FCGI_STDOUT:
                out += body[:ln]
            elif t == FCGI_END:
                break
        head, _, payload = out.partition(b"\r\n\r\n")
        status = 200
        for line in head.split(b"\r\n"):
            if line.lower().startswith(b"status:"):
                status = int(line.split()[1])
        return time.perf_counter() - t0, status, payload, None
    except Exception as e:  # 超时、连接被重置、worker 崩溃等
        return time.perf_counter() - t0, 0, b"", type(e).__name__ + ":" + str(e)[:60]
    finally:
        if w is not None:
            try:
                w.close()
            except Exception:
                pass
