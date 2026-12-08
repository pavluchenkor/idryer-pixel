# iDryer Pixel

LED matrix information panel for the [iDryer](https://docs.idryer.org/en) ecosystem.

**[Русская версия](README.ru.md)**

![iDryer Pixel panel](docs/img/pixel-status-online.png)

## What it is

iDryer Pixel shows the state of the devices bound to an iDryer account: filament dryers, storage units and chamber heaters. It also shows data from external services (YouTube, Discord, JSON by link, own value) and animations. The display is a 128×32 RGB LED matrix made of two HUB75 64×32 panels. The controller is an ESP32-S3.

What to show and in which order is configured on the portal [portal.idryer.org](https://portal.idryer.org/). The panel receives ready screens and renders them.

[Project documentation](https://docs.idryer.org/en)

Wi-Fi setup, binding to the account, MQTT and local access are provided by [idryer-core](https://github.com/pavluchenkor/idryer-core), the same library the other iDryer devices use.

## Status

Early development.

| Part | State |
| --- | --- |
| Wi-Fi setup, binding, MQTT over TLS | Works |
| Connection status screen | Works |
| PixelKit drawing library | Works |
| Device screens with live data | In progress |
| Sound through MAX98357A | Works on ESP32-S3-DevKitC-1 |
| Build for Huidu HD-WF2 | Compiles, not verified on hardware |

## Hardware

| Component | Qty | Note |
| --- | --- | --- |
| Controller | 1 | Huidu HD-WF2 or ESP32-S3-DevKitC-1, 8 MB flash |
| HUB75 panel 64×32, P4, 1/16 scan | 2 | Chained horizontally |
| 5 V power supply | 1 | MEAN WELL LRS-35-5 or LRS-50-5; shared by the panels, the controller and the amplifier |
| MAX98357A amplifier | 1 | I2S, 5 V supply |
| Speaker | 1 | 4–8 Ω |

Both controllers run the same firmware. They differ in pin assignment and in how the panel is connected.

## Wiring

**Power the panels, the controller and the amplifier from 5 V only. Never connect or disconnect the panels or the amplifier while power is applied.**

The amplifier is powered from the same 5 V supply; the grounds of the amplifier, the controller and the power supply are connected.

### Power supply

Requirements:

- output voltage: 5 V;
- current with a margin for both panels: sellers quote up to 4 A per panel at full white;
- the power supply ground is connected to a GND pin of the controller.

After connecting, set the supply rating in the menu: **DISPLAY → PSU POWER**. The panel limits brightness so as not to exceed it.

### ESP32-S3-DevKitC-1

#### Panels

The panel is connected directly to the board with jumper wires. All signals are on header J1.

| HUB75 signal | HUB75 pin | GPIO |
| --- | --- | --- |
| R1 | 1 | 4 |
| G1 | 2 | 5 |
| B1 | 3 | 6 |
| GND | 4 | GND |
| R2 | 5 | 7 |
| G2 | 6 | 15 |
| B2 | 7 | 16 |
| E | 8 | not connected |
| A | 9 | 17 |
| B | 10 | 18 |
| C | 11 | 8 |
| D | 12 | 9 |
| CLK | 13 | 12 |
| LAT | 14 | 10 |
| OE | 15 | 11 |
| GND | 16 | GND |

HUB75 pin numbering runs in a zigzag: pin 1 and pin 2 are in the same column, pin 3 is next to pin 1. The two GND pins are in the same row.

1. Connect the wires to the **input** connector of the first panel.
2. Connect the output of the first panel to the input of the second panel with the ribbon cable.
3. Power both panels from a separate 5 V supply. Do not power the panels from the USB port of the board.
4. Connect the ground of the power supply to a GND pin of the board.
5. Connect the board to the computer through the port marked **UART**.

Keep the signal wires short and tidy, no longer than 20 cm. The panel clock is 20 MHz. If you cannot make proper wiring and the image breaks up or shows artifacts at 20 MHz, set 16 MHz: change the value of the `-DPIXEL_PANEL_CLOCK` flag to `HZ_16M` in `platformio.ini`. At 16 MHz the matrix library coarsens one least-significant color bit.

#### Sound amplifier

**Keep the wires between the controller and the amplifier as short as possible.** Long wires pick up interference, which distorts the sound.

| MAX98357A | ESP32-S3-DevKitC-1 |
| --- | --- |
| BCLK | GPIO 13 |
| LRC | GPIO 14 |
| DIN | GPIO 21 |
| GND | GND |
| Vin | +5 V of the power supply |
| GAIN, SD | not connected |

Connect a 4–8 Ω speaker to the **+** and **−** pads of the module.

![MAX98357A wiring to ESP32-S3-DevKitC-1](dev-docs/sound/max98357a-devkitc-wiring.png)

### Huidu HD-WF2

**The specified supply range of the controller is 4.2–5.5 V.**

This variant has not been verified on hardware.

#### Panels

1. Connect connector **75EX1** of the controller to the input of the first panel with the ribbon cable.
2. Connect the output of the first panel to the input of the second panel.
3. Connect 5 V to the power terminal of the controller and to both panels.
4. Connect the controller to the computer through its USB port.

The panel runs on 75EX1 only: the two HUB75 connectors cannot work at the same time, so connector 75EX2 is free.

#### Sound amplifier

**Keep the wires between the controller and the amplifier as short as possible.** Long wires pick up interference, which distorts the sound.

The amplifier is connected to the free **75EX2** connector with female–female Dupont jumpers. Pin 1 of the connector is the square pad next to the ▶ mark. Pins 1–3 are used.

| MAX98357A | 75EX2 pin | HUB75 signal | GPIO |
| --- | --- | --- | --- |
| BCLK | 1 | R1 | 4 |
| LRC | 2 | G1 | 8 |
| DIN | 3 | B1 | 12 |
| GND | GND power terminal of the controller | — | — |
| Vin | 5V power terminal of the controller | — | — |
| GAIN, SD | not connected | — | — |

Connector 75EX2 has no 5 V pin. The Vin and GND wires of the amplifier go into the 5V and GND terminals together with the power supply wires.

The 75EX2 lines go from the ESP32-S3 through a buffer on the board. Whether this buffer is always enabled has not been verified on hardware.

![MAX98357A wiring to Huidu HD-WF2](dev-docs/sound/max98357a-hd-wf2-wiring.png)

#### Button S1

Button S1 on the board is connected to GPIO 17. The firmware does not use it yet.

## Build and flash

[PlatformIO](https://platformio.org/) is required.

```sh
pio run -e esp32s3-devkitc-prod -t upload
pio run -e hd-wf2-prod -t upload
```

The first build of each environment takes several minutes: the ESP-IDF libraries are rebuilt with the settings from `platformio.ini`.

`-t upload` writes only the firmware; the LittleFS file partition is not changed.

### File system

The panel sounds are the `data/snd/*.wav` files. The LittleFS image is built from the `data/` folder and written with a separate command:

```sh
pio run -e esp32s3-devkitc-prod -t uploadfs
pio run -e hd-wf2-prod -t uploadfs
```

**`uploadfs` replaces the whole LittleFS partition.** Animations and icons on the panel are erased; the portal sends them again.

Set the port with `--upload-port`, for example `--upload-port /dev/cu.usbserial-210`.

## First start

While the panel is not connected, the screen shows what it is waiting for. Only 2.4 GHz Wi-Fi networks are supported.

| Screen | Action |
| --- | --- |
| `WI-FI SETUP` | Scan the QR code and send the network credentials from the iDryer app |
| `CONNECTING · WI-FI` | Wait; the panel is connecting to the saved network |
| `NOT LINKED` | Add the device in the iDryer app |
| `CONNECTING · PORTAL.IDRYER.ORG` | Wait; the panel is connecting to the portal |
| `ONLINE` | The panel is connected and waiting for the feed |

![WI-FI SETUP screen with a QR code](docs/img/pixel-status-wifi-setup.png)

![NOT LINKED screen](docs/img/pixel-status-not-linked.png)

![ONLINE screen](docs/img/pixel-status-online.png)

After binding, the panel appears in the account on the portal and shows all devices of the account that are online, one after another.

## Feed

The feed is the list of what the panel shows in a loop. It is configured on the panel page on the portal.

- A feed item is a device, an own screen, a data source or an animation.
- Drag cards to change the order; the checkbox temporarily excludes an item, the bin removes it.
- **Sets** are saved feeds, for example "Work" and "Stream". The panel shows the set marked with ●.
- The **+** card at the end of the feed adds items: own screens and sources (**My screens**), account devices (**My devices**), screens of other users (**Gallery**).

![Feed on the panel page](docs/img/pixel-ui-01-feed.png)

![Add items dialog](docs/img/pixel-ui-04-add-mine.png)

## Screens

A device has a set of screens shown one after another. Until the set is changed, the panel shows built-in screens chosen by the device data (temperature, humidity, weight). Device screens are shared by all panels and sets.

Click a card in the feed to open the editor:

- screen list: order, show checkbox, **+** adds a screen, **Reset to default screens** restores the built-in ones;
- screen settings: name, number of grid rows, background, effect;
- cells on a 4-column × 2–4-row grid: element (value, text, indicator, animation), what to show, icon, font, caption, alignment, background and colour.

Changes reach the panel right after saving.

![Screen editor](docs/img/pixel-ui-08-editor.png)

![Cell settings](docs/img/pixel-ui-10-cell.png)

An **own screen** is not tied to one device: it combines data of several devices, sources and an animation. The **From** field of a cell sets where the value comes from. An own screen is shared: an edit is visible in every set that contains it.

![From field of an own screen cell](docs/img/pixel-ui-11-from.png)

## Gallery

The [Pixel gallery](https://portal.idryer.org/pixel/gallery) contains screens, animations and icons published by users. The fork button creates your copy, **Upload GIF** uploads your own animation.

![Pixel gallery](docs/img/pixel-ui-13-gallery.png)

## Data sources

A source is an external value for the feed. It is configured on the [Data sources](https://portal.idryer.org/pixel/sources) page.

| Type | Shows | Update |
| --- | --- | --- |
| YouTube | channel subscribers or stream viewers | once an hour; more often with your own key, see [YouTube key](docs/ru/youtube-api-key.md) (in Russian) |
| Discord | members online or in total | once a minute / every 15 minutes |
| JSON by link | a field of an https response | once a minute |
| Own value | a value sent by your script or service | as sent, at most once every 5 s |

**JSON by link.** Once a minute the portal sends `GET` to an `https` address and takes one field of the response by path: keys separated by dots, array elements by number. For the response `{"printer": {"temp": 23.47, "jobs": [{"name": "Benchy"}]}}` the path `printer.temp` gives `23.5`, the path `printer.jobs.0.name` gives `Benchy`. The value is a number, a string or `true`/`false`; the response is up to 64 KB.

**Own value.** The value is sent with a request:

```sh
curl -X POST https://portal.idryer.org/api/pixel/sources/<id>/push \
  -H "X-Source-Token: <token>" \
  -H "Content-Type: application/json" \
  -d '{"value": 42}'
```

The source card shows the ready command with the address and the token. At most once every 5 s.

The value on the panel is printable ASCII, up to 24 characters. Source names are shown in Latin letters: the panel fonts have no Cyrillic.

![Data sources](docs/img/pixel-ui-14-sources.png)

## Card controls

On the panel card on the dashboard and on the device page:

- **Turn on / Turn off** — panel indication;
- **Brightness** — brightness slider, the value is applied at once;
- **Volume** — volume slider, the value is applied at once;
- the identify button in the card header makes the panel play a sound.

![Panel card: brightness and volume](docs/img/pixel-06-card.png)

## Device menu

The **Device menu** block on the panel page.

| Item | Values | Default | What it does |
| --- | --- | --- | --- |
| DISPLAY → DISPLAY ON | on / off | on | whether to show the image |
| DISPLAY → BRIGHTNESS | 0–100 %, step 1 | 40 % | panel brightness |
| DISPLAY → PSU POWER | 5–100 W, step 5 | 20 W | power supply rating; the panel limits brightness so as not to exceed it |
| DISPLAY → SCREEN TIME | 15–120 s, step 5 | 15 s | how long one screen is shown |
| SOUND → VOLUME | 0–100 %, step 1 | 50 % | volume; 0 turns sound off |
| SOUND → VOLUME LIMIT | 10–100 %, step 5 | 80 % | volume limit: VOLUME works within it |

**Set PSU POWER to the real rating of the power supply.** If it is set higher, the controller voltage drops on bright screens: lost connection, restarts.

**VOLUME LIMIT** is for a speaker that distorts at full volume: with a limit of 80 %, volume 100 % is 80 % of full scale.

![Device menu](docs/img/pixel-ui-20-menu.png)

## Sound

| Event | Sound |
| --- | --- |
| New device error (ERROR/CRIT events or FAULT mode) | `error` |
| Device mode changed: drying started or finished, etc. | `info` |
| Panel start, identify button | tone motif with coloured rings |

Sounds are `/snd/<name>.wav` files in the LittleFS partition: mono, 16-bit, PCM. Without a file the tone motif plays. A repeated error on the next feed loops does not sound again.

## Troubleshooting

**The panel loses connection, restarts, or the connection drops on bright screens** — almost always USB power or a weak power supply.

1. Disconnect power.
2. Connect the panels to a 5 V power supply and connect its ground to GND of the controller.
3. Check that **PSU POWER** is set to the real rating of the supply.
4. Check the cross-section of the power wires and that the Wi-Fi network is 2.4 GHz.

More: [Troubleshooting](docs/ru/troubleshooting.md) (in Russian).

## What is in the repository

| Path | Contents |
| --- | --- |
| `src/` | Firmware |
| `lib/pixelkit/` | PixelKit: canvas, plates, text, charts, GIF, transitions |
| `lib/pixel-board/` | Pin assignment, matrix start-up, brightness, gamma |
| `lib/pixel-fonts/` | Pixel fonts in GFX format |
| `lib/idryer-core` | Link to the iDryer core library |
| `idryer_pixel_8mb.csv` | Partition table: two 3 MB firmware slots and a file partition |

## License

Code: [GNU General Public License v3.0 or later](LICENSE), see [NOTICE](NOTICE).

Fonts: SIL Open Font License 1.1, see [`lib/pixel-fonts`](lib/pixel-fonts/README.md).

The iDryer name is not covered by the license — see [TRADEMARKS.md](https://github.com/pavluchenkor/idryer-core/blob/main/TRADEMARKS.md).

## Acknowledgements

The project is inspired by the [BUSY Bar](https://github.com/busy-app/busybar-firmware) firmware by Flipper. iDryer Pixel uses its pixel fonts. Thanks to the team for the open firmware.

The fonts are based on [Ark Pixel Font](https://ark-pixel-font.takwolf.com/) by TakWolf.

## Help

- [Documentation](https://docs.idryer.org/en)
- [Telegram](https://t.me/iDryer)
- [Discord](https://discord.gg/jGce5eeHHz)
