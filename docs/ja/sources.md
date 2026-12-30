# Data sources

A source is where the panel takes its numbers and texts from. You add a source once, and it is available on all your Pixels.

## Source types

| Source type | What it shows | How often it updates |
|---|---|---|
| **Klipper (Moonraker HTTP)**, **FlashForge (HTTP)**, **PrusaLink (HTTP)** | printer state, progress, temperatures | the panel polls the printer itself |
| **YouTube** | channel subscribers or stream viewers | once an hour; more often with your own key |
| **Discord** | members online or in total | online: once a minute; total: every 15 minutes |
| **JSON by link** | one value from a website | once a minute |
| **Own value** | a number or text from your script | when you send it, at most once every 5 seconds |

You can add no more than three YouTube, Discord, JSON and own-value sources in total. Printers do not count.

## Adding a source

1. Open the panel, then the **Sources** section.
2. Press **New source**.
3. Choose the source type.
4. Enter a **name** (up to 20 characters), fill in the other fields and save.

Then add the source to the feed or choose it in a cell of your own screen.

On the portal:

![Data sources section](../img/pixel-ui-sources.png)

In the app:

![Sources section in the app](../img/pixel-app-sources.png){ width="320" }

On the portal:

![New source, choosing the type](../img/pixel-ui-source-new.png)

In the app:

![Choosing the source type in the app](../img/pixel-app-source-new.png){ width="320" }

!!! note
    A value on the panel can have Latin letters, digits and signs, up to 24 characters. Write the name in Latin letters: the panel's fonts have no Cyrillic.

## Printer

The printer is polled by your PIXEL, not by the portal. So the panel and the printer must be on the same local network.

!!! note
    If a wireless iDryer device (a dryer, iHeater or storage unit) is already connected to the printer, do not add the printer here. That device passes on the printer's data itself.

| Source type | Default port | What to enter for access |
|---|---|---|
| Klipper (Moonraker HTTP) | 7125 | **API key**: usually not needed on a home network, leave it empty |
| FlashForge (HTTP) | 8898 | **Serial number** and **Check code** |
| PrusaLink (HTTP) | 80 | **User** and **Password** |
| Bambu Lab | not needed | **Serial number** and **LAN access code** |

FlashForge and PrusaLink have been tested with emulators, but not yet with real printers.

Polling of Bambu Lab printers has been tested with simulated printers, and not yet with a real printer. To check your printer, see [Check a Bambu Lab printer](bambu-check.md).

### Macro for Klipper

The `iDryerDataSource` macro gives the temperature, progress and time left. You add it to the printer's configuration once.

1. Wait until the print is finished.
2. In Fluidd or Mainsail, create the file `iDryerDataSource.cfg` next to `printer.cfg` and paste the text below into it.
3. If the printer has a chamber temperature sensor, write its name in the `CHAMBER_SENSOR` line. Take the name from `printer.cfg`: for the section `[temperature_sensor cavity]`, for example, it is `temperature_sensor cavity`. If there is no sensor, change nothing.
4. Add this line to `printer.cfg`:

    ```ini
    [include iDryerDataSource.cfg]
    ```

5. Check that the configuration has a `[display_status]` section. It is usually already in `fluidd.cfg` or `mainsail.cfg`. If it is nowhere to be found, add the line `[display_status]` to `printer.cfg`.
6. Save and restart Klipper.

??? example "The iDryerDataSource.cfg file"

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

### Adding a printer

1. Press **New source** and choose the printer type.
2. In the **Which Pixel polls it** field, choose a panel. It must be online.
3. Enter the **name**, the printer's address (**Host**) and, if needed, the **port**.
4. Fill in the access fields.
5. Save.

Also worth knowing:

- One PIXEL can connect to up to 10 printers.
- The key or password is stored only in this panel. Your other panels get ready data from it.
- You can change the printer's settings only while this panel is online.
- If you change the address, enter the key or password again.

The panel picks the printer's screen by its state:

| State | What it shows |
|---|---|
| printing, paused | progress, time left, nozzle and bed temperatures |
| idle | nozzle and bed temperatures |
| print finished | print time and file name |
| error | the error text as a scrolling line |
| no connection | a printer icon and the text **OFFLINE** |

![The printer is printing](../img/pixel-screen-printer-printing.png)

![The printer is idle](../img/pixel-screen-printer-idle.png)

![Print finished](../img/pixel-screen-printer-done.png)

![Printer error](../img/pixel-screen-printer-fault.png)

![No connection to the printer](../img/pixel-screen-printer-offline.png)

## YouTube

1. Choose the **YouTube** type.
2. In the **What to show** field, choose **Channel subscribers** or **Stream viewers**.
3. Enter the **channel** (a name with @ or an ID that starts with `UC`) or a link to the **stream**.
4. If you want, paste your own key into the field **Your own YouTube Data API v3 key — optional**.
5. Save.

| | Without your own key | With your own key |
|---|---|---|
| Subscribers | once an hour | every 5 minutes |
| Stream viewers | once an hour | once a minute |

There are viewers only while you are live. How to get a key: [YouTube key](youtube-api-key.md).

## Discord

1. Choose the **Discord** type.
2. In the **What to show** field, choose **Online** or **All members**.
3. Paste an **invite link** to the server. Any valid invite works, but one that never expires is better.
4. Save.

## JSON by link

Once a minute the portal opens the link and takes one value from the response.

1. Choose the **JSON by link** type.
2. Paste the **link**.
3. Enter the **path to the value**.
4. Save.

Requirements for the link:

- `https` only, with no non-standard port, login or password in the link;
- up to 500 characters long;
- a domain name, not an IP address;
- no redirects;
- the response is JSON of up to 64 KB, received within 5 seconds.

The path is keys separated by dots. The position of a list item is written as a number. If the path is empty, the whole response is used. The path can have Latin letters, digits, `_`, `-` and dots, up to 64 characters in total.

```json
{"printer": {"temp": 23.47, "jobs": [{"name": "Benchy"}]}}
```

| Path | What the panel shows |
|---|---|
| `printer.temp` | `23.5` |
| `printer.jobs.0.name` | `Benchy` |

## Own value

The value is sent by your script or service.

1. Choose the **Own value** type, enter a name and save the source.
2. On the source card, press **Copy**: you get a ready command with the address and the token.
3. Run this command from your script with the value you need.

```sh
curl -X POST https://portal.idryer.org/api/pixel/sources/<id>/push \
  -H "X-Source-Token: <token>" \
  -H "Content-Type: application/json" \
  -d '{"value": 42}'
```

!!! warning "The token is a secret"
    The token is stored on the portal, in your account. Do not publish it. If someone else gets the address, press **New token**. The old one stops working, and you will need to set up your script again.

## Deleting a source

Press the delete icon on the source card and confirm. A screen with this source stays in the feed, but the source's place on it will be empty. Remove such a screen from the feed yourself.
