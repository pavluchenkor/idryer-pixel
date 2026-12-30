# Источники данных

Источник — это то, откуда панель берёт цифры и надписи. Источник добавляется один раз и доступен на всех ваших PIXEL.

## Типы источников

| Тип источника | Что показывает | Как часто обновляется |
|---|---|---|
| **Klipper (Moonraker HTTP)**, **FlashForge (HTTP)**, **PrusaLink (HTTP)** | состояние принтера, прогресс, температуры | панель опрашивает принтер сама |
| **YouTube** | подписчиков канала или зрителей трансляции | раз в час; со своим ключом — чаще |
| **Discord** | участников в сети или всего | в сети — раз в минуту, всего — раз в 15 минут |
| **JSON по ссылке** | одно значение с сайта | раз в минуту |
| **Своё значение** | число или текст от вашего скрипта | когда присылаете, не чаще раза в 5 секунд |

YouTube, Discord, JSON и своих значений вместе можно добавить не больше трёх. Принтеры в это число не входят.

## Добавить источник

1. Откройте панель, затем раздел **«Источники»**.
2. Нажмите **«Новый источник»**.
3. Выберите тип источника.
4. Введите **название** (до 20 символов), заполните остальные поля и сохраните.

Затем добавьте источник в ленту или выберите его в ячейке своего экрана.

На портале:

![Раздел Data sources](../img/pixel-ui-sources.png)

В приложении:

![Раздел Sources в приложении](../img/pixel-app-sources.png){ width="320" }

На портале:

![Новый источник, выбор типа](../img/pixel-ui-source-new.png)

В приложении:

![Выбор типа источника в приложении](../img/pixel-app-source-new.png){ width="320" }

!!! note "Примечание"
    Значение на панели — латинские буквы, цифры и знаки, не длиннее 24 символов. Название пишите латиницей: кириллицы в шрифтах панели нет.

## Принтер

Принтер опрашивает не портал, а ваш PIXEL. Поэтому панель и принтер должны быть в одной локальной сети.

!!! note "Примечание"
    Если к принтеру уже подключено беспроводное устройство iDryer (сушилка, iHeater, хранилище), не добавляйте его здесь. Данные принтера передаёт само устройство.

| Тип источника | Порт по умолчанию | Что указать для входа |
|---|---|---|
| Klipper (Moonraker HTTP) | 7125 | **API key** — в домашней сети обычно не нужен, оставьте пустым |
| FlashForge (HTTP) | 8898 | **Серийный номер** и **Check code** |
| PrusaLink (HTTP) | 80 | **Пользователь** и **Пароль** |
| Bambu Lab | указывать не нужно | **Серийный номер** и **Код доступа LAN** |

FlashForge и PrusaLink проверены на эмуляторах, на настоящих принтерах пока не проверены.

Опрос принтеров Bambu Lab проверен с имитацией принтеров, с настоящим принтером пока не проверен. Как проверить свой принтер — [Проверка принтера Bambu Lab](bambu-check.md).

### Макрос для Klipper

Макрос `iDryerDataSource` отдаёт температуру, прогресс и оставшееся время. Его один раз добавляют в настройки принтера.

1. Дождитесь окончания печати.
2. В Fluidd или Mainsail создайте рядом с `printer.cfg` файл `iDryerDataSource.cfg` и вставьте в него текст ниже.
3. Если у принтера есть датчик температуры камеры, впишите его имя в строку `CHAMBER_SENSOR`. Имя берётся из `printer.cfg`: например, для раздела `[temperature_sensor cavity]` это `temperature_sensor cavity`. Если датчика нет, ничего не меняйте.
4. Добавьте в `printer.cfg` строку:

    ```ini
    [include iDryerDataSource.cfg]
    ```

5. Проверьте, что в настройках есть раздел `[display_status]`. Обычно он уже есть в файле `fluidd.cfg` или `mainsail.cfg`. Если его нет нигде, добавьте строку `[display_status]` в `printer.cfg`.
6. Сохраните и перезапустите Klipper.

??? example "Файл iDryerDataSource.cfg"

    ```ini
    # iDryer data source: printer state in one object for iDryer devices (Pixel panel, iHeater).
    #
    # Devices read it with a single request:
    #   GET /printer/objects/query?gcode_macro%20iDryerDataSource&webhooks=state,state_message&print_stats=state,message,filename
    #
    # The macro holds numbers only. Print state, print error text and file name
    # come from the standard "print_stats" object in the same request.
    #
    # Klipper errors are not reported here: macros do not run while Klipper is in
    # error or shutdown. Devices read them from the standard "webhooks" object.
    #
    # "updated" grows by one on every refresh (every 5 s). If it stops changing,
    # the values are stale.
    #
    # Setup: add [include iDryerDataSource.cfg] to printer.cfg. If the printer has a chamber
    # sensor, put its name in the CHAMBER_SENSOR line below.

    [gcode_macro iDryerDataSource]
    variable_v: 1
    variable_progress: 0
    variable_eta: -1
    variable_nozzle: 0
    variable_nozzle_target: 0
    variable_bed: 0
    variable_bed_target: 0
    variable_chamber: -1
    variable_updated: 0
    gcode:

    [delayed_gcode iDryerDataSourceUpdate]
    initial_duration: 2
    gcode:
      {% set CHAMBER_SENSOR = "temperature_sensor cavity" %}
      {% set ps = printer.print_stats %}
      {% set exn = printer.toolhead.extruder %}
      {% set ex = printer[exn] if exn and exn in printer else {"temperature": 0, "target": 0} %}
      {% set p = printer.display_status.progress %}
      {% set eta = (ps.print_duration / p - ps.print_duration)|int if ps.state == "printing" and p > 0.01 else -1 %}
      {% set bed = printer.heater_bed if "heater_bed" in printer else {"temperature": 0, "target": 0} %}
      {% set chamber = printer[CHAMBER_SENSOR].temperature|round(1) if CHAMBER_SENSOR in printer else -1 %}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=progress VALUE={(p * 100)|int}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=eta VALUE={eta}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=nozzle VALUE={ex.temperature|round(1)}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=nozzle_target VALUE={ex.target|round(1)}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=bed VALUE={bed.temperature|round(1)}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=bed_target VALUE={bed.target|round(1)}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=chamber VALUE={chamber}
      SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=updated VALUE={printer["gcode_macro iDryerDataSource"].updated + 1}
      UPDATE_DELAYED_GCODE ID=iDryerDataSourceUpdate DURATION=5
    ```

### Добавить принтер

1. Нажмите **«Новый источник»** и выберите тип принтера.
2. В поле **«Через какой Pixel опрашивать»** выберите панель. Она должна быть на связи.
3. Введите **название** и **адрес** принтера, при необходимости **порт**.
4. Заполните поля для входа.
5. Сохраните.

Что ещё важно:

- К одному PIXEL можно подключить до 10 принтеров.
- Ключ или пароль хранится только в этой панели. Другие ваши панели получают от неё готовые данные.
- Изменить настройки принтера можно, только пока эта панель на связи.
- Если вы сменили адрес, введите ключ или пароль заново.

Панель выбирает экран принтера по его состоянию:

| Состояние | Что показывает |
|---|---|
| печать, пауза | прогресс, оставшееся время, температуры сопла и стола |
| ожидание | температуры сопла и стола |
| печать закончена | время печати и имя файла |
| ошибка | текст ошибки бегущей строкой |
| нет связи | значок принтера и надпись **OFFLINE** |

![Принтер печатает](../img/pixel-screen-printer-printing.png)

![Принтер ждёт](../img/pixel-screen-printer-idle.png)

![Печать закончена](../img/pixel-screen-printer-done.png)

![Ошибка принтера](../img/pixel-screen-printer-fault.png)

![Нет связи с принтером](../img/pixel-screen-printer-offline.png)

## YouTube

1. Выберите тип **YouTube**.
2. В поле **«Что показывать»** выберите **«Подписчики канала»** или **«Зрители трансляции»**.
3. Укажите **канал** (имя с @ или ID, который начинается с `UC`) или ссылку на **трансляцию**.
4. Если нужно, вставьте свой ключ в поле **«Свой ключ YouTube Data API v3 — необязательно»**.
5. Сохраните.

| | Без своего ключа | Со своим ключом |
|---|---|---|
| Подписчики | раз в час | раз в 5 минут |
| Зрители трансляции | раз в час | раз в минуту |

Зрители есть только во время эфира. Как получить ключ — [Ключ YouTube](youtube-api-key.md).

## Discord

1. Выберите тип **Discord**.
2. В поле **«Что показывать»** выберите **«В сети»** или **«Всего участников»**.
3. Вставьте **ссылку-приглашение** на сервер. Подойдёт любое действующее приглашение, лучше бессрочное.
4. Сохраните.

## JSON по ссылке

Портал раз в минуту открывает ссылку и берёт из ответа одно значение.

1. Выберите тип **«JSON по ссылке»**.
2. Вставьте **ссылку**.
3. Укажите **путь к значению**.
4. Сохраните.

Требования к ссылке:

- только `https`, без нестандартного порта, логина и пароля в ссылке;
- длина до 500 символов;
- имя домена, не IP-адрес;
- без перенаправлений;
- ответ — JSON до 64 КБ не дольше чем за 5 секунд.

Путь — это ключи через точку. Номер элемента списка пишется числом. Если путь пустой, берётся весь ответ. В пути допустимы латинские буквы, цифры, `_`, `-` и точка, всего до 64 символов.

```json
{"printer": {"temp": 23.47, "jobs": [{"name": "Benchy"}]}}
```

| Путь | Что покажет панель |
|---|---|
| `printer.temp` | `23.5` |
| `printer.jobs.0.name` | `Benchy` |

## Своё значение

Значение присылает ваш скрипт или сервис.

1. Выберите тип **«Своё значение»**, введите название и сохраните источник.
2. На карточке источника нажмите **«Скопировать»**: там готовая команда с адресом и токеном.
3. Запускайте эту команду из своего скрипта с нужным значением.

```sh
curl -X POST https://portal.idryer.org/api/pixel/sources/<id>/push \
  -H "X-Source-Token: <токен>" \
  -H "Content-Type: application/json" \
  -d '{"value": 42}'
```

!!! warning "Токен — это секрет"
    Токен хранится на портале, в вашем аккаунте. Не публикуйте его. Если адрес попал к посторонним, нажмите **«Новый токен»**. Старый перестанет работать, и скрипт нужно будет настроить заново.

## Удалить источник

Нажмите значок удаления на карточке источника и подтвердите. Экран с этим источником останется в ленте, но место источника на нём будет пустым. Уберите такой экран из ленты сами.
