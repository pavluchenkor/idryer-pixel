<div align="center">

# iDryer PIXEL

**Большое светодиодное табло для 3D-принтера: ход печати, оставшееся время и всё, что хочется видеть издалека. Собирается своими руками.**

[![Документация](https://img.shields.io/badge/docs-idryer.org-e7352c)](https://docs.idryer.org/projects/idryer/pixel/) [![Telegram](https://img.shields.io/badge/Telegram-iDryer-2ca5e0)](https://t.me/iDryer) [![Discord](https://img.shields.io/badge/Discord-join-5865f2)](https://discord.gg/jGce5eeHHz) [![Лицензия](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](LICENSE)

**[English version](README.md)**

<img src="docs/img/pixel-hero-printer.jpg" width="820" alt="iDryer PIXEL и примеры экранов">

</div>

## Что это

Панель 128×32 точки шириной около полуметра. Подключите один 3D-принтер или сразу несколько: прогресс-бар, проценты, оставшееся время и температуры всегда на виду, без открытой вкладки Klipper и телефона в руках. Когда печать закончилась или принтер остановился с ошибкой, панель подаёт звук.

Работает с **Klipper (Moonraker)**, **FlashForge** и **PrusaLink**, до 10 принтеров на одну панель.

<div align="center">

<img src="docs/img/pixel-photo-shelf.jpg" width="820" alt="Готовый PIXEL в стойке: сушка, график влажности, принтер">

</div>

## Принтеры с одного взгляда

Экраны принтера встроены и работают сразу: печать, готово, ожидание, ошибка. Один принтер может занять весь экран, а несколько могут разделить его между собой.

<div align="center">

<img src="docs/img/pixel-screen-printer-printing.png" width="400" alt="Идёт печать"> <img src="docs/img/pixel-screen-printer-done.png" width="400" alt="Печать закончена">

<img src="docs/img/pixel-screen-printer-fault.png" width="400" alt="Ошибка принтера"> <img src="docs/img/pixel-screen-own-printers.png" width="400" alt="Четыре принтера на одном экране">

</div>

## Одна панель, много применений

- **Домашняя мастерская.** Видно, сколько осталось, не подходя к принтеру.
- **Небольшая студия печати.** Несколько принтеров на одном экране: что печатается и когда каждый закончит.
- **Клиентская зона.** Номера готовых заказов и тех, что ещё печатаются, логотип, часы работы.
- **Стримеры и ютуберы.** С одной стороны зрители и подписчики, с другой ваша картинка или анимация. И участники Discord в сети.
- **Всё, что можно выразить числом.** Погода, курсы, заказы с сайта, нагрузка сервера. Берётся по ссылке или присылается вашим скриптом.
- **Просто для красоты.** Ваши GIF: логотип, пиксельная картинка, приветствие.

<div align="center">

<img src="docs/img/pixel-screen-own-orders.png" width="400" alt="Свой экран: заказы"> <img src="docs/img/pixel-screen-own-game.png" width="400" alt="Свой экран: стрим с картинкой">

<img src="docs/img/pixel-screen-own-sign.png" width="400" alt="Свой экран: логотип и часы работы"> <img src="docs/img/pixel-screen-own-markets.png" width="400" alt="Свой экран: курсы и погода">

</div>

## Свои экраны

Программировать не нужно. На портале или в приложении разделите панель на ячейки, поместите в каждую принтер, число, текст или картинку и сохраните.

<div align="center">

<img src="docs/img/pixel-ui-editor.png" width="560" alt="Конструктор экранов на портале">

</div>

Экранами, иконками и анимациями можно делиться: в общей галерее лежат работы других пользователей.

→ [Лента и экраны](https://docs.idryer.org/projects/idryer/pixel/feed/) · [Источники данных](https://docs.idryer.org/projects/idryer/pixel/sources/)

## Часть большого проекта

PIXEL — часть iDryer, открытого проекта для тех, кто печатает на 3D-принтере. Если вы соберёте и другие устройства iDryer — сушилку филамента, хранилище катушек, нагреватель камеры, — панель подхватит и их: температура, влажность, оставшееся время, графики. Экраны для них тоже встроены. Для работы PIXEL эти устройства не нужны.

<div align="center">

<img src="docs/img/pixel-screen-dryer-main.png" width="400" alt="Сушилка"> <img src="docs/img/pixel-screen-dryer-temp-chart.png" width="400" alt="График температуры">

</div>

## Характеристики

| Параметр | Значение |
|---|---|
| Экран | 128×32 точки: две панели HUB75 P4 по 64×32 |
| Размер изображения | 512×128 мм |
| Контроллер | Huidu HD-WF2 или ESP32-S3-DevKitC-1 |
| Питание | 5 В, от 7 А |
| Звук | MAX98357A и динамик 3 Вт |
| Связь | Wi-Fi 2,4 ГГц |
| Настройка | приложение iDryer, портал [portal.idryer.org](https://portal.idryer.org/) |
| Лента | до 24 элементов, до 8 сохранённых наборов |
| Принтеры | до 10 на одну панель |

## Что понадобится (BOM)

Контроллер нужен один: вариант 1 или вариант 2.

| Компонент | Кол-во | Требования | Amazon | AliExpress |
|---|---|---|---|---|
| **Экран и контроллер** | | | | |
| Панель светодиодная P4 | 2 | HUB75, 64×32, шаг 4 мм, SMD, для помещений, 1/16, 256×128 мм | [P4 256×128](https://www.amazon.com/dp/B0HDTTDBN3) | [лот](https://aliexpress.com/item/1005003258367975.html) |
| Контроллер, вариант 1 | 1 | Huidu HD-WF2 | [HD-WF2](https://www.amazon.com/dp/B0HG6SC9K6) | [поиск](https://www.aliexpress.com/wholesale?SearchText=Huidu+HD-WF2) |
| Контроллер, вариант 2 | 1 | ESP32-S3-DevKitC-1, N8R8 (flash 8 МБ, PSRAM 8 МБ) | [ESP32-S3-DevKitC-1 N8R8](https://www.amazon.de/dp/B0D93D26HW) | [поиск](https://www.aliexpress.com/wholesale?SearchText=ESP32-S3-DevKitC-1+N8R8) |
| **Питание** | | | | |
| Блок питания | 1 | **только 5 В**; MEAN WELL LRS-35-5 (5 В, 7 А, 35 Вт) или LRS-50-5 (5 В, 10 А, 50 Вт); крепление одинаковое | [LRS-35-5](https://www.amazon.com/dp/B019GUOV40), [LRS-50-5](https://www.amazon.com/dp/B019GYOCMM) | [лот](https://aliexpress.com/item/1005012819197040.html) |
| Вход питания IEC C8 | 1 | панельный разъём C8 (2 контакта) | [C8, набор 6 шт.](https://www.amazon.com/dp/B09X74LHSV) | [поиск](https://www.aliexpress.com/wholesale?SearchText=IEC320+C8+socket+panel+mount) |
| Сетевой шнур | 1 | 2 контакта, разъём C7 под вход C8 | [шнур C7](https://www.amazon.com/dp/B09YWNYDYG) | [поиск](https://www.aliexpress.com/wholesale?SearchText=C7+power+cord+2+prong) |
| Выключатель | 1 | клавишный KCD11, 2 контакта, 2 положения, отверстие 10×15 мм | [KCD11, набор 10 шт.](https://www.amazon.com/dp/B0GXWSD5Y5) | [поиск](https://www.aliexpress.com/wholesale?SearchText=KCD11+rocker+switch+2+pin+10x15) |
| **Звук** | | | | |
| Усилитель | 1 | MAX98357A, I2S, класс D | [MAX98357A](https://www.amazon.com/dp/B0HBBN1B29) | [лот](https://de.aliexpress.com/item/1005012452360614.html) |
| Динамик | 1 | 3 Вт, 4 Ом | [3 Вт 4 Ом](https://www.amazon.com/dp/B0D6XN8191) | [лот](https://aliexpress.com/item/1005010527052212.html) |
| Конденсатор | 1 | керамический, 470 пФ, маркировка `471`; для HD-WF2, если звук срывается — см. [Подключение](https://docs.idryer.org/projects/idryer/pixel/wiring/#sound-drops) | [поиск](https://www.amazon.com/s?k=ceramic+capacitor+470pF+471) | [поиск](https://www.aliexpress.com/wholesale?SearchText=ceramic+capacitor+470pF+471) |
| **Провода** | | | | |
| Кабель USB-A — USB-A | 1 | штекер USB-A на обоих концах (папа — папа), с линиями данных; для загрузки прошивки в HD-WF2 | [поиск](https://www.amazon.com/s?k=USB+A+male+to+male+data+cable) | [поиск](https://www.aliexpress.com/wholesale?SearchText=USB+A+male+to+male+data+cable) |
| Провода Dupont | набор | «мама–мама», до 20 см; для усилителя, у ESP32-S3-DevKitC-1 — и для панели | [поиск](https://www.amazon.com/s?k=dupont+jumper+wires+female+to+female+20cm) | [поиск](https://www.aliexpress.com/wholesale?SearchText=dupont+jumper+wires+female+to+female+20cm) |

Ещё нужны провода с наконечниками и термоусадкой, винты M3, вплавляемые резьбовые втулки M3 (heat-set inserts), акрил 542×158 мм с тонировочной плёнкой для лицевой части и пластик для корпуса. Шлейфы и кабели питания обычно идут с панелями.

→ [Полный список, который можно скопировать](https://docs.idryer.org/projects/idryer/pixel/bom/) · [Модели для печати](https://docs.idryer.org/projects/idryer/pixel/cad/)

## Сложность

| | |
|---|---|
| Пайка | требуется |
| 3D-печать | весь корпус, подойдёт PLA |
| **Опасное напряжение** | **да, 110/230 В** |
| Навыки | сборка по инструкции, работа с сетевым напряжением |

> **Питание панелей — только 5 В.** Блок на 12 или 24 В выведет их из строя. Перед любой работой с проводкой отключайте сетевой шнур.

## Быстрый старт

1. **Закажите комплектующие** по [списку](https://docs.idryer.org/projects/idryer/pixel/bom/).
2. **Напечатайте корпус** — [модели](https://docs.idryer.org/projects/idryer/pixel/cad/).
3. **Прошейте контроллер** через [install.idryer.org](https://install.idryer.org/). PIXEL появится в установщике вместе с первым выпуском прошивки.
4. **Соберите** — [сборка по шагам с фотографиями](https://docs.idryer.org/projects/idryer/pixel/assembly/), [подключение](https://docs.idryer.org/projects/idryer/pixel/wiring/).
5. **Включите и отсканируйте QR-код** на панели. Приложение подключит её к Wi-Fi и к вашему аккаунту.

<div align="center">

<img src="docs/img/pixel-build-inside.jpg" width="640" alt="PIXEL изнутри">

</div>

## Сборка из исходного кода

> **Сборка пока недоступна.** Она заработает после выпуска новой версии idryer-core: в открытой версии библиотеки пока нет частей, которые нужны PIXEL.

Нужны [PlatformIO](https://platformio.org/) и Git. Обе команды `git clone` выполните в одной папке:

```sh
git clone https://github.com/pavluchenkor/idryer-pixel
git clone https://github.com/pavluchenkor/idryer-core docs/idryer-core
cd idryer-pixel
pio run -e hd-wf2-prod -t upload --upload-port <порт>
pio run -e hd-wf2-prod -t uploadfs --upload-port <порт>
```

Для ESP32-S3-DevKitC-1 замените `hd-wf2-prod` на `esp32s3-devkitc-prod`.

→ [Прошивка и первый запуск](https://docs.idryer.org/projects/idryer/pixel/setup/)

## Что лежит в репозитории

| Путь | Что это |
|---|---|
| `CAD/` | Модели корпуса: STL и STEP |
| `docs/` | Документация |
| `src/` | Прошивка |
| `lib/pixelkit/` | PixelKit: графика, шрифты, графики, GIF, переходы |
| `lib/pixel-board/` | Контакты, запуск матрицы, яркость |
| `lib/pixel-fonts/` | Точечные шрифты |

## Статус

Ранняя разработка. Панель работает, но экраны, кнопки и названия могут измениться.

## Лицензия

Код — [GNU GPL v3.0 или новее](LICENSE), [NOTICE](NOTICE). Шрифты — SIL Open Font License 1.1, [подробнее](lib/pixel-fonts/README.md).

Имя iDryer лицензией не покрывается — [TRADEMARKS.md](https://github.com/pavluchenkor/idryer-core/blob/main/TRADEMARKS.md).

## Благодарности

Проект вдохновлён прошивкой [BUSY Bar](https://github.com/busy-app/busybar-firmware) от Flipper, её точечные шрифты используются в PIXEL. Спасибо команде за открытый код. Шрифты основаны на [Ark PIXEL Font](https://ark-pixel-font.takwolf.com/) автора TakWolf.

## Помощь и участие

[Форум](https://forum.idryer.org) · [Telegram](https://t.me/iDryer) · [Discord](https://discord.gg/jGce5eeHHz) · [YouTube](https://www.youtube.com/@iDryerProject)

Собрали свой PIXEL, доработали корпус или нашли ошибку — заводите issue или присылайте pull request.
