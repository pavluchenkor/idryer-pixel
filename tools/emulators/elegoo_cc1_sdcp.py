# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
"""Эмулятор Elegoo Centauri Carbon (первое поколение): SDCP v3 поверх WebSocket
ws://<ip>:3030/websocket и UDP-обнаружение на порту 3000.

Источники формата:
  - https://github.com/cbd-tech/SDCP-Smart-Device-Control-Protocol-V3.0.0 —
    спецификация SDCP V3.0.0 (топики, конверты Status/Attributes, ping/pong,
    обнаружение M99999);
  - https://github.com/ELEGOO-3D/elegoo-link — официальный SDK
    (src/lan/adapters/elegoo_fdm_cc/elegoo_fdm_cc_message_adapter.cpp:
    коды Cmd, перечисления состояний, разбор Status; elegoo_cc_adapters.h:
    heartbeat "ping");
  - https://github.com/bjan/pycentauri (docs/PROTOCOL.md, src/pycentauri/sdcp.py):
    поля статуса прошивки V1.1.x, единицы CurrentTicks/TotalTicks (секунды).

Поддерживаемые запросы (Data.Cmd): 0 статус, 1 атрибуты, 128 старт,
129 пауза, 130 стоп, 131 продолжить, 403 параметры, 512 подписка
{"TimePeriod": мс}. Неизвестный Cmd получает Ack=0 без действия
(реальный принтер на неизвестные Cmd может упасть — см. PROTOCOL.md).

Запуск:
  python elegoo_cc1_sdcp.py
"""
import argparse
import asyncio
import json
import math
import random
import socket
import threading
import time
import uuid

from websockets.asyncio.server import serve
from websockets.exceptions import ConnectionClosed

FILE = "ECC_0.4_Benchy_PLA0.20_42m.gcode"


class Printer:
    def __init__(self, a):
        self.a = a
        self.t0 = time.monotonic()
        self.nozzle = 26.0
        self.bed = 25.0
        self.box = 24.0
        self.paused = False
        self.light = 1
        self.task_id = str(uuid.uuid4())
        self.last_cycle = -1
        self.status = {}
        self.tick()

    def tick(self, dt=0.5):
        a = self.a
        period = a.idle + a.heat + a.print + a.done
        el = time.monotonic() - self.t0
        t = el % period
        cycle = int(el // period)
        if t < a.idle:
            ph = "idle"
        elif t < a.idle + a.heat:
            ph, t = "heat", t - a.idle
        elif t < a.idle + a.heat + a.print:
            ph, t = "print", t - a.idle - a.heat
        else:
            ph, t = "done", t - a.idle - a.heat - a.print
        if ph in ("heat", "print") and cycle != self.last_cycle:
            self.last_cycle = cycle
            self.task_id = str(uuid.uuid4())
        tn, tb = (220, 60) if ph in ("heat", "print") else (0, 0)
        amb = 25.0
        self.nozzle += ((tn or amb) - self.nozzle) * (1 - math.exp(-dt / (7.0 if tn else 45.0)))
        self.bed += ((tb or amb) - self.bed) * (1 - math.exp(-dt / (18.0 if tb else 90.0)))
        self.box += ((32.0 if tn else amb) - self.box) * (1 - math.exp(-dt / 120.0))

        total_layers, total_ticks = 210, int(a.heat + a.print)
        if ph == "idle":
            # sub-статус сохраняет последнее значение (спецификация SDCP):
            # после завершения остаётся 9, после старта эмулятора — 0
            cur, pstat, layer, ticks, prog, name = [0], (9 if cycle else 0), 0, 0, 0, (FILE if cycle else "")
            if cycle:
                layer, ticks, prog = total_layers, total_ticks, 100
        elif ph == "heat":
            cur, pstat, layer, ticks, prog, name = [1], (1 if t < a.heat * 0.3 else 16), 0, t, 0, FILE
        elif ph == "print":
            frac = t / a.print
            cur, pstat, name = [1], (6 if self.paused else 13), FILE
            layer = max(1, int(frac * total_layers))
            ticks = a.heat + t
            prog = min(99, int(frac * 100))
        else:
            cur, pstat, layer, ticks, prog, name = [0], 9, total_layers, total_ticks, 100, FILE
        if ph != "print":
            self.paused = False
        printing = ph == "print"
        x, y = (random.uniform(60, 190), random.uniform(60, 190)) if printing else (0.0, 0.0)
        z = round(layer * 0.2, 2) if printing else 0.0
        self.status = {
            "CurrentStatus": cur,
            "TimeLapseStatus": 0,
            "PlatFormType": 0,
            "TempOfHotbed": round(self.bed, 2),
            "TempOfNozzle": round(self.nozzle, 2),
            "TempOfBox": round(self.box, 2),
            "TempTargetHotbed": tb,
            "TempTargetNozzle": tn,
            "TempTargetBox": 0,
            "CurrenCoord": f"{x:.2f},{y:.2f},{z:.2f}",
            "CurrentFanSpeed": {"ModelFan": 100 if printing and layer > 2 else 0,
                                "AuxiliaryFan": 0,
                                "BoxFan": 60 if printing else 0},
            "ZOffset": 0.415,
            "LightStatus": {"SecondLight": self.light, "RgbLight": [0, 0, 0]},
            "PrintInfo": {
                "Status": pstat,
                "CurrentLayer": layer,
                "TotalLayer": total_layers if name else 0,
                "CurrentTicks": round(ticks, 2),
                "TotalTicks": total_ticks if name else 0,
                "Filename": name,
                "TaskId": self.task_id if name else "",
                "PrintSpeedPct": 100,
                "Progress": prog,
            },
        }

    def attributes(self):
        a = self.a
        return {
            "Name": a.name,
            "MachineName": "Centauri Carbon",
            "BrandName": "ELEGOO",
            "ProtocolVersion": "V3.0.0",
            "FirmwareVersion": "V1.1.46",
            "XYZsize": "256x256x256",
            "MainboardIP": a.ip,
            "MainboardID": a.mainboard,
            "NumberOfVideoStreamConnected": 0,
            "MaximumVideoStreamAllowed": 1,
            "NetworkStatus": "wlan",
            "MainboardMAC": "00:11:22:33:44:55",
            "UsbDiskStatus": 0,
            "Capabilities": ["FILE_TRANSFER", "PRINT_CONTROL", "VIDEO_STREAM"],
            "SupportFileType": ["GCODE"],
            "DevicesStatus": {"ZMotorStatus": 1, "YMotorStatus": 1, "XMotorStatus": 1,
                              "ExtruderMotorStatus": 1, "RelaseFilmState": 0},
            "CameraStatus": 1,
            "RemainingMemory": 5838471168,
        }


def dumps(o):
    return json.dumps(o, separators=(",", ":"))


def start_discovery(a):
    """UDP 3000: на строку M99999 принтер отвечает JSON (спецификация SDCP)."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind((a.bind, a.udp_port))

    def loop():
        while True:
            data, addr = s.recvfrom(1024)
            if data.strip() == b"M99999":
                reply = {"Id": uuid.uuid4().hex, "Data": {
                    "Name": a.name, "MachineName": "Centauri Carbon", "BrandName": "ELEGOO",
                    "MainboardIP": a.ip, "MainboardID": a.mainboard,
                    "ProtocolVersion": "V3.0.0", "FirmwareVersion": "V1.1.46"}}
                s.sendto(dumps(reply).encode(), addr)

    threading.Thread(target=loop, daemon=True).start()
    print(f"Обнаружение: UDP {a.bind}:{a.udp_port} (M99999)")


async def main_async(a):
    pr = Printer(a)
    mb = a.mainboard

    def status_frame():
        return dumps({"Status": pr.status, "MainboardID": mb, "TimeStamp": int(time.time()),
                      "Topic": f"sdcp/status/{mb}"})

    def attributes_frame():
        return dumps({"Attributes": pr.attributes(), "MainboardID": mb, "TimeStamp": int(time.time()),
                      "Topic": f"sdcp/attributes/{mb}"})

    def response(cmd, request_id, data=None):
        return dumps({"Id": uuid.uuid4().hex, "Data": {
            "Cmd": cmd, "Data": data if data is not None else {"Ack": 0},
            "RequestID": request_id, "MainboardID": mb, "TimeStamp": int(time.time())},
            "Topic": f"sdcp/response/{mb}"})

    async def ticker():
        while True:
            await asyncio.sleep(0.5)
            pr.tick()

    async def handler(ws):
        peer = ws.remote_address
        period = [0.0]
        push_task = [None]

        async def send(text):
            await ws.send(text)
            if a.verbose:
                print(f"[cc1] -> {len(text.encode())} байт: {text[:110]}")

        async def pusher():
            while True:
                await asyncio.sleep(period[0])
                await send(status_frame())

        # Спецификация: Attributes при подключении; по PROTOCOL.md — только
        # в простое или при печати (CurrentStatus 0/1).
        if pr.status["PrintInfo"]["Status"] not in (5, 6, 14):
            await send(attributes_frame())
        try:
            async for raw in ws:
                text = raw.decode("utf-8", "ignore") if isinstance(raw, bytes) else raw
                if text == "ping":
                    await ws.send("pong")
                    continue
                try:
                    msg = json.loads(text)
                    d = msg["Data"]
                    cmd = int(d["Cmd"])
                    rid = d.get("RequestID", "")
                    body = d.get("Data") or {}
                except (ValueError, KeyError, TypeError):
                    continue
                if a.verbose:
                    print(f"[cc1] <- Cmd {cmd} {dumps(body)}")
                if cmd == 0:
                    await send(response(0, rid))
                    await send(status_frame())
                elif cmd == 1:
                    await send(response(1, rid))
                    await send(attributes_frame())
                elif cmd == 512:
                    period[0] = max(0.2, int(body.get("TimePeriod", 5000)) / 1000.0)
                    await send(response(512, rid))
                    if push_task[0]:
                        push_task[0].cancel()
                    push_task[0] = asyncio.create_task(pusher())
                elif cmd == 129:
                    pr.paused = True
                    await send(response(cmd, rid))
                elif cmd == 131:
                    pr.paused = False
                    await send(response(cmd, rid))
                elif cmd == 130:
                    pr.t0 = time.monotonic()
                    await send(response(cmd, rid))
                elif cmd == 403:
                    ls = body.get("LightStatus")
                    if isinstance(ls, dict) and "SecondLight" in ls:
                        pr.light = 1 if ls["SecondLight"] else 0
                    await send(response(cmd, rid))
                else:
                    await send(response(cmd, rid))
        except ConnectionClosed:
            pass
        finally:
            if push_task[0]:
                push_task[0].cancel()
            if a.verbose:
                print(f"[cc1] {peer} отключён")

    asyncio.create_task(ticker())
    async with serve(handler, a.bind, a.port, ping_interval=None, max_size=None):
        print(f"Centauri Carbon SDCP: ws://{a.bind}:{a.port}/websocket  MainboardID={mb}")
        while True:
            await asyncio.sleep(5)
            s = pr.status
            pi = s["PrintInfo"]
            print(f"  CurrentStatus={s['CurrentStatus']} PrintInfo.Status={pi['Status']} {pi['Progress']}% "
                  f"сопло {s['TempOfNozzle']}/{s['TempTargetNozzle']} стол {s['TempOfHotbed']}/{s['TempTargetHotbed']}")


def main():
    p = argparse.ArgumentParser(description="Эмулятор Elegoo Centauri Carbon (SDCP v3)")
    p.add_argument("--bind", default="0.0.0.0")
    p.add_argument("--port", type=int, default=3030)
    p.add_argument("--udp-port", type=int, default=3000, help="0 — без обнаружения")
    p.add_argument("--ip", default="192.168.1.107")
    p.add_argument("--mainboard", default="48551d180103147000001c0000000000")
    p.add_argument("--name", default="Centauri Carbon")
    p.add_argument("--idle", type=float, default=20)
    p.add_argument("--heat", type=float, default=30)
    p.add_argument("--print", type=float, default=180)
    p.add_argument("--done", type=float, default=20)
    p.add_argument("-v", "--verbose", action="store_true")
    a = p.parse_args()
    if a.udp_port:
        start_discovery(a)
    try:
        asyncio.run(main_async(a))
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
