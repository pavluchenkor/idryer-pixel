# Отладочная прошивка по воздуху

Как собрать прошивку Pixel из любой ветки и отправить её на одно конкретное устройство через портал. Общая инструкция для всех продуктов — `iDryerPortal/flasher-portal/HOWTO_TEST_FIRMWARE.md`.

!!! warning
    Отладочные сборки отправляйте только на свои устройства, по одному. На парк они не раскатываются: портал это запрещает.

## Как это устроено

```
сборка с IDRYER_FLASHER_DEBUG=1
  → flasher-portal/firmware/idryer-pixel/debug/<плата>/v<версия>-debug.<время>/   (extra_scripts/post_build.py)
  → sync-flasher: папка уходит на сервер
  → портал заводит сборку idryer_pixel с пометкой Debug (раз в 5 минут или кнопкой Sync)
  → admin/firmware/debug: устройство → сборка → отправка
```

Портал сопоставляет сборку с устройствами по имени продукта. Таблица «продукт → тип устройства» генерируется из `firmware_products` в `mqtt_contract.yaml`: у профиля `pixel` это `idryer_pixel`. Прошивка передаёт то же имя в `OtaReceiver` (`iDryer::FIRMWARE_PRODUCT_IDRYER_PIXEL`).

## 1. Собрать

`IDRYER_FLASHER_PORTAL_PATH` должен указывать на папку `iDryerPortal/flasher-portal` (задаётся в `~/.zshrc`).

```bash
cd ~/Projects/iDryerProject/idryer-pixel
IDRYER_FLASHER_DEBUG=1 pio run -e esp32s3-devkitc-prod
```

Для Huidu HD-WF2 — окружение `hd-wf2-prod`. В конце вывода сборки:

```
[FLASHER] debug: …/flasher-portal/firmware/idryer-pixel/debug/esp32s3-devkitc/v0.1.0-debug.202610241157
```

Суффикс `-debug.<время>` попадает и в прошивку (`VERSION_SUFFIX` в `src/version.h`): после обновления устройство сообщает порталу ту же версию, что у сборки, и портал закрывает обновление.

Строки `[FLASHER]` нет — прошивка взялась из кэша. Удалите готовый файл и соберите снова:

```bash
rm -f .pio/build/esp32s3-devkitc-prod/firmware.{elf,bin}
IDRYER_FLASHER_DEBUG=1 pio run -e esp32s3-devkitc-prod
```

## 2. Выложить на сервер

```bash
sync-flasher
```

## 3. Обновить каталог портала

Портал → `admin/firmware` → «Sync with flasher-portal». Сборка появится в группе `idryer_pixel` с пометкой Debug.

## 4. Отправить на устройство

Портал → `admin/firmware/debug`:

1. Выберите владельца.
2. Выберите устройство PIXEL. Оно должно быть online.
3. Выберите сборку `v<версия>-debug.<время>`.
4. Отправьте.

## 5. Проверить

- На панели — «UPDATE / DO NOT POWER OFF». Лента и анимации на время обновления остановлены.
- Обновление около 55 секунд, затем перезагрузка и подключение к порталу.
- Журнал платы: `OTA: Session started`, `OTA: Session COMPLETE — sha verified`.

Если панель ответила «занята» (`rejected_busy`), в прошивке не задана политика `.otaInterrupt = iDryer::OTA_INTERRUPT_PIXEL` в `Config`.

## Релиз

`IDRYER_FLASHER_RELEASE=1` кладёт сборку в `firmware/idryer-pixel/prod/<плата>/v<версия>/`. Условия: ветка `main`, на HEAD тег `v<версия>`, нет незакоммиченных изменений, `idryer-core` на чистом `main`. Версия — `VERSION_MAJOR`, `VERSION_MINOR`, `VERSION_PATCH` в `src/version.h`, как у остальных продуктов. Раскатка на устройства — кампанией на странице `admin/firmware/rollout`.

Веб-установщик (`install.idryer.org`, манифест и `versions.json`) скрипт не трогает: Pixel в нём нет.

## Уборка

Удалить сборку из каталога: `DELETE /api/admin/firmware/builds/<buildId>`. Удалить папку на сервере — см. «Уборка» в `HOWTO_TEST_FIRMWARE.md`.
