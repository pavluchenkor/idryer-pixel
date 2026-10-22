# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
"""Эмулятор PrusaLink, встроенного в прошивку Buddy (MK4 / MK4S / Core One).

Поведение HTTP и Digest-аутентификации повторяет исходники прошивки
https://github.com/prusa3d/Prusa-Firmware-Buddy:
  - lib/WUI/nhttp/req_parser.cpp      — nonce, проверка ответа Digest;
  - lib/WUI/nhttp/status_page.cpp     — 401 и заголовок WWW-Authenticate;
  - lib/WUI/nhttp/headers.cpp         — порядок заголовков ответа;
  - lib/WUI/nhttp/send_json.cpp       — JSON chunked / close;
  - lib/WUI/nhttp/status_renderer.cpp — /api/v1/status;
  - lib/WUI/link_content/basic_gets.cpp — /api/version, /api/v1/info, /api/v1/job;
  - lib/WUI/link_content/previews.cpp — /thumb/s|l/<путь>;
  - src/common/http/types.h           — valid_nonce_period = 300 с.
Схема API: https://github.com/prusa3d/Prusa-Link-Web (spec/openapi.yaml).

Особенность Digest в прошивке: realm="Printer API", qop не объявляется и не
поддерживается. Ответ клиента считается по схеме RFC 2069:
    HA1 = MD5("maker:Printer API:<пароль>")
    HA2 = MD5("<METHOD>:<URI запроса>")
    response = MD5(HA1 ":" nonce ":" HA2)
Ответ с qop=auth (RFC 2617/7616) прошивка не принимает. Ключ --accept-qop
включает приём такого ответа только для отладки клиента.

Запуск:
  python prusalink_mk4.py --port 80 --password pass1234
"""
import argparse
import hashlib
import json
import math
import random
import re
import socketserver
import struct
import threading
import time
import zlib

REALM = "Printer API"
USERNAME = "maker"
VALID_NONCE_PERIOD = 300

STATUS_TEXT = {200: "OK", 204: "No Content", 400: "Bad Request", 401: "Unauthorized",
               404: "Not Found", 405: "Method Not Allowed"}


def make_png(w, h, seed=1):
    rnd = random.Random(seed)
    rows = bytearray()
    cx, cy, r = w / 2, h / 2, min(w, h) * 0.38
    for y in range(h):
        rows.append(0)
        for x in range(w):
            if (x - cx) ** 2 + (y - cy) ** 2 < r * r:
                px = (250, 104 + (x * 80) // w, 20)
            else:
                px = (24, 24, 28)
            rows.extend(c ^ (rnd.getrandbits(1) if px[0] > 100 else 0) for c in px)

    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(bytes(rows), 9))
            + chunk(b"IEND", b""))


def md5hex(s):
    return hashlib.md5(s.encode()).hexdigest()


class Printer:
    SFN = "/usb/BENCHY~1.BGC"
    LFN = "benchy_0.4n_0.2mm_PLA_MK4_42m.bgcode"

    def __init__(self, a):
        self.a = a
        self.lock = threading.Lock()
        self.t0 = time.monotonic()
        self.nozzle = 24.0
        self.bed = 23.0
        self.job_id = 40
        self.last_cycle = -1
        self.state = {}
        self.tick()

    def tick(self, dt=0.5):
        a = self.a
        period = a.idle + a.print + a.done
        el = time.monotonic() - self.t0
        cycle = int(el // period)
        t = el % period
        if t < a.idle:
            phase, pt = "IDLE", t
        elif t < a.idle + a.print:
            phase, pt = "PRINTING", t - a.idle
        else:
            phase, pt = "FINISHED", t - a.idle - a.print
        if phase == "PRINTING" and cycle != self.last_cycle:
            self.last_cycle = cycle
            self.job_id += 1
        heat = a.print * 0.12  # часть задания — нагрев, прогресс стоит на 0
        tn, tb = (215.0, 60.0) if phase == "PRINTING" else (0.0, 0.0)
        amb = 23.0
        self.nozzle += ((tn or amb) - self.nozzle) * (1 - math.exp(-dt / (8.0 if tn else 40.0)))
        self.bed += ((tb or amb) - self.bed) * (1 - math.exp(-dt / (15.0 if tb else 80.0)))
        progress = 0.0
        remaining = int(a.print - heat)
        z = 0.0
        if phase == "PRINTING" and pt > heat:
            progress = min(100.0, float(int((pt - heat) / (a.print - heat) * 100)))
            remaining = max(0, int(a.print - pt))
            z = round(0.2 + (pt - heat) / (a.print - heat) * 47.8, 1)
        with self.lock:
            self.state = {
                "phase": phase, "job_id": self.job_id, "progress": progress,
                "time_remaining": remaining, "time_printing": int(pt) if phase == "PRINTING" else 0,
                "temp_nozzle": self.nozzle, "target_nozzle": tn,
                "temp_bed": self.bed, "target_bed": tb, "z": z if phase == "PRINTING" else 48.0,
            }

    def snap(self):
        with self.lock:
            return dict(self.state)


# ------------------------------------------------------------ JSON-рендеры

def f(v, p):
    """Число с фиксированной точностью, как JSON_FIELD_FFIXED."""
    return f"{v:.{p}f}"


def js(v):
    return json.dumps(v, ensure_ascii=False)


def render_status(s):
    parts = []
    if s["phase"] == "PRINTING":
        parts.append('"job":{"id":%d,"progress":%s,"time_remaining":%d,"time_printing":%d}'
                     % (s["job_id"], f(s["progress"], 2), s["time_remaining"], s["time_printing"]))
    parts.append('"storage":{"path":"/usb/","name":"usb","read_only":false}')
    pr = ['"state":%s' % js(s["phase"]),
          '"temp_bed":' + f(s["temp_bed"], 1), '"target_bed":' + f(s["target_bed"], 1),
          '"temp_nozzle":' + f(s["temp_nozzle"], 1), '"target_nozzle":' + f(s["target_nozzle"], 1),
          '"axis_z":' + f(s["z"], 1)]
    if s["phase"] != "PRINTING":
        pr += ['"axis_x":' + f(242.0, 1), '"axis_y":' + f(-9.0, 1)]
    printing = s["phase"] == "PRINTING"
    pr += ['"flow":100', '"speed":100',
           '"fan_hotend":%d' % (7012 if s["temp_nozzle"] > 50 else 0),
           '"fan_print":%d' % (5480 if printing and s["progress"] > 0 else 0)]
    parts.append('"printer":{' + ",".join(pr) + "}")
    return "{" + ",".join(parts) + "}"


def render_job(s):
    sfn = Printer.SFN
    return ("{" + '"id":%d,"state":"PRINTING","progress":%s,"time_remaining":%d,"time_printing":%d,'
            % (s["job_id"], f(s["progress"], 2), s["time_remaining"], s["time_printing"])
            + '"file":{"refs":{"icon":"/thumb/s%s","thumbnail":"/thumb/l%s","download":%s},'
            % (sfn, sfn, js(sfn))
            + '"name":%s,"display_name":%s,"path":"/usb","size":2384171,"m_timestamp":1792650000}}'
            % (js(sfn.rsplit("/", 1)[1]), js(Printer.LFN)))


def render_version(a):
    return ('{"api":"2.0.0","server":"2.1.2","nozzle_diameter":0.40,"text":"PrusaLink",'
            '"hostname":%s,"firmware":"6.10.1+12345","printer":%s,"capabilities":{"upload-by-put":true}}'
            % (js(a.hostname), js("7.1.0" if a.coreone else "1.4.0")))


def render_info(a):
    return ('{"nozzle_diameter":0.40,"mmu":false,"serial":%s,"hostname":%s,"min_extrusion_temp":170}'
            % (js(a.serial), js(a.hostname)))


# ------------------------------------------------------------ HTTP

class Auth:
    def __init__(self):
        self.nonce_random = random.getrandbits(32) or 1
        self.t0 = time.monotonic()

    def ticks_s(self):
        return int(time.monotonic() - self.t0) + 1000  # секунды с «загрузки»

    def new_nonce(self):
        return "%016x" % ((self.nonce_random << 32) | (self.ticks_s() & 0xFFFFFFFF))

    def nonce_valid(self, n):
        rnd, t = n >> 32, n & 0xFFFFFFFF
        return rnd == self.nonce_random and (self.ticks_s() - t) & 0xFFFFFFFF < VALID_NONCE_PERIOD


def parse_digest(value):
    out = {}
    for m in re.finditer(r'(\w+)\s*=\s*("([^"]*)"|[^,\s]+)', value):
        out[m.group(1).lower()] = m.group(3) if m.group(3) is not None else m.group(2)
    return out


class Handler(socketserver.StreamRequestHandler):
    args = None
    printer = None
    auth = None
    thumb_l = b""
    thumb_s = b""

    def log(self, *a):
        if self.args.verbose:
            print("[prusalink]", *a)

    def handle(self):
        self.request.settimeout(30)
        try:
            while self.one_request():
                pass
        except (OSError, ValueError):
            pass

    def one_request(self):
        line = self.rfile.readline(4096)
        if not line:
            return False
        try:
            method, uri, version = line.decode("latin-1").strip().split(" ", 2)
        except ValueError:
            return False
        headers = {}
        while True:
            h = self.rfile.readline(8192)
            if not h or h in (b"\r\n", b"\n"):
                break
            k, _, v = h.decode("latin-1").partition(":")
            headers[k.strip().lower()] = v.strip()
        n = int(headers.get("content-length") or 0)
        if n:
            self.rfile.read(n)
        conn = headers.get("connection", "").lower()
        keep = conn == "keep-alive" or (version == "HTTP/1.1" and conn != "close")
        self.accepts_json = "application/json" in headers.get("accept", "")
        self.method, self.uri, self.keep = method, uri, keep
        self.log(method, uri, "keep-alive" if keep else "close")
        self.route(headers)
        return self.keep

    # ---- ответы
    def write_headers(self, status, ctype, handling, length=None, extra=()):
        h = "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nConnection: %s\r\n" % (
            status, STATUS_TEXT.get(status, "???"), ctype, "close" if handling == "close" else "keep-alive")
        if length is not None:
            h += "Content-Length: %d\r\n" % length
        if handling == "chunked":
            h += "Transfer-Encoding: chunked\r\n"
        for e in extra:
            h += e
        return (h + "\r\n").encode()

    def status_page(self, status, extra_hdrs=(), extra_content=""):
        # has_body(method) && status >= 300 -> соединение закрывается
        if self.method in ("POST", "PUT") and status >= 300:
            handling = "close"
        else:
            handling = "keep" if self.keep else "close"
        if status == 204:
            body, ctype = b"", "text/plain"
        elif self.accepts_json:
            body = ('{"title": "%d: %s","message":"%s"}' % (status, STATUS_TEXT.get(status, "???"),
                                                           extra_content)).encode()
            ctype = "application/json"
        else:
            body = ("%d: %s\n\n%s\n" % (status, STATUS_TEXT.get(status, "???"), extra_content)).encode()
            ctype = "text/plain"
        out = self.write_headers(status, ctype, handling, len(body), extra_hdrs) + body
        self.wfile.write(out)
        self.log("->", status, len(out), "байт")
        if handling == "close":
            self.keep = False

    def send_chunked(self, ctype, body, chunk=1024):
        if self.keep:
            out = bytearray(self.write_headers(200, ctype, "chunked"))
            for i in range(0, len(body), chunk):
                part = body[i:i + chunk]
                out += b"%04X\r\n" % len(part) + part + b"\r\n"
            out += b"0\r\n\r\n"
        else:
            out = self.write_headers(200, ctype, "close") + body
        self.wfile.write(bytes(out))
        self.log("-> 200", len(body), "байт тела,", len(out), "байт всего")

    def send_json(self, text):
        self.send_chunked("application/json", text.encode())

    # ---- аутентификация
    def check_auth(self, headers):
        if "x-api-key" in headers:
            if self.args.api_key and headers["x-api-key"] == self.args.api_key:
                return True
            self.status_page(401, ('WWW-Authenticate: ApiKey realm="%s"\r\n' % REALM,))
            return False
        p = parse_digest(headers["authorization"][6:]) if headers.get(
            "authorization", "").startswith("Digest ") else {}
        try:
            nonce = int(p.get("nonce", "0"), 16)
        except ValueError:
            nonce = 0
        got = p.get("response", "").lower()

        def digest_ok(nonce_value):
            if not self.args.password:
                return False
            ha1 = md5hex("%s:%s:%s" % (USERNAME, REALM, self.args.password))
            ha2 = md5hex("%s:%s" % (self.method, self.uri))
            ns = "%016x" % nonce_value
            if got == md5hex("%s:%s:%s" % (ha1, ns, ha2)):
                return True
            if self.args.accept_qop and p.get("qop") == "auth":
                return got == md5hex("%s:%s:%s:%s:%s:%s" % (ha1, ns, p.get("nc", ""),
                                                            p.get("cnonce", ""), "auth", ha2))
            return False

        if self.auth.nonce_valid(nonce):
            if digest_ok(nonce):
                return True
            stale = False
        else:
            stale = digest_ok(nonce)
        hdr = 'WWW-Authenticate: Digest realm="%s", nonce="%s", stale=%s\r\n' % (
            REALM, self.auth.new_nonce(), "true" if stale else "false")
        self.status_page(401, (hdr,))
        return False

    # ---- маршруты
    def route(self, headers):
        uri = self.uri
        s = self.printer.snap()
        if uri.startswith("/thumb/"):
            if not self.check_auth(headers):
                return
            if self.method != "GET":
                self.status_page(405)
                return
            size = uri[len("/thumb/"):len("/thumb/") + 1]
            path = uri[len("/thumb/") + 1:].split("?")[0]
            if size not in ("s", "l"):
                self.status_page(404, extra_content="Thumbnail size specification not recognized")
                return
            if path != Printer.SFN:
                self.status_page(404)
                return
            self.send_chunked("image/png", self.thumb_s if size == "s" else self.thumb_l)
            return
        if not uri.startswith("/api/"):
            self.status_page(404)
            return
        if not self.check_auth(headers):
            return
        if self.method != "GET":
            self.status_page(405)
            return
        path = uri.split("?")[0]
        if path == "/api/version":
            self.send_json(render_version(self.args))
        elif path == "/api/v1/info":
            self.send_json(render_info(self.args))
        elif path == "/api/v1/status":
            self.send_json(render_status(s))
        elif path == "/api/v1/job":
            if s["phase"] == "PRINTING":
                self.send_json(render_job(s))
            else:
                self.status_page(204)
        elif path == "/api/v1/storage":
            self.send_json('{"storage_list":[{"path":"/usb/","name":"usb","type":"USB",'
                           '"read_only":false,"available":true}]}')
        else:
            self.status_page(404)


class Server(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


def main():
    p = argparse.ArgumentParser(description="Эмулятор PrusaLink (MK4 / Core One)")
    p.add_argument("--bind", default="0.0.0.0")
    p.add_argument("--port", type=int, default=80)
    p.add_argument("--password", default="pass1234", help="пароль пользователя maker")
    p.add_argument("--api-key", default="", help="принимать X-Api-Key с этим значением")
    p.add_argument("--accept-qop", action="store_true",
                   help="принимать ответ Digest с qop=auth (прошивка так не делает)")
    p.add_argument("--coreone", action="store_true", help="модель Core One вместо MK4")
    p.add_argument("--hostname", default="prusa-mk4")
    p.add_argument("--serial", default="10589-3742441632176543")
    p.add_argument("--idle", type=float, default=20)
    p.add_argument("--print", type=float, default=200)
    p.add_argument("--done", type=float, default=20)
    p.add_argument("-v", "--verbose", action="store_true")
    a = p.parse_args()

    printer = Printer(a)

    def loop():
        while True:
            time.sleep(0.5)
            printer.tick()

    threading.Thread(target=loop, daemon=True).start()
    Handler.args, Handler.printer, Handler.auth = a, printer, Auth()
    Handler.thumb_l = make_png(313, 173, seed=3)
    Handler.thumb_s = make_png(16, 16, seed=4)
    srv = Server((a.bind, a.port), Handler)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    print(f"PrusaLink: {a.bind}:{a.port}  user={USERNAME} password={a.password}")
    try:
        while True:
            time.sleep(5)
            s = printer.snap()
            print(f"  {s['phase']:<9} {s['progress']:5.1f}%  сопло {s['temp_nozzle']:.1f}/{s['target_nozzle']:.0f}"
                  f"  стол {s['temp_bed']:.1f}/{s['target_bed']:.0f}")
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
