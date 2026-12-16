#!/usr/bin/env python3
"""可控延迟的上游 HTTP 服务（asyncio，单线程，能撑大量并发连接）。

  GET /delay?ms=N   等 N 毫秒后返回 2 KB 内容
  GET /stats        返回并重置统计：峰值并发连接数、总请求数
  GET /ping         立即返回

峰值并发是"上游实际同时看到多少个在途请求"，用来独立佐证 FPM 是否真的并发出请求，
而不是只看客户端侧的耗时。
"""
import asyncio
import json
import ssl
import sys
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

BODY = b"x" * 2048
inflight = 0
peak = 0
total = 0


async def handle(reader, writer):
    global inflight, peak, total
    try:
        line = await asyncio.wait_for(reader.readline(), 30)
        if not line:
            return
        while True:
            h = await asyncio.wait_for(reader.readline(), 30)
            if h in (b"\r\n", b"\n", b""):
                break
        parts = line.decode("latin1").split()
        u = urlsplit(parts[1] if len(parts) > 1 else "/")
        q = parse_qs(u.query)
        if u.path == "/delay":
            inflight += 1
            total += 1
            peak = max(peak, inflight)
            try:
                await asyncio.sleep(int(q.get("ms", ["0"])[0]) / 1000.0)
            finally:
                inflight -= 1
            body = BODY
        elif u.path == "/partial":
            body = b"prefix\nsuffix\n"
            first = body[:7]
            writer.write(b"HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: %d\r\nConnection: close\r\n\r\n" % len(body) + first)
            await writer.drain()
            await asyncio.sleep(int(q.get("ms", ["500"])[0]) / 1000.0)
            writer.write(body[len(first):])
            await writer.drain()
            return
        elif u.path == "/meta-partial":
            body = b'<meta name="x" content="prefix">'
            first = body[:-2]
            writer.write(b"HTTP/1.0 200 OK\r\nContent-Type: text/html\r\nContent-Length: %d\r\nConnection: close\r\n\r\n" % len(body) + first)
            await writer.drain()
            await asyncio.sleep(int(q.get("ms", ["500"])[0]) / 1000.0)
            writer.write(body[len(first):])
            await writer.drain()
            return
        elif u.path == "/csv-partial":
            body = b'"partial\nrest"\n'
            first = body[:len(b'"partial\n')]
            writer.write(b"HTTP/1.0 200 OK\r\nContent-Type: text/csv\r\nContent-Length: %d\r\nConnection: close\r\n\r\n" % len(body) + first)
            await writer.drain()
            await asyncio.sleep(int(q.get("ms", ["500"])[0]) / 1000.0)
            writer.write(body[len(first):])
            await writer.drain()
            return
        elif u.path == "/headers-partial":
            writer.write(b"HTTP/1.0 200 OK\r\nContent-Length: 100\r\n")
            await writer.drain()
            await asyncio.sleep(int(q.get("ms", ["500"])[0]) / 1000.0)
            writer.write(b"\r\n" + b"x" * 100)
            await writer.drain()
            return
        elif u.path == "/dom-partial":
            body = b"<html><body><p>prefix</p><p>suffix</p></body></html>"
            first = body[:len(b"<html><body><p>prefix")]
            writer.write(b"HTTP/1.0 200 OK\r\nContent-Type: text/html\r\nContent-Length: %d\r\nConnection: close\r\n\r\n" % len(body) + first)
            await writer.drain()
            await asyncio.sleep(int(q.get("ms", ["500"])[0]) / 1000.0)
            writer.write(body[len(first):])
            await writer.drain()
            return
        elif u.path == "/soap-partial":
            body = (b'<?xml version="1.0"?><SOAP-ENV:Envelope xmlns:SOAP-ENV="http://schemas.xmlsoap.org/soap/envelope/">'
                    b'<SOAP-ENV:Body><response xmlns="urn:phpco">ok</response></SOAP-ENV:Body></SOAP-ENV:Envelope>')
            writer.write(b"HTTP/1.0 200 OK\r\nContent-Type: text/xml; charset=utf-8\r\nContent-Length: %d\r\nConnection: close\r\n\r\n" % (len(body) + 128) + body)
            await writer.drain()
            await asyncio.sleep(int(q.get("ms", ["500"])[0]) / 1000.0)
            writer.write(b" " * 128)
            await writer.drain()
            return
        elif u.path == "/soap-chunked":
            body = (b'<?xml version="1.0"?><SOAP-ENV:Envelope xmlns:SOAP-ENV="http://schemas.xmlsoap.org/soap/envelope/">'
                    b'<SOAP-ENV:Body><response xmlns="urn:phpco">ok</response></SOAP-ENV:Body></SOAP-ENV:Envelope>')
            writer.write(b"HTTP/1.1 200 OK\r\nContent-Type: text/xml; charset=utf-8\r\nTransfer-Encoding: chunked\r\n\r\n")
            await writer.drain()
            await asyncio.sleep(int(q.get("ms", ["500"])[0]) / 1000.0)
            writer.write(b"%x\r\n" % len(body) + body + b"\r\n0\r\n\r\n")
            await writer.drain()
            return
        elif u.path == "/stats":

            body = json.dumps({"peak": peak, "total": total}).encode()
            peak = inflight
            total = 0
        else:
            body = b"pong"
        writer.write(b"HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: %d\r\nConnection: close\r\n\r\n" % len(body) + body)
        await writer.drain()
    except Exception:
        pass
    finally:
        try:
            writer.close()
        except Exception:
            pass


async def handle_tls_idle(reader, writer):
    try:
        await reader.read()
    except Exception:
        pass
    finally:
        writer.close()


async def main(port, tls_port=None):
    srv = await asyncio.start_server(handle, "127.0.0.1", port, backlog=4096)
    tls_srv = None
    if tls_port is not None:
        root = Path(__file__).resolve().parent.parent
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(
            root / "ext/curl/tests/curl_setopt_ssl_servercert.pem",
            root / "ext/curl/tests/curl_setopt_ssl_serverkey.pem",
        )
        tls_srv = await asyncio.start_server(
            handle_tls_idle, "127.0.0.1", tls_port, ssl=context, backlog=64
        )
        print(f"TLS_READY {tls_port}", flush=True)
    print(f"READY {port}", flush=True)
    async with srv:
        if tls_srv is None:
            await srv.serve_forever()
        else:
            async with tls_srv:
                await asyncio.gather(srv.serve_forever(), tls_srv.serve_forever())


if __name__ == "__main__":
    asyncio.run(main(
        int(sys.argv[1]) if len(sys.argv) > 1 else 18766,
        int(sys.argv[2]) if len(sys.argv) > 2 else None,
    ))
