<!--
SPDX-License-Identifier: GPL-3.0-or-later
Copyright 2026 Ruslan Pavluchenko
-->
# Эмуляторы принтеров для отладки iDryer Pixel

Набор скриптов, которые изображают локальный сетевой интерфейс нескольких 3D-принтеров. Каждый эмулятор прогоняет цикл печати по кругу: простой → нагрев → печать с ростом прогресса и температур → завершение → снова простой.

Формат сообщений взят из открытых клиентов, SDK производителей и исходников прошивок; ссылки приведены у каждого эмулятора. Всё, что не подтверждено источником, перечислено в разделе «Что не подтверждено».

## Требования

- Python 3.10+ с пакетами `websockets` (Creality, Elegoo CC1) и `paho-mqtt` 2.x (Elegoo CC2).
- `mosquitto` и `mosquitto_passwd` для Elegoo CC2 (по умолчанию `/opt/homebrew/sbin/mosquitto`, `/opt/homebrew/bin/mosquitto_passwd`).

```bash
python -m pip install websockets paho-mqtt
```

Все серверы слушают `0.0.0.0`. Длительность фаз задаётся ключами `--idle`, `--heat`, `--print`, `--done` (секунды). Ключ `-v` включает журнал запросов с размерами ответов.

## Сводка

| Эмулятор | Файл | Порты | Учётные данные |
|---|---|---|---|
| FlashForge Adventurer 5M / 5M Pro | `flashforge_5m.py` | TCP 8898 (HTTP), TCP 8899 (G-code) | `serialNumber` `SNMOMC9900728`, `checkCode` `0e35a229` |
| PrusaLink (MK4 / Core One) | `prusalink_mk4.py` | TCP 80 (HTTP) | Digest, `maker` / `pass1234` |
| Creality K1 / K1C / K1 Max | `creality_k1.py` | TCP 9999 (WebSocket), TCP 8081 (превью) | нет |
| Elegoo Centauri Carbon | `elegoo_cc1_sdcp.py` | TCP 3030 (WebSocket), UDP 3000 | нет |
| Elegoo Centauri Carbon 2 | `elegoo_cc2_broker.sh` + `elegoo_cc2_mqtt.py` | TCP 1885 (MQTT), UDP 52700 | MQTT `elegoo` / `123456` |

## FlashForge Adventurer 5M / 5M Pro

```bash
python flashforge_5m.py --serial SNMOMC9900728 --check-code 0e35a229
python flashforge_5m.py --base          # базовая 5M (pid 35)
python flashforge_5m.py --lan-off       # ответ code -2
```

HTTP 8898, все маршруты кроме `/getThum` — `POST` с JSON `{"serialNumber": "...", "checkCode": "..."}`:

- `/detail` — полный статус: `status`, `printProgress` (0.0–1.0), `estimatedTime` (осталось, с), `printDuration` (прошло, с), `rightTemp`/`rightTargetTemp`, `platTemp`/`platTargetTemp`, `printFileName`, `printFileThumbUrl`, `printLayer`/`targetPrintLayer` и остальные поля прошивки 3.2.7;
- `/product`, `/gcodeList`, `/gcodeThumb` (`imageData` — PNG в base64), `/control`, `/printGcode`, `/checkCode`;
- `GET /getThum` — миниатюра текущей печати, `image/bmp`.

Ошибки аутентификации приходят с HTTP 200, признак — поле `code`:

| Условие | Ответ |
|---|---|
| нет поля или не строка | `{"code":-1,"message":"Parameters is error"}` |
| неверный `serialNumber` | `{"code":1,"message":"SN is different"}` |
| неверный `checkCode` | `{"code":1,"message":"Access code is different"}` |
| LAN-режим выключен | `{"code":-2,"message":"Lan mode error"}` |

Значения `status` в цикле: `ready` → `heating` → `printing` → `completed` → `ready`.

TCP 8899: команды с префиксом `~`, строки `\r\n`: `~M601 S1`, `~M602`, `~M115`, `~M105`, `~M27`, `~M119`.

Источники:
- https://github.com/Parallel-7/flashforge-api-docs — `endpoints/endpoints_5m_3.2.7.yaml`, wiki: HTTP-REST-API, Authentication, Error-Codes, State-Machines, TCP-Protocol, Printer-PIDs;
- https://github.com/GhostTypes/ff-5mp-api-py — `flashforge/api/constants/endpoints.py`, `flashforge/models/machine_info.py`, `flashforge/api/controls/info.py`, `flashforge/api/controls/files.py`.

## PrusaLink (MK4 / MK4S / Core One)

```bash
python prusalink_mk4.py --port 80 --password pass1234
python prusalink_mk4.py --coreone --hostname prusa-coreone
python prusalink_mk4.py --accept-qop    # отладка: принимать Digest с qop=auth
```

Маршруты (все требуют аутентификации): `GET /api/version`, `/api/v1/info`, `/api/v1/status`, `/api/v1/job`, `/api/v1/storage`, `/thumb/s/<путь>` (16×16) и `/thumb/l/<путь>` (крупная), путь берётся из `file.refs` ответа `/api/v1/job`.

Аутентификация повторяет прошивку Buddy:

- без заголовка `Authorization` или с неверным ответом — `401`:
  ```
  HTTP/1.1 401 Unauthorized
  Content-Type: text/plain
  Connection: keep-alive
  Content-Length: 20
  WWW-Authenticate: Digest realm="Printer API", nonce="8f7e022d000003e8", stale=false
  ```
- `qop` в заголовке не объявляется. Ответ считается по RFC 2069:
  `HA1 = MD5("maker:Printer API:<пароль>")`, `HA2 = MD5("GET:<URI запроса>")`, `response = MD5(HA1:nonce:HA2)`;
- nonce — 16 шестнадцатеричных цифр: 32 бита случайного числа и 32 бита секунд с загрузки; действует 300 с, затем приходит `401` с `stale=true`;
- имя пользователя, `realm` и `uri` из заголовка клиента прошивка не сверяет: для расчёта берутся константа `maker` и фактический URI запроса;
- заголовок `X-Api-Key` принимается, только если эмулятор запущен с `--api-key`.

JSON отдаётся с `Transfer-Encoding: chunked` (длина блока — 4 шестнадцатеричные цифры, например `0134`), если клиент держит соединение (HTTP/1.1 без `Connection: close`). При `Connection: close` или HTTP/1.0 тело идёт без длины, соединение закрывается.

`/api/v1/job` при отсутствии задания отвечает `204 No Content`. После печати `printer.state` равен `FINISHED`, затем `IDLE`.

Источники:
- https://github.com/prusa3d/Prusa-Firmware-Buddy — `lib/WUI/nhttp/req_parser.cpp`, `status_page.cpp`, `headers.cpp`, `send_json.cpp`, `status_renderer.cpp`, `lib/WUI/link_content/basic_gets.cpp`, `prusa_link_api_v1.cpp`, `prusa_link_api_octo.cpp`, `previews.cpp`, `lib/WUI/wui_api.h`, `src/common/http/types.h`, `src/common/http/chunked.h`, `src/state/printer_state.cpp`, `include/common/printer_model_data.hpp`;
- https://github.com/prusa3d/Prusa-Link-Web — `spec/openapi.yaml`.

## Creality K1 / K1C / K1 Max

```bash
python creality_k1.py
python creality_k1.py --model K1 --hostname K1-0000 --http-port 0
```

Протокол:

1. Клиент подключается к `ws://<ip>:9999` (официальный веб-интерфейс запрашивает подпротокол `wsslicer`).
2. Принтер сразу присылает полный кадр (около 1,5 КБ), затем дельты — только изменённые ключи.
3. Клиент раз в несколько секунд шлёт `{"ModeCode":"heart_beat","msg":"<время>"}`, принтер отвечает текстом `ok`.
4. `{"method":"get","params":{"ReqPrinterPara":1}}` — полный кадр заново.

Поля состояния: `state` (0 — простой, 1 — печать, 5 — пауза, 4 — остановлено), `deviceState`, `printProgress`, `printLeftTime` (с), `printJobTime` (с), `printFileName` (полный путь), `nozzleTemp`/`targetNozzleTemp`, `bedTemp0`/`targetBedTemp0`, `layer`/`TotalLayer`, `withSelfTest`. Температуры передаются строками: `"nozzleTemp":"21.530000"`.

Превью: `GET http://<ip>/downloads/original/current_print_image.png` (в эмуляторе порт `--http-port`, по умолчанию 8081).

Источники:
- https://github.com/3dg1luk43/ha_creality_ws — запись реального K1C `tools/tests/fixtures/k1c_cancel_during_self_test.jsonl` (прошивка 1.3.5.22), `docs/internal/reference/01-protocol-and-core.md`, `07-simulator.md`, `custom_components/ha_creality_ws/ws_client.py`, `const.py`, `image.py`, `tools/simulator/protocol.py`, `frames.py`, `profiles.py`, `printer.py`;
- https://pypi.org/project/creality-k1-api/ — `creality_k1_api/client.py` (0.0.3);
- https://github.com/pdromnt/k2dash — `src/printer/crealityProtocol.ts`, `src/composables/usePrinterWs.ts`.

## Elegoo Centauri Carbon (SDCP v3)

```bash
python elegoo_cc1_sdcp.py --mainboard 48551d180103147000001c0000000000
```

1. Обнаружение: UDP-строка `M99999` на порт 3000, ответ — JSON с `Data.MainboardID`.
2. Подключение: `ws://<ip>:3030/websocket`. В простое и при печати принтер сразу присылает кадр `Attributes`.
3. Запрос: `{"Id":"<MainboardID>","Data":{"Cmd":0,"Data":{},"RequestID":"<hex16>","MainboardID":"<id>","TimeStamp":<мс>,"From":1},"Topic":"sdcp/request/<id>"}`.
4. Ответ: подтверждение на `sdcp/response/<id>` с `Data.Data.Ack = 0`, затем кадр `{"Status":{...},"MainboardID":...,"TimeStamp":...,"Topic":"sdcp/status/<id>"}`.
5. `Cmd 512` с `{"TimePeriod": <мс>}` — периодическая рассылка статуса.
6. Heartbeat: текст `ping`, ответ `pong`.

Поля: `Status.TempOfNozzle`, `TempTargetNozzle`, `TempOfHotbed`, `TempTargetHotbed`, `TempOfBox`, `PrintInfo.Status` (13 — печать, 9 — завершено, 6 — пауза, 16 — нагрев), `PrintInfo.Progress` (%), `CurrentTicks`/`TotalTicks` (с), `Filename`, `CurrentLayer`/`TotalLayer`.

Источники:
- https://github.com/cbd-tech/SDCP-Smart-Device-Control-Protocol-V3.0.0 — спецификация SDCP V3.0.0;
- https://github.com/ELEGOO-3D/elegoo-link — `src/lan/adapters/elegoo_fdm_cc/elegoo_fdm_cc_message_adapter.cpp`, `src/lan/adapters/elegoo_cc_adapters.h`, `src/lan/protocols/websocket_base.cpp`;
- https://github.com/bjan/pycentauri — `docs/PROTOCOL.md`, `src/pycentauri/sdcp.py`, `tests/test_sdcp.py`;
- https://github.com/danielcherubini/elegoo-homeassistant — `scripts/test_server.py` (только состав `Attributes`).

## Elegoo Centauri Carbon 2 (MQTT, LAN Only)

Порты 1883 и 1884 на этом Mac заняты, поэтому брокер эмулятора слушает **1885**. На принтере брокер слушает 1883.

```bash
bash elegoo_cc2_broker.sh 123456             # брокер, пароль = код доступа
python elegoo_cc2_mqtt.py --access-code 123456 --sn CC2ABCD1234567890
```

1. Обнаружение (необязательно): UDP `{"id":0,"method":7000}` на порт 52700, ответ содержит `result.sn`.
2. MQTT 3.1.1, логин `elegoo`, пароль — код доступа (без кода — `123456`). `client_id` в формате SDK: `1_PC_<4 цифры>`.
3. Подписка: `elegoo/<sn>/<client_id>/api_response`, `elegoo/<sn>/api_status`, `elegoo/<sn>/<request_id>/register_response`.
4. Регистрация: публикация `{"client_id":"1_PC_1234","request_id":"1_PC_1234_req"}` в `elegoo/<sn>/api_register`, ответ `{"client_id":"1_PC_1234","error":"ok"}`.
5. Запросы в `elegoo/<sn>/<client_id>/api_request`: `{"id":1,"method":1002,"params":{}}` — полный статус; ответ `{"id":1,"method":1002,"result":{"error_code":0,...}}`.
6. События: `{"id":N,"method":6000,"result":{<только изменённые поля>}}` в `api_status` и в `api_response` каждого зарегистрированного клиента. Клиент сливает дельту в полный статус.
7. Heartbeat: `{"type":"PING"}` в `api_request`, ответ `{"type":"PONG"}`. Без PING 65 с эмулятор снимает клиента с регистрации и перестаёт ему отвечать.

Поля статуса: `machine_status.status` (1 — простой, 2 — печать), `machine_status.sub_status` (2075 — печать, 2077 — завершено, 2502 — пауза, 1405/1045 — нагрев стола/сопла), `print_status.progress`, `remaining_time_sec`, `print_duration`, `filename`, `current_layer`/`total_layer`, `extruder.temperature`/`target`, `heater_bed.temperature`/`target`, `ztemperature_sensor.temperature`.

Источники:
- https://github.com/ELEGOO-3D/elegoo-link — `src/lan/adapters/elegoo_fdm_cc2/elegoo_fdm_cc2_protocol.cpp`, `elegoo_fdm_cc2_message_adapter.cpp`, `elegoo_fdm_cc2_discovery_strategy.cpp`, `src/lan/adapters/elegoo_cc2_adapters.h`;
- https://github.com/bjan/pycentauri — `docs/PROTOCOL.md` (раздел Centauri Carbon 2);
- https://github.com/danielcherubini/elegoo-homeassistant — `docs/CC2_PROTOCOL.md`.

## Что не подтверждено

Ни один эмулятор не сверялся с реальным принтером. Ниже — места, где источники расходятся или молчат.

FlashForge:
- `pid`: wiki пишет, что прошивка отдаёт шестнадцатеричную строку (`"0024"`), а пример в той же wiki и модель `ff-5mp-api-py` используют число (`36`). По умолчанию отдаётся число, ключ `--pid-hex` переключает на строку.
- Коды ошибок аутентификации: страница Authentication даёт `code 1` с текстами выше, страница Error-Codes — `code 3 Unauthorized`. Эмулятор использует первый вариант. Порядок проверок (параметры → SN → код) выбран эмулятором.
- `Content-Type`: опечатка `appliation/json` подтверждена только для Creator 5; для 5M неизвестно. Эмулятор отдаёт `application/json`. Состав прочих заголовков, keep-alive и ответ на неизвестный путь не описаны.
- Ответ `/getThum` без активной печати, размеры и формат миниатюр `/gcodeThumb` и `/getThum`.
- Значения полей вроде `location`, `flashRegisterCode`, `tvoc`; сохраняется ли `printFileName` после возврата в `ready`.
- Протокол TCP 8899 реализован частично (6 команд).

PrusaLink:
- Строки `/api/version`: `api` `2.0.0` и `server` `2.1.2` взяты из сообщения на форуме Prusa (MINI); `firmware` `6.10.1+12345` — версия из `version.txt`, номер сборки условный; `printer` `1.4.0` (MK4) и `7.1.0` (Core One) — из `printer_model_data.hpp`.
- Формат серийного номера, имя файла, размер файла, обороты вентиляторов.
- Размер блоков chunked у прошивки зависит от размера сетевого буфера; эмулятор режет по 1024 байта.
- Размер и формат миниатюр (в прошивке PNG из G-code; у реальных файлов размер другой).
- Работа встроенной в ESP-IDF реализации Digest (`esp_http_client`) с этим сервером не проверялась. В ветке master (`components/esp_http_client/lib/http_auth.c`) при отсутствии `qop` ответ считается как `MD5(HA1:nonce:HA2)`, то есть совместимо; в версии ESP-IDF, на которой собрана прошивка Pixel, это не проверено.

Creality K1:
- Полный кадр без `historyList` (в записи он удалён); у реального принтера первый кадр может быть заметно больше.
- Состояние после завершения (`state 0`, прогресс 100, имя файла сохраняется) взято из симулятора `ha_creality_ws`, записи завершения печати в источниках нет. У `k2dash` другая таблица (`deviceState`: 3 — complete), вероятно для K2.
- Выбирает ли принтер подпротокол `wsslicer` в ответе на рукопожатие. Шлёт ли принтер собственный `heart_beat` клиенту.
- Ответы на `reqGcodeFile`, `boxsInfo`, `reqHistory` не эмулируются.
- Порт превью: на принтере 80, здесь 8081.

Elegoo Centauri Carbon:
- Единица `TimeStamp` в кадрах принтера: в спецификации секунды, в запросах `pycentauri` — миллисекунды. Эмулятор отдаёт секунды.
- Расположение `Status`: спецификация и SDK — на верхнем уровне кадра; тесты `pycentauri` — внутри `Data`. Эмулятор следует спецификации и SDK.
- Состав `Attributes` (поля для FDM взяты из тестового сервера `elegoo-homeassistant`), значения `PrintInfo.Status` на этапе нагрева (1 и 16), автоматическая рассылка без `Cmd 512`.
- По `pycentauri` реальный принтер в простое может вообще не рассылать статус после `Cmd 512`; эмулятор рассылает всегда.
- Неизвестный `Cmd` реальный принтер может уронить; эмулятор отвечает `Ack 0`.

Elegoo Centauri Carbon 2:
- Имена объектов: `pycentauri` (прошивка 01.03.02.51) — `gcode_move`, `tool_head`; `elegoo-homeassistant` — `gcode_move_inf`, `toolhead`. Эмулятор использует первый вариант.
- Значения `print_status.state`, `machine_status.status` после завершения, период событий 6000 (в эмуляторе 2 с), шкала вентиляторов (0–255 по `elegoo-homeassistant`).
- Коды ошибок на паузу вне печати (взят `1010`, известный для resume), ответ на неизвестные методы (эмулятор молчит), лимит клиентов (4).
- HTTP `/system/info` на порту 80 не эмулируется: источники расходятся, работает ли он на штатной прошивке.
