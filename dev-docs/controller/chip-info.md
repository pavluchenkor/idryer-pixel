# Чипы плат Pixel

Сведения о процессорах и памяти плат, на которых работает Pixel. Нужны для
оценки запаса ОЗУ: куча и DMA-буферы матрицы берутся из одной внутренней
SRAM 512 КБ.

## ESP32-S3-DevKitC-1 (плата разработки)

Снято 2026-10-21 с порта `/dev/cu.usbserial-210` (CP2102N), esptool v4.9.0:

```bash
~/.platformio/penv/bin/python -m esptool --port /dev/cu.usbserial-210 chip_id
~/.platformio/penv/bin/python -m esptool --port /dev/cu.usbserial-210 flash_id
~/.platformio/penv/bin/python -m espefuse --port /dev/cu.usbserial-210 summary
```

| Параметр | Значение |
| --- | --- |
| Чип | ESP32-S3 (QFN56), ревизия v0.1 |
| Features | WiFi, BLE — встроенной PSRAM нет |
| Кварц | 40 МГц |
| MAC | `84:f7:03:c0:36:e4` |
| `PKG_VERSION` | 0 |
| `WAFER_VERSION` | major 0, minor 1 |
| `BLK_VERSION` | major 1 (ADC calib V1), minor 2 |
| `PSRAM_CAPACITY` / `PSRAM_VENDOR` | 0 / None |
| `FLASH_CAP` / `FLASH_VENDOR` | None / None — flash вне корпуса чипа |
| Flash | внешняя, ID производителя `c8` (GigaDevice), устройство `4017`; 8 МБ, 4 линии данных |
| Напряжение flash | 3,3 В, задаётся выводом GPIO45 |
| Flash encryption / Secure Boot | выключены |
| `DIS_USB_OTG_DOWNLOAD_MODE` | True |
| `DIS_USB_SERIAL_JTAG`, `DIS_PAD_JTAG` | False |

## Huidu HD-WF2

Снято 2026-10-21 через встроенный USB процессора (разъём USB-A платы),
порт `/dev/cu.usbmodem2101`, те же команды esptool v4.9.0. Через внешний
адаптер CH340 плата не ответила.

| Параметр | Значение |
| --- | --- |
| Маркировка | `ESP32-S3`, `152026`, `FC00MDD202` |
| Чип | ESP32-S3 (QFN56), ревизия v0.2 |
| Features | WiFi, BLE — встроенной PSRAM нет |
| Кварц | 40 МГц |
| USB | USB-Serial/JTAG, VID:PID `303A:1001` |
| MAC | `80:45:6b:3e:6e:e0` |
| `PKG_VERSION` | 0 |
| `WAFER_VERSION` | major 0, minor 2 |
| `BLK_VERSION` | major 1 (ADC calib V1), minor 4 |
| `PSRAM_CAPACITY` / `PSRAM_VENDOR` | 0 / None |
| `FLASH_CAP` / `FLASH_VENDOR` | None / None — flash вне корпуса чипа |
| Flash | внешняя, ID производителя `5e`, устройство `4017`; 8 МБ, 4 линии данных |
| Напряжение flash | 3,3 В, задаётся выводом GPIO45 |
| Flash encryption / Secure Boot | выключены |
| `DIS_USB_OTG_DOWNLOAD_MODE` | False |
| `DIS_USB_SERIAL_JTAG`, `DIS_PAD_JTAG` | False |

Производитель flash с ID `5e` не определён по документам; предположительно
Zbit Semiconductor.

Наличие внешней микросхемы PSRAM на плате не проверено. Проверка — сборка
с `CONFIG_SPIRAM=y` и `CONFIG_SPIRAM_IGNORE_NOTFOUND=y` и запись журнала
загрузки.

## Вывод

По ОЗУ обе платы одинаковы: 512 КБ внутренней SRAM без PSRAM. Отдельной
памяти для DMA нет — DMA-буферы матрицы занимают ту же SRAM, что и куча.
