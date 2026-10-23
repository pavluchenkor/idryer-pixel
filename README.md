# iDryer Pixel

LED matrix information panel for the [iDryer](https://docs.idryer.org/en) ecosystem.

**[Русская версия](README.ru.md)**

## What it is

iDryer Pixel shows the state of the devices bound to an iDryer account:
filament dryers, storage units and chamber heaters. The display is a
128×32 RGB LED matrix made of two HUB75 64×32 panels. The controller is an
ESP32-S3.

Wi-Fi setup, binding to the account, MQTT and local access are provided by
[idryer-core](https://github.com/pavluchenkor/idryer-core), the same
library the other iDryer devices use.

## Status

Early development.

| Part | State |
| --- | --- |
| Wi-Fi setup, binding, MQTT over TLS | Works |
| Connection status screen | Works |
| PixelKit drawing library | Works |
| Device screens with live data | In progress |
| Build for Huidu HD-WF2 | Compiles, not verified on hardware |

## Hardware

| Component | Qty | Note |
| --- | --- | --- |
| Controller | 1 | Huidu HD-WF2 or ESP32-S3-DevKitC-1, 8 MB flash |
| HUB75 panel 64×32, P4, 1/16 scan | 2 | Chained horizontally |
| 5 V power supply | 1 | Current depends on brightness; sellers quote up to 4 A per panel at full white |

Both controllers run the same firmware. They differ in pin assignment
and in how the panel is connected.

## Wiring

**Power the panels, the controller and the amplifier from 5 V only.
Never connect or disconnect the panels or the amplifier while power is
applied.**

The MAX98357A amplifier with a speaker is optional: without it the panel
works the same, only without sound. The amplifier is powered from the
same 5 V supply; the grounds of the amplifier, the controller and the
power supply are connected.

### ESP32-S3-DevKitC-1

#### Panels

The panel is connected directly to the board with jumper wires. All
signals are on header J1.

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

HUB75 pin numbering runs in a zigzag: pin 1 and pin 2 are in the same
column, pin 3 is next to pin 1. The two GND pins are in the same row.

1. Connect the wires to the **input** connector of the first panel.
2. Connect the output of the first panel to the input of the second panel
   with the ribbon cable.
3. Power both panels from a separate 5 V supply. Do not power the panels
   from the USB port of the board.
4. Connect the ground of the power supply to a GND pin of the board.
5. Connect the board to the computer through the port marked **UART**.

Keep the signal wires shorter than 20 cm. The panel clock is 16 MHz in
this variant; at 20 MHz the image is corrupted on unbuffered wires.

#### Sound amplifier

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

1. Connect connector **75EX1** of the controller to the input of the
   first panel with the ribbon cable.
2. Connect the output of the first panel to the input of the second panel.
3. Connect 5 V to the power terminal of the controller and to both panels.
4. Connect the controller to the computer through its USB port.

The panel runs on 75EX1 only: the two HUB75 connectors cannot work at the
same time, so connector 75EX2 is free.

#### Sound amplifier

The amplifier is connected to the free **75EX2** connector with
female–female Dupont jumpers. Pin 1 of the connector is the square pad
next to the ▶ mark. Pins 1–3 are used.

| MAX98357A | 75EX2 pin | HUB75 signal | GPIO |
| --- | --- | --- | --- |
| BCLK | 1 | R1 | 4 |
| LRC | 2 | G1 | 8 |
| DIN | 3 | B1 | 12 |
| GND | GND power terminal of the controller | — | — |
| Vin | 5V power terminal of the controller | — | — |
| GAIN, SD | not connected | — | — |

Connector 75EX2 has no 5 V pin. The Vin and GND wires of the amplifier go
into the 5V and GND terminals together with the power supply wires.

The 75EX2 lines go from the ESP32-S3 through a buffer on the board.
Whether this buffer is always enabled has not been verified on hardware.

![MAX98357A wiring to Huidu HD-WF2](dev-docs/sound/max98357a-hd-wf2-wiring.png)

#### Button S1

Button S1 on the board is connected to GPIO 17. The firmware does not use
it yet.

## Build and flash

[PlatformIO](https://platformio.org/) is required.

`lib/idryer-core` is a symbolic link to a local copy of
[idryer-core](https://github.com/pavluchenkor/idryer-core). Clone that
repository and point the link to it before the first build.

```sh
pio run -e esp32s3-devkitc-prod -t upload
pio run -e hd-wf2-prod -t upload
```

The first build of each environment takes several minutes: the ESP-IDF
libraries are rebuilt with the settings from `platformio.ini`.

After flashing, the screen shows what the device is waiting for:

| Screen | Action |
| --- | --- |
| `WI-FI SETUP` | Send the network credentials from the iDryer app |
| `NOT LINKED` | Add the device in the iDryer app |
| `CONNECTING` | Wait; the device is connecting to the portal |
| `ONLINE` | The device is bound and connected |

Only 2.4 GHz networks are supported.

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

The iDryer name is not covered by the license — see
[TRADEMARKS.md](https://github.com/pavluchenkor/idryer-core/blob/main/TRADEMARKS.md).

## Acknowledgements

The project is inspired by the
[BUSY Bar](https://github.com/busy-app/busybar-firmware) firmware by Flipper.
iDryer Pixel uses its pixel fonts. Thanks to the team for the open firmware.

The fonts are based on [Ark Pixel Font](https://ark-pixel-font.takwolf.com/)
by TakWolf.

## Help

- [Documentation](https://docs.idryer.org/en)
- [Telegram](https://t.me/iDryer)
- [Discord](https://discord.gg/jGce5eeHHz)
