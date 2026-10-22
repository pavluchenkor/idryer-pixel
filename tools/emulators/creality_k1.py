# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
"""Эмулятор штатного WebSocket Creality K1 / K1C / K1 Max (ws://<ip>:9999).

Источники формата:
  - https://github.com/3dg1luk43/ha_creality_ws — запись реального K1C
    (tools/tests/fixtures/k1c_cancel_during_self_test.jsonl, прошивка 1.3.5.22),
    протокол (docs/internal/reference/01-protocol-and-core.md, 07-simulator.md),
    клиент (custom_components/ha_creality_ws/ws_client.py, const.py),
    симулятор (tools/simulator/protocol.py, frames.py, profiles.py, printer.py);
  - https://pypi.org/project/creality-k1-api/ (creality_k1_api/client.py);
  - https://github.com/pdromnt/k2dash (src/printer/crealityProtocol.ts).

Протокол:
  - при подключении принтер шлёт один полный кадр, затем только изменённые
    ключи (дельты), примерно раз в секунду при изменениях;
  - температуры и ряд параметров — строки с шестью знаками ("21.530000");
  - клиент шлёт {"ModeCode":"heart_beat","msg":...}, принтер отвечает
    текстом ok (не JSON);
  - {"method":"get","params":{"ReqPrinterPara":1}} — полный кадр;
  - {"method":"get","params":{"reqPrintObjects":1}} — объекты печати;
  - {"method":"set","params":{"pause":1|0}} / {"stop":1} / {"lightSw":0|1}.
Превью текущей печати: HTTP /downloads/original/current_print_image.png
(на принтере порт 80; здесь --http-port).

Запуск:
  python creality_k1.py
"""
import argparse
import asyncio
import json
import math
import random
import struct
import threading
import time
import zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

from websockets.asyncio.server import serve
from websockets.exceptions import ConnectionClosed

STRING_NUMBER_FIELDS = {"nozzleTemp", "bedTemp0", "bedTemp1", "bedTemp2", "pressureAdvance",
                        "realTimeFlow", "realTimeSpeed", "smoothTime"}
GCODE_DIR = "/usr/data/printer_data/gcodes"
FILE = "Body14_PLA_25m52s.gcode"


def make_png(w, h, seed=1):
    rnd = random.Random(seed)
    rows = bytearray()
    cx, cy, r = w / 2, h / 2, min(w, h) * 0.38
    for y in range(h):
        rows.append(0)
        for x in range(w):
            inside = (x - cx) ** 2 + (y - cy) ** 2 < r * r
            px = (40, 200, 120) if inside else (20, 20, 24)
            rows.extend(c ^ (rnd.getrandbits(1) if inside else 0) for c in px)

    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(bytes(rows), 9))
            + chunk(b"IEND", b""))


class Printer:
    def __init__(self, a):
        self.a = a
        self.t0 = time.monotonic()
        self.nozzle = 21.53
        self.bed = 22.03
        self.paused = False
        self.light = 1
        self.start_wall = 0
        self.last_cycle = -1
        self.values = {}
        self.tick()

    def phase(self):
        a = self.a
        period = a.idle + a.heat + a.print + a.done
        el = time.monotonic() - self.t0
        t = el % period
        cycle = int(el // period)
        if t < a.idle:
            return "idle", t, cycle
        t -= a.idle
        if t < a.heat:
            return "heat", t, cycle
        t -= a.heat
        if t < a.print:
            return "print", t, cycle
        return "done", t - a.print, cycle

    def tick(self, dt=0.5):
        a = self.a
        ph, t, cycle = self.phase()
        if ph in ("heat", "print") and cycle != self.last_cycle:
            self.last_cycle = cycle
            self.start_wall = int(time.time())
        if ph == "heat":
            # В записи K1C: стол 60, сопло 150 на время самотеста, затем рабочая температура.
            tn, tb = (150 if t < a.heat * 0.7 else 220), 60
        elif ph == "print":
            tn, tb = 220, 60
        else:
            tn, tb = 0, 0
        amb = 22.0
        self.nozzle += ((tn or amb) - self.nozzle) * (1 - math.exp(-dt / (6.0 if tn else 45.0)))
        self.bed += ((tb or amb) - self.bed) * (1 - math.exp(-dt / (20.0 if tb else 90.0)))
        self.nozzle += random.uniform(-0.03, 0.03)

        total_layers = 125
        progress = 0
        layer = 0
        job_time = 0
        left = 0
        used = 0
        pos = "X:0.00 Y:0.00 Z:0.00"
        state = 0
        device_state = 0
        self_test = 0
        name = ""
        flow = speed = 0.0
        fans = (0, 0, 0)
        if ph == "heat":
            state, device_state, name = 1, 1, f"{GCODE_DIR}/{FILE}"
            self_test = max(1, min(100, int(t / (a.heat * 0.7) * 100)))
            job_time = int(t)
            left = int(a.print)
            pos = "X:114.00 Y:113.00 Z:0.00"
        elif ph == "print":
            state, device_state, name, self_test = 1, 1, f"{GCODE_DIR}/{FILE}", 100
            frac = t / a.print
            progress = min(99, int(frac * 100))
            layer = max(1, min(total_layers, int(frac * total_layers) + 1))
            job_time = int(a.heat + t)
            left = max(0, int(math.ceil(a.print - t)))
            used = int(3870 * frac)
            z = round(0.2 * layer, 2)
            pos = f"X:{100 + random.uniform(-40, 40):.2f} Y:{100 + random.uniform(-40, 40):.2f} Z:{z:.2f}"
            flow = round(random.uniform(5.0, 17.0), 6)
            speed = round(random.uniform(100.0, 200.0), 6)
            fans = (100, 0, 50) if layer > 2 else (0, 0, 0)
            if self.paused:
                state = 5
        elif ph == "done":
            # Завершение по симулятору ha_creality_ws: state 0, прогресс 100,
            # имя файла сохраняется, цели нагрева 0. Записи с реального принтера нет.
            state, progress, name = 0, 100, f"{GCODE_DIR}/{FILE}"
            layer, self_test, job_time, used = total_layers, 100, int(a.heat + a.print), 3870
        if ph != "print":
            self.paused = False

        v = {
            "TotalLayer": total_layers if name else 0,
            "accelToDecelLimits": 20000,
            "accelerationLimits": 20000,
            "aiDetection": 0,
            "aiFirstFloor": 0,
            "aiPausePrint": 0,
            "aiSw": 0,
            "autoLevelResult": "",
            "autohome": "X:1 Y:1 Z:1" if name else "X:0 Y:0 Z:0",
            "auxiliaryFanPct": fans[2],
            "bedTemp0": round(self.bed, 2),
            "bedTemp1": 0.0,
            "bedTemp2": 0.0,
            "bedTempAutoPid": 0,
            "boxTemp": int(round(21 + (self.bed - 22) * 0.15)),
            "caseFanPct": fans[1],
            "cfsConnect": 0,
            "connect": 1,
            "cornerVelocityLimits": 5,
            "curFeedratePct": 100,
            "curFlowratePct": 100,
            "curPosition": pos,
            "dProgress": progress,
            "deviceState": device_state,
            "enableSelfTest": 1,
            "err": {"errcode": 0, "key": 0, "value": ""},
            "fan": 1 if fans[0] else 0,
            "fanAuxiliary": 1 if fans[2] else 0,
            "fanCase": 1 if fans[1] else 0,
            "features": ["videoInfo.videoEncryption"],
            "feedState": 0,
            "hostname": a.hostname,
            "layer": layer,
            "lightSw": self.light,
            "materialDetect": 1,
            "materialDetector1": 0,
            "materialStatus": 0,
            "maxBedTemp": 100,
            "maxBoxTemp": 60,
            "maxNozzleTemp": 300,
            "model": a.model,
            "modelFanPct": fans[0],
            "modelVersion": "printer hw ver:;printer sw ver:;DWIN hw ver:CR4CU220812S11;DWIN sw ver:1.3.5.22;",
            "nozzleMoveSnapshot": 0,
            "nozzleTemp": round(self.nozzle, 2),
            "nozzleTempAutoPid": 0,
            "powerLoss": 0,
            "pressureAdvance": 0.04,
            "printFileName": name,
            "printFileType": 1,
            "printId": f"local_{self.start_wall}" if name else "",
            "printJobTime": job_time,
            "printLeftTime": left,
            "printProgress": progress,
            "printStartTime": self.start_wall if name else 0,
            "realTimeFlow": flow,
            "realTimeSpeed": speed,
            "repoPlrStatus": 0,
            "smoothTime": 0.04,
            "state": state,
            "targetBedTemp0": tb,
            "targetBedTemp1": 0,
            "targetBedTemp2": 0,
            "targetBoxTemp": 0,
            "targetNozzleTemp": tn,
            "tfCard": 1,
            "upgradeStatus": 0,
            "usedMaterialLength": used,
            "velocityLimits": 600,
            "video": 1,
            "video1": 0,
            "videoElapse": 0,
            "videoElapseFrame": 0,
            "videoElapseInterval": 0,
            "webrtcSupport": 1,
            "withSelfTest": self_test,
        }
        for k in STRING_NUMBER_FIELDS:
            if isinstance(v.get(k), (int, float)):
                v[k] = f"{float(v[k]):.6f}"
        self.values = v

    def snapshot(self):
        return dict(self.values)


def dumps(obj):
    return json.dumps(obj, separators=(",", ":"))


async def main_async(a):
    printer = Printer(a)
    clients = set()

    async def ticker():
        while True:
            await asyncio.sleep(0.5)
            printer.tick()

    async def handler(ws):
        clients.add(ws)
        peer = ws.remote_address
        sent = printer.snapshot()
        full = dumps(sent)
        await ws.send(full)
        await ws.send(dumps({"connectionCount": len(clients)}))
        if a.verbose:
            print(f"[k1] {peer} подключён, полный кадр {len(full.encode())} байт")

        async def pusher():
            nonlocal sent
            while True:
                await asyncio.sleep(1.0)
                cur = printer.snapshot()
                delta = {k: val for k, val in cur.items() if sent.get(k) != val}
                if delta:
                    sent.update(delta)
                    msg = dumps(delta)
                    await ws.send(msg)
                    if a.verbose:
                        print(f"[k1] -> дельта {len(msg)} байт: {msg[:120]}")

        task = asyncio.create_task(pusher())
        try:
            async for raw in ws:
                text = raw.decode("utf-8", "ignore") if isinstance(raw, bytes) else raw
                if text == "ok":
                    continue
                try:
                    msg = json.loads(text)
                except ValueError:
                    continue
                if not isinstance(msg, dict):
                    continue
                if msg.get("ModeCode") == "heart_beat":
                    await ws.send("ok")
                    continue
                params = msg.get("params") if isinstance(msg.get("params"), dict) else {}
                if msg.get("method") == "get":
                    for key in params:
                        if key == "reqPrintObjects":
                            await ws.send(dumps({"current_object": "", "excluded_objects": "[ ]",
                                                 "objects": "[ ]"}))
                        elif key in ("boxsInfo", "reqGcodeFile", "reqGcodeList", "reqHistory",
                                     "reqElapseVideoList", "reqMaterials", "boxConfig",
                                     "reqMaterialBoxsInfo"):
                            continue  # ответы этих запросов не эмулируются
                        else:
                            sent = printer.snapshot()
                            await ws.send(dumps(sent))
                elif msg.get("method") == "set":
                    if "pause" in params:
                        printer.paused = bool(int(params["pause"]))
                    if "lightSw" in params:
                        printer.light = 1 if int(params["lightSw"]) else 0
                    if "stop" in params:
                        printer.t0 = time.monotonic()  # остановка: сразу в простой
                    printer.tick(0)
        except ConnectionClosed:
            pass
        finally:
            task.cancel()
            clients.discard(ws)
            if a.verbose:
                print(f"[k1] {peer} отключён")

    asyncio.create_task(ticker())
    async with serve(handler, a.bind, a.port, ping_interval=None, max_size=None):
        print(f"Creality K1 WS: ws://{a.bind}:{a.port}  модель {a.model}")
        while True:
            await asyncio.sleep(5)
            v = printer.snapshot()
            print(f"  state={v['state']} progress={v['printProgress']}% сопло {v['nozzleTemp']}/"
                  f"{v['targetNozzleTemp']} стол {v['bedTemp0']}/{v['targetBedTemp0']} "
                  f"осталось {v['printLeftTime']} с")


def start_http(a):
    png = make_png(300, 300, seed=7)

    class H(BaseHTTPRequestHandler):
        def log_message(self, *x):
            pass

        def do_GET(self):
            if self.path.split("?")[0] == "/downloads/original/current_print_image.png":
                self.send_response(200)
                self.send_header("Content-Type", "image/png")
                self.send_header("Content-Length", str(len(png)))
                self.end_headers()
                self.wfile.write(png)
            else:
                self.send_response(404)
                self.send_header("Content-Length", "0")
                self.end_headers()

    srv = ThreadingHTTPServer((a.bind, a.http_port), H)
    srv.daemon_threads = True
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    print(f"Превью: http://{a.bind}:{a.http_port}/downloads/original/current_print_image.png")


def main():
    p = argparse.ArgumentParser(description="Эмулятор Creality K1 (WebSocket 9999)")
    p.add_argument("--bind", default="0.0.0.0")
    p.add_argument("--port", type=int, default=9999)
    p.add_argument("--http-port", type=int, default=8081, help="порт превью (на принтере 80); 0 — выкл.")
    p.add_argument("--model", default="K1C", help="K1, K1C, CR-K1 Max и т. п.")
    p.add_argument("--hostname", default="K1C-0000")
    p.add_argument("--idle", type=float, default=20)
    p.add_argument("--heat", type=float, default=30)
    p.add_argument("--print", type=float, default=180)
    p.add_argument("--done", type=float, default=20)
    p.add_argument("-v", "--verbose", action="store_true")
    a = p.parse_args()
    if a.http_port:
        start_http(a)
    try:
        asyncio.run(main_async(a))
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
