# Wi-Fi и матрица HUB75: известные проблемы

Сводка чужих сообщений о потере Wi-Fi на ESP32/ESP32-S3, когда та же плата выводит изображение на HUB75 через `ESP32-HUB75-MatrixPanel-DMA`. Собрано 2026-12-08 по открытым источникам. Своих замеров здесь нет. Сюда же записывать результаты проверок на Pixel.

## Симптомы у других

- Растёт пинг (сотни мс), теряются пакеты, падают HTTPS-запросы.
- При RSSI −40 дБм и `setSleep(false)` проблема остаётся.
- Если DMA не запущен, сеть работает: ~100 % успешных запросов. С запущенным DMA — около 0 % (MatrixPortal S3, 64×64, без внешних проводов).
- Первое подключение к Wi-Fi чувствительнее к помехам, чем уже установленное соединение.
- Помехи частично остаются, даже когда матрица подключена, а библиотека отрисовки не загружена (одно сообщение, не подтверждено).

## Что пишет автор библиотеки

- README: «High-frequency DMA signals may cause Wi-Fi interference on some board designs».
- README: «The Adafruit MatrixPortal S3 can experience Wi-Fi radio issues with this library». Если нужен Wi-Fi, автор эту плату не рекомендует.
- Провода к панели — не длиннее 10 см: «20cm jumper cables are like a TV antenna».
- Wi-Fi запускать до старта DMA, ради калибровки радио. Это предположение автора. Замером в обсуждении его не проверяли.
- Импульсные блоки питания добавляют шум. Для проверки он предлагает питание от USB-аккумулятора.
- На каждую панель — конденсатор 1000–2000 мкФ между VCC и GND. Это рекомендация по питанию панели, не мера против помех Wi-Fi.

## Что пробовали и с каким результатом

| Мера | Результат | Источник |
|---|---|---|
| Частота вывода 8/10/15/20 МГц | не помогло | #656 |
| Разные `latch_blanking`, FM6126A, одна и две страницы буфера, меньшая глубина цвета, разная яркость | не помогло | #656 |
| Провода до 15 мм | не помогло для Wi-Fi; на картинку длина влияет | #656 |
| Конденсатор 470 мкФ + керамика | не помогло | #656 |
| Все выводы GND платы на землю | не помогло | #656 |
| Алюминиевый скотч на модуле ESP32 | не помогло | #656 |
| Другой блок питания (лабораторный вместо трансформаторного) | неясно | #656 |
| Модуль ESP32 с внешней антенной | результат не сообщён | #656 |
| Экран из алюминиевого скотча за разъёмом HUB75, между панелью и ESP32 | заметно помогло, особенно первому подключению | #656 |
| Выводы матрицы на GND без библиотеки | неясно | #656 |
| `stopDMAoutput()` на время подключения Wi-Fi | эффект слабый или не виден | #656 |
| DMA останавливать на время сетевого запроса, потом запускать снова | ~100 % успешных запросов против ~0 % | #656, PR #939 |
| `setSleep(false)` | не помогло само по себе | #656 |
| Отдельная плата для сети, отдельная для панели | предложено, результат не сообщён | #656 |
| Плата S2 с буфером уровней (Huidu HD-WF1) | предложено, результат не сообщён | #656 |

PR #939 добавляет в библиотеку `resumeDMAoutput()` для остановки и повторного запуска вывода. Статус слияния не проверен.

## Общие причины нестабильного Wi-Fi на ESP32-S3

Не связаны с HUB75, но могут давать похожую картину:

- WPA3, ширина канала 40 МГц, Wi-Fi 6 на роутере. Проверять на 2,4 ГГц, WPA2, 20 МГц.
- Слабая или плохо согласованная антенна на дешёвых платах. Замена антенны дала прирост не меньше 10 дБ.
- Перегрев под нагрузкой (одно сообщение, не подтверждено).
- Неточный или нестабильный кварц.

## Что уже есть в Pixel

- Wi-Fi стартует раньше матрицы: `s_link.begin()` вызывается до `panelCreate()` в `src/main.cpp`. Совет автора библиотеки выполнен.
- Флаг `PIXEL_PANEL_DRIVE` в `lib/pixel-board/src/pixel_board.h` ослабляет драйвер выводов матрицы. В найденных источниках этот способ никто не проверял.
- Порог детектора просадки питания поднят до 2,84 В (`src/main.cpp`). При питании панели от USB радио переставало передавать, а детектор молчал. Внешне это выглядело как потеря связи.
- В `platformio.ini` записано: TLS-рукопожатие роняет кучу, и Wi-Fi не может выделить RX-буфер. Значит, обрывы могут быть и от нехватки памяти, а не от радиопомех.
- По Huidu HD-WF2 конкретных сообщений о Wi-Fi не найдено.

## Как отделить помехи от остальных причин

1. Собрать прошивку без `panelCreate()` или сразу вызвать `stopDMAoutput()`. Проверить, остаются ли обрывы.
2. Если обрывы пропали, причина в выводе на матрицу. Проверить экран между разъёмом HUB75 и антенной, затем остановку DMA на время запросов.
3. Если обрывы остались, смотреть в журнале минимум свободной кучи (`PIXEL_MEM_PROBE`, см. [memory-budget.md](memory-budget.md)) и причину отключения `WIFI_REASON_*`.
4. Повторить на роутере с 2,4 ГГц, WPA2 и каналом 20 МГц.

## Источники

- [ESP32-HUB75-MatrixPanel-DMA — README](https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA)
- [Discussion #656: Poor WiFi performance or noise when using long wires](https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA/discussions/656)
- [Discussion #258: MatrixPortal S3, Wi-Fi и HUB75](https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA/discussions/258)
- [Issues библиотеки](https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA/issues)
- [ESP32 + RGBMatrix + WiFi STA problem (esp32.com)](https://esp32.com/viewtopic.php?p=110021) — страница закрыта защитой от ботов, содержимое не прочитано.
- [WLED: HUB75](https://kno.wled.ge/advanced/HUB75/) — свой 5 В для панели; о Wi-Fi только проблема с аудио на классическом ESP32.
- [WLED forum: Problem with HUB75 Adafruit Matrix Portal S3](https://wled.discourse.group/t/problem-with-hub75-adafruit-matrix-portal-s3/13630)
- [Adafruit MatrixPortal S3](https://learn.adafruit.com/adafruit-matrixportal-s3/overview)
- [Arduino forum: ESP32-S3 + P10 HUB75 not working](https://forum.arduino.cc/t/esp32-s3-plus-p10-rgb-hub75-32-by-16-one-quarter-scan-panel-not-working/1454590)
- [Arduino forum: ESP32 reboots with WS2812 matrix sharing power](https://forum.arduino.cc/t/esp32-reboots-with-8x32-ws2812-matrix-when-sharing-power-source/848329) — другой тип светодиодов, только по аналогии.
- [DFRobot forum: ESP32-S3 Wi-Fi compatibility](https://www.dfrobot.com/forum/topic/402211)
- [Elektor: ESP32-S3 Zero antenna mod](https://www.elektormagazine.com/labs/esp32-s3-zero-antenna-mod)
- [Home Assistant: ESP32S3 unreliable operation](https://community.home-assistant.io/t/esp32s3-unreliable-operation/1024136)
- [esp32.com: poor Wi-Fi despite strong RSSI](https://esp32.com/viewtopic.php?p=24948)
- [Hackaday: Raspberry Pi 4 HDMI jamming its own Wi-Fi](https://hackaday.com/2019/11/28/raspberry-pi-4-hdmi-is-jamming-its-own-wifi/) — аналогичный случай, помеха от собственной шины.
