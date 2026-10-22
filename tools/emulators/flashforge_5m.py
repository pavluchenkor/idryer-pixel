# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
"""Эмулятор FlashForge Adventurer 5M / 5M Pro: штатный HTTP API (порт 8898)
и упрощённый TCP-протокол (порт 8899).

Формат ответов взят из:
  - https://github.com/Parallel-7/flashforge-api-docs (endpoints/endpoints_5m_3.2.7.yaml, wiki:
    HTTP-REST-API, Authentication, State-Machines, TCP-Protocol);
  - https://github.com/GhostTypes/ff-5mp-api-py (api/constants/endpoints.py,
    models/machine_info.py, api/controls/info.py, api/controls/files.py).

Цикл печати: ready -> heating -> printing -> completed -> ready.

Запуск:
  python flashforge_5m.py --serial SNMOMC9900728 --check-code 0e35a229
"""
import argparse
import base64
import json
import math
import random
import socketserver
import struct
import threading
import time
import zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer


# ---------------------------------------------------------------- картинки

def make_png(w, h, seed=1):
    """PNG без сторонних библиотек: фон, круг, шум в младших битах
    (чтобы сжатый размер был ближе к настоящей миниатюре)."""
    rnd = random.Random(seed)
    rows = bytearray()
    cx, cy, r = w / 2, h / 2, min(w, h) * 0.35
    for y in range(h):
        rows.append(0)
        for x in range(w):
            if (x - cx) ** 2 + (y - cy) ** 2 < r * r:
                px = (230, 120 + (y * 60) // h, 30)
            else:
                px = (30, 34, 40)
            rows.extend(c ^ (rnd.getrandbits(2)) for c in px)

    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(bytes(rows), 9))
            + chunk(b"IEND", b""))


def make_bmp(w, h):
    """24-битный BMP (снизу вверх, строки выровнены по 4 байта)."""
    row_size = (w * 3 + 3) & ~3
    pixels = bytearray()
    cx, cy, r = w / 2, h / 2, min(w, h) * 0.35
    for y in range(h - 1, -1, -1):
        row = bytearray()
        for x in range(w):
            if (x - cx) ** 2 + (y - cy) ** 2 < r * r:
                row.extend((30, 120, 230))  # BGR
            else:
                row.extend((40, 34, 30))
        row.extend(b"\x00" * (row_size - len(row)))
        pixels.extend(row)
    header = struct.pack("<2sIHHI", b"BM", 54 + len(pixels), 0, 0, 54)
    dib = struct.pack("<IiiHHIIiiII", 40, w, h, 1, 24, 0, len(pixels), 2835, 2835, 0, 0)
    return header + dib + bytes(pixels)


# ---------------------------------------------------------------- модель принтера

class Printer:
    """Состояние принтера и цикл печати. Обновляется отдельным потоком."""

    FILE = "Benchy_PLA_0.2mm_42m.gcode"

    def __init__(self, args):
        self.a = args
        self.lock = threading.Lock()
        self.t0 = time.monotonic()
        self.nozzle = 24.0
        self.bed = 23.0
        self.cumulative_print_time = 12345  # минуты
        self.cumulative_filament = 456.78   # метры
        self.light = "open"
        self.snapshot = {}
        self.tick()

    def phase(self):
        a = self.a
        period = a.idle + a.heat + a.print + a.done
        t = (time.monotonic() - self.t0) % period
        if t < a.idle:
            return "ready", t
        t -= a.idle
        if t < a.heat:
            return "heating", t
        t -= a.heat
        if t < a.print:
            return "printing", t
        return "completed", t - a.print

    def tick(self, dt=0.5):
        phase, t = self.phase()
        if phase in ("heating", "printing"):
            tn, tb = 220.0, 60.0
        else:
            tn, tb = 0.0, 0.0
        amb = 23.0
        # первый порядок: нагрев быстрее остывания
        self.nozzle += ((tn or amb) - self.nozzle) * (1 - math.exp(-dt / (8.0 if tn else 40.0)))
        self.bed += ((tb or amb) - self.bed) * (1 - math.exp(-dt / (15.0 if tb else 80.0)))

        total_layers = 210
        progress = 0.0
        layer = 0
        elapsed = 0
        remaining = 0.0
        name = ""
        if phase == "printing":
            progress = min(1.0, t / self.a.print)
            layer = max(1, int(progress * total_layers))
            elapsed = int(t)
            remaining = float(max(0, int(self.a.print - t)))
            name = self.FILE
        elif phase == "heating":
            name = self.FILE
            remaining = float(self.a.print)
        elif phase == "completed":
            progress = 1.0
            layer = total_layers
            elapsed = int(self.a.print)
            name = self.FILE

        printing = phase == "printing"
        ip = self.a.ip
        d = {
            "autoShutdown": "close",
            "autoShutdownTime": 30,
            "cameraStreamUrl": f"http://{ip}:8080/?action=stream" if self.a.pro else "",
            "chamberFanSpeed": 100 if printing else 0,
            "chamberTargetTemp": 0,
            "chamberTemp": 0,
            "coolingFanSpeed": 100 if printing and layer > 2 else 0,
            "cumulativeFilament": round(self.cumulative_filament, 2),
            "cumulativePrintTime": self.cumulative_print_time,
            "currentPrintSpeed": 100 if printing else 0,
            "doorStatus": "close",
            "errorCode": "",
            "estimatedLeftLen": 0,
            "estimatedLeftWeight": 0,
            "estimatedRightLen": 4123.5 if name else 0,
            "estimatedRightWeight": 12.3 if name else 0,
            "estimatedTime": remaining,
            "externalFanStatus": "open" if printing else "close",
            "fillAmount": 15,
            "firmwareVersion": "3.2.7",
            "flashRegisterCode": "A1B2C3D4",
            "internalFanStatus": "open" if printing else "close",
            "ipAddr": ip,
            "leftFilamentType": "",
            "leftTargetTemp": 0,
            "leftTemp": 0,
            "lightStatus": self.light,
            "location": "Group A",
            "macAddr": "88:A9:A7:00:12:34",
            "measure": "220X220X220",
            "name": "Adventurer 5M Pro" if self.a.pro else "Adventurer 5M",
            "nozzleCnt": 1,
            "nozzleModel": "0.4mm",
            "nozzleStyle": 0,
            "pid": ("0024" if self.a.pro else "0023") if self.a.pid_hex else (36 if self.a.pro else 35),
            "platTargetTemp": tb,
            "platTemp": round(self.bed, 1),
            "polarRegisterCode": "",
            "printDuration": elapsed,
            "printFileName": name,
            "printFileThumbUrl": f"http://{ip}:8898/getThum" if name else "",
            "printLayer": layer,
            "printProgress": round(progress, 4),
            "printSpeedAdjust": 100,
            "remainingDiskSpace": 6.94,
            "rightFilamentType": "PLA",
            "rightTargetTemp": tn,
            "rightTemp": round(self.nozzle, 1),
            "status": phase,
            "targetPrintLayer": total_layers if name else 0,
            "tvoc": 2 if self.a.pro else 0,
            "zAxisCompensation": 0,
        }
        with self.lock:
            self.snapshot = d

    def detail(self):
        with self.lock:
            return dict(self.snapshot)


# ---------------------------------------------------------------- HTTP 8898

def make_http_handler(printer, args, png_b64, bmp):
    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, fmt, *a):
            if args.verbose:
                print("[http]", self.address_string(), fmt % a)

        def send_response(self, code, message=None):
            # Заголовки Server/Date не добавляются: состав заголовков
            # настоящего принтера в источниках не описан.
            self.send_response_only(code, message)

        def _json(self, obj):
            body = json.dumps(obj, separators=(",", ":")).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            if args.verbose:
                print(f"[http] -> {self.path} {len(body)} байт")

        def _auth(self, req):
            """Проверка учётных данных (wiki Authentication / HTTP-REST-API)."""
            if args.lan_off:
                return {"code": -2, "message": "Lan mode error"}
            if (not isinstance(req, dict)
                    or not isinstance(req.get("serialNumber"), str)
                    or not isinstance(req.get("checkCode"), str)):
                return {"code": -1, "message": "Parameters is error"}
            if req["serialNumber"] != args.serial:
                return {"code": 1, "message": "SN is different"}
            if req["checkCode"] != args.check_code:
                return {"code": 1, "message": "Access code is different"}
            return None

        def do_GET(self):
            if self.path.split("?")[0] == "/getThum":
                if printer.detail()["printFileName"]:
                    self.send_response(200)
                    self.send_header("Content-Type", "image/bmp")
                    self.send_header("Content-Length", str(len(bmp)))
                    self.end_headers()
                    self.wfile.write(bmp)
                else:
                    # Текст ошибки в источниках не приведён.
                    self._json({"code": 1, "message": "No thumbnail"})
                return
            self.send_response(404)
            self.send_header("Content-Length", "0")
            self.end_headers()

        def do_POST(self):
            n = int(self.headers.get("Content-Length") or 0)
            raw = self.rfile.read(n) if n else b""
            try:
                req = json.loads(raw or b"null")
            except ValueError:
                req = None
            path = self.path.split("?")[0]
            if path not in ("/detail", "/product", "/gcodeList", "/gcodeThumb",
                            "/control", "/printGcode", "/checkCode"):
                self.send_response(404)
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            err = self._auth(req)
            if err:
                self._json(err)
                return
            if path == "/detail":
                self._json({"code": 0, "message": "Success", "detail": printer.detail()})
            elif path == "/product":
                pro = 1 if args.pro else 0
                self._json({"code": 0, "message": "Success", "product": {
                    "chamberTempCtrlState": 0,
                    "externalFanCtrlState": pro,
                    "internalFanCtrlState": pro,
                    "lightCtrlState": pro,
                    "nozzleTempCtrlState": 1,
                    "platformTempCtrlState": 1,
                }})
            elif path == "/gcodeList":
                self._json({"code": 0, "message": "Success",
                            "gcodeList": [Printer.FILE, "calibration_cube.gcode"]})
            elif path == "/gcodeThumb":
                if not isinstance(req.get("fileName"), str):
                    self._json({"code": -1, "message": "Parameters is error"})
                else:
                    self._json({"code": 0, "message": "Success", "imageData": png_b64})
            elif path == "/control":
                payload = req.get("payload") or {}
                if payload.get("cmd") == "lightControl_cmd":
                    status = (payload.get("args") or {}).get("status")
                    if status in ("open", "close"):
                        printer.light = status
                self._json({"code": 0, "message": "Success"})
            elif path == "/printGcode":
                if printer.detail()["status"] != "ready":
                    self._json({"code": 2, "message": "Printer is Busy."})
                else:
                    self._json({"code": 0, "message": "Success"})
            else:  # /checkCode
                self._json({"code": 0, "message": "Success"})

    return Handler


# ---------------------------------------------------------------- TCP 8899

def make_tcp_handler(printer, args):
    status_map = {"ready": "READY", "heating": "BUILDING_FROM_SD",
                  "printing": "BUILDING_FROM_SD", "completed": "BUILDING_COMPLETED"}

    class Handler(socketserver.StreamRequestHandler):
        def handle(self):
            self.request.settimeout(30)  # wiki: простой соединения ~30 с
            while True:
                try:
                    line = self.rfile.readline()
                except OSError:
                    return
                if not line:
                    return
                cmd = line.decode(errors="replace").strip()
                if not cmd:
                    continue
                code = cmd.lstrip("~").split()[0].upper()
                d = printer.detail()
                if code == "M601":
                    out = "CMD M601 Received.\r\nControl Success V2.1.\r\nok\r\n"
                elif code == "M602":
                    out = "CMD M602 Received.\r\nControl Release.\r\nok\r\n"
                elif code == "M115":
                    out = ("CMD M115 Received.\r\n"
                           f"Machine Type: Flashforge {d['name']}\r\n"
                           f"Machine Name: {d['name']}\r\n"
                           f"Firmware: v{d['firmwareVersion']}\r\n"
                           f"SN: {args.serial}\r\n"
                           "X: 220 Y: 220 Z: 220\r\n"
                           "Tool Count: 1\r\n"
                           f"Mac Address:{d['macAddr']}\r\n"
                           "ok\r\n")
                elif code == "M105":
                    out = ("CMD M105 Received.\r\n"
                           f"T0:{d['rightTemp']:.1f}/{float(d['rightTargetTemp']):.1f} "
                           f"T1:0.0/0.0 B:{d['platTemp']:.1f}/{float(d['platTargetTemp']):.1f}\r\n"
                           "ok\r\n")
                elif code == "M27":
                    pct = int(round(d["printProgress"] * 100))
                    out = ("CMD M27 Received.\r\n"
                           f"SD printing byte {pct}/100\r\n"
                           f"Layer: {d['printLayer']}/{d['targetPrintLayer']}\r\n"
                           "ok\r\n")
                elif code == "M119":
                    st = status_map.get(d["status"], "BUSY")
                    out = ("CMD M119 Received.\r\n"
                           "Endstop: X-max: 110 Y-max: 110 Z-min: 0\r\n"
                           f"MachineStatus: {st}\r\n"
                           f"MoveMode: {'MOVING' if st == 'BUILDING_FROM_SD' else 'READY'}\r\n"
                           f"Status: S:1 L:0 J:0 F:0\r\n"
                           f"LED: {1 if d['lightStatus'] == 'open' else 0}\r\n"
                           f"CurrentFile:{d['printFileName']}\r\n"
                           "ok\r\n")
                else:
                    out = "Error: Invalid command\r\n"
                try:
                    self.wfile.write(out.encode())
                except OSError:
                    return

    return Handler


class TCPServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


def main():
    p = argparse.ArgumentParser(description="Эмулятор FlashForge Adventurer 5M / 5M Pro")
    p.add_argument("--bind", default="0.0.0.0")
    p.add_argument("--http-port", type=int, default=8898)
    p.add_argument("--tcp-port", type=int, default=8899, help="0 — не запускать TCP")
    p.add_argument("--ip", default="192.168.1.107", help="IP, который принтер сообщает в ipAddr")
    p.add_argument("--serial", default="SNMOMC9900728")
    p.add_argument("--check-code", default="0e35a229")
    p.add_argument("--base", dest="pro", action="store_false", help="базовая 5M вместо 5M Pro")
    p.add_argument("--pid-hex", action="store_true", help="pid строкой \"0024\" вместо числа 36")
    p.add_argument("--lan-off", action="store_true", help="отвечать code -2 (LAN mode выключен)")
    p.add_argument("--idle", type=float, default=20)
    p.add_argument("--heat", type=float, default=20)
    p.add_argument("--print", type=float, default=180)
    p.add_argument("--done", type=float, default=20)
    p.add_argument("-v", "--verbose", action="store_true")
    args = p.parse_args()

    printer = Printer(args)

    def loop():
        while True:
            time.sleep(0.5)
            printer.tick()

    threading.Thread(target=loop, daemon=True).start()

    png_b64 = base64.b64encode(make_png(140, 110, seed=5)).decode()
    bmp = make_bmp(140, 110)
    httpd = ThreadingHTTPServer((args.bind, args.http_port), make_http_handler(printer, args, png_b64, bmp))
    httpd.daemon_threads = True
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    print(f"FlashForge HTTP: {args.bind}:{args.http_port}  SN={args.serial} checkCode={args.check_code}")
    if args.tcp_port:
        tcpd = TCPServer((args.bind, args.tcp_port), make_tcp_handler(printer, args))
        threading.Thread(target=tcpd.serve_forever, daemon=True).start()
        print(f"FlashForge TCP:  {args.bind}:{args.tcp_port}")
    try:
        while True:
            time.sleep(5)
            d = printer.detail()
            print(f"  {d['status']:<10} {d['printProgress'] * 100:5.1f}%  "
                  f"сопло {d['rightTemp']}/{d['rightTargetTemp']}  стол {d['platTemp']}/{d['platTargetTemp']}")
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
