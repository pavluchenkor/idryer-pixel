<div align="center">

# iDryer PIXEL

**A big LED display for your 3D printer: print progress, time left and anything else you want to see from across the room. Build it yourself.**

[![Documentation](https://img.shields.io/badge/docs-idryer.org-e7352c)](https://docs.idryer.org/en/projects/idryer/pixel/) [![Telegram](https://img.shields.io/badge/Telegram-iDryer-2ca5e0)](https://t.me/iDryer) [![Discord](https://img.shields.io/badge/Discord-join-5865f2)](https://discord.gg/jGce5eeHHz) [![License](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](LICENSE)

**[Русская версия](README.ru.md)**

<img src="docs/img/pixel-hero-printer.jpg" width="820" alt="iDryer PIXEL and sample screens">

</div>

## What it is

A 128×32 LED panel about half a metre wide. Connect one 3D printer or several at once: the progress bar, percentage, time left and temperatures are always in view, with no Klipper tab open and no phone in your hand. When a print finishes or a printer stops with an error, the panel plays a sound.

Works with **Klipper (Moonraker)**, **FlashForge** and **PrusaLink**, up to 10 printers per panel.

<div align="center">

<img src="docs/img/pixel-photo-shelf.jpg" width="820" alt="A finished PIXEL on a shelf: drying, humidity chart, printer">

</div>

## Your printers at a glance

Printer screens are built in and work right away: printing, done, idle, error. One printer can fill the whole screen, or several can share it.

<div align="center">

<img src="docs/img/pixel-screen-printer-printing.png" width="400" alt="Printing"> <img src="docs/img/pixel-screen-printer-done.png" width="400" alt="Print finished">

<img src="docs/img/pixel-screen-printer-fault.png" width="400" alt="Printer error"> <img src="docs/img/pixel-screen-own-printers.png" width="400" alt="Four printers on one screen">

</div>

## One panel, many jobs

- **Home workshop.** See how much is left without walking up to the printer.
- **Small print studio.** Several printers on one screen: what is running and when each one is done.
- **Front desk.** Order numbers that are ready and orders still printing, your logo, opening hours.
- **Streamers and YouTubers.** Live viewers and subscribers on one side, your own picture or animation on the other. Discord members online too.
- **Anything with a number.** Weather, exchange rates, website orders, server load. Take it from a link or send it from your own script.
- **Just for looks.** Your own GIFs: a logo, pixel art, a greeting.

<div align="center">

<img src="docs/img/pixel-screen-own-orders.png" width="400" alt="Own screen: orders"> <img src="docs/img/pixel-screen-own-game.png" width="400" alt="Own screen: stream with your art">

<img src="docs/img/pixel-screen-own-sign.png" width="400" alt="Own screen: logo and opening hours"> <img src="docs/img/pixel-screen-own-markets.png" width="400" alt="Own screen: rates and weather">

</div>

## Your own screens

No programming needed. On the portal or in the app, split the panel into cells, put a printer, a number, text or a picture in each one, and save.

<div align="center">

<img src="docs/img/pixel-ui-editor.png" width="560" alt="Screen editor on the portal">

</div>

You can share screens, icons and animations: the public gallery holds other users' work.

→ [Feed and screens](https://docs.idryer.org/en/projects/idryer/pixel/feed/) · [Data sources](https://docs.idryer.org/en/projects/idryer/pixel/sources/)

## Part of a bigger project

PIXEL is part of iDryer, an open project for people who 3D print. If you build other iDryer devices, such as a filament dryer, spool storage or a chamber heater, the panel picks them up too: temperature, humidity, time left, charts. Their screens are built in as well. You don't need any of them to use PIXEL.

<div align="center">

<img src="docs/img/pixel-screen-dryer-main.png" width="400" alt="Filament dryer"> <img src="docs/img/pixel-screen-dryer-temp-chart.png" width="400" alt="Temperature chart">

</div>

## Specifications

| Parameter | Value |
|---|---|
| Display | 128×32 pixels: two HUB75 P4 panels, 64×32 each |
| Image size | 512×128 mm |
| Controller | Huidu HD-WF2 or ESP32-S3-DevKitC-1 |
| Power | 5 V, 7 A or more |
| Sound | MAX98357A and a 3 W speaker |
| Connection | Wi-Fi 2.4 GHz |
| Setup | iDryer app, portal [portal.idryer.org](https://portal.idryer.org/) |
| Feed | up to 24 items, up to 8 saved sets |
| Printers | up to 10 per panel |

## What you need (BOM)

You need one controller: option 1 or option 2.

| Component | Qty | Requirements | Amazon | AliExpress |
|---|---|---|---|---|
| **Display and controller** | | | | |
| P4 LED panel | 2 | HUB75, 64×32, 4 mm pitch, SMD, indoor, 1/16 scan, 256×128 mm | [P4 256×128](https://www.amazon.com/dp/B0HDTTDBN3) | [listing](https://aliexpress.com/item/1005003258367975.html) |
| Controller, option 1 | 1 | Huidu HD-WF2 | [HD-WF2](https://www.amazon.com/dp/B0HG6SC9K6) | [search](https://www.aliexpress.com/wholesale?SearchText=Huidu+HD-WF2) |
| Controller, option 2 | 1 | ESP32-S3-DevKitC-1, N8R8 (8 MB flash, 8 MB PSRAM) | [ESP32-S3-DevKitC-1 N8R8](https://www.amazon.de/dp/B0D93D26HW) | [search](https://www.aliexpress.com/wholesale?SearchText=ESP32-S3-DevKitC-1+N8R8) |
| **Power** | | | | |
| Power supply | 1 | **5 V only**; MEAN WELL LRS-35-5 (5 V, 7 A, 35 W) or LRS-50-5 (5 V, 10 A, 50 W); same mounting holes | [LRS-35-5](https://www.amazon.com/dp/B019GUOV40), [LRS-50-5](https://www.amazon.com/dp/B019GYOCMM) | [listing](https://aliexpress.com/item/1005012819197040.html) |
| IEC C8 power inlet | 1 | panel-mount C8 socket (2 pins) | [C8, pack of 6](https://www.amazon.com/dp/B09X74LHSV) | [search](https://www.aliexpress.com/wholesale?SearchText=IEC320+C8+socket+panel+mount) |
| Mains cord | 1 | 2-pin, C7 connector for the C8 inlet | [C7 cord](https://www.amazon.com/dp/B09YWNYDYG) | [search](https://www.aliexpress.com/wholesale?SearchText=C7+power+cord+2+prong) |
| Switch | 1 | KCD11 rocker, 2 pins, 2 positions, 10×15 mm cut-out | [KCD11, pack of 10](https://www.amazon.com/dp/B0GXWSD5Y5) | [search](https://www.aliexpress.com/wholesale?SearchText=KCD11+rocker+switch+2+pin+10x15) |
| **Sound** | | | | |
| Amplifier | 1 | MAX98357A, I2S, class D | [MAX98357A](https://www.amazon.com/dp/B0HBBN1B29) | [listing](https://de.aliexpress.com/item/1005012452360614.html) |
| Speaker | 1 | 3 W, 4 Ω | [3 W 4 Ω](https://www.amazon.com/dp/B0D6XN8191) | [listing](https://aliexpress.com/item/1005010527052212.html) |
| Capacitor | 1 | ceramic, 470 pF, marked `471`; for HD-WF2 if the sound drops out — see [Wiring](https://docs.idryer.org/en/projects/idryer/pixel/wiring/#sound-drops) | [search](https://www.amazon.com/s?k=ceramic+capacitor+470pF+471) | [search](https://www.aliexpress.com/wholesale?SearchText=ceramic+capacitor+470pF+471) |
| **Cables** | | | | |
| USB-A to USB-A cable | 1 | USB-A plugs on both ends (male–male), with data lines; for flashing HD-WF2 | [search](https://www.amazon.com/s?k=USB+A+male+to+male+data+cable) | [search](https://www.aliexpress.com/wholesale?SearchText=USB+A+male+to+male+data+cable) |
| Dupont wires | set | female–female, up to 20 cm; for the amplifier and, with ESP32-S3-DevKitC-1, for the panel | [search](https://www.amazon.com/s?k=dupont+jumper+wires+female+to+female+20cm) | [search](https://www.aliexpress.com/wholesale?SearchText=dupont+jumper+wires+female+to+female+20cm) |

You also need wires with crimp terminals and heat-shrink, M3 screws, M3 heat-set threaded inserts, a 542×158 mm acrylic sheet with window tint film for the front, and filament for the case. Ribbon and power cables usually come with the panels.

→ [Full list you can copy](https://docs.idryer.org/en/projects/idryer/pixel/bom/) · [Models to print](https://docs.idryer.org/en/projects/idryer/pixel/cad/)

## Difficulty

| | |
|---|---|
| Soldering | required |
| 3D printing | the whole case, PLA is fine |
| **Mains voltage** | **yes, 110/230 V** |
| Skills | following a build guide, working with mains wiring |

> **The panels run on 5 V only.** A 12 V or 24 V supply will destroy them. Unplug the mains cord before any work on the wiring.

## Quick start

1. **Order the parts** from the [list](https://docs.idryer.org/en/projects/idryer/pixel/bom/).
2. **Print the case** — [models](https://docs.idryer.org/en/projects/idryer/pixel/cad/).
3. **Flash the controller** at [install.idryer.org](https://install.idryer.org/). PIXEL will appear in the installer together with the first firmware release.
4. **Put it together** — [step-by-step assembly with photos](https://docs.idryer.org/en/projects/idryer/pixel/assembly/), [wiring](https://docs.idryer.org/en/projects/idryer/pixel/wiring/).
5. **Switch it on and scan the QR code** on the panel. The app connects it to Wi-Fi and to your account.

<div align="center">

<img src="docs/img/pixel-build-inside.jpg" width="640" alt="Inside PIXEL">

</div>

## Building from source

> **Building is not available yet.** It will work after the next idryer-core release: the public version of the library does not yet have the parts PIXEL needs.

You need [PlatformIO](https://platformio.org/) and Git. Run both `git clone` commands in the same folder:

```sh
git clone https://github.com/pavluchenkor/idryer-pixel
git clone https://github.com/pavluchenkor/idryer-core docs/idryer-core
cd idryer-pixel
pio run -e hd-wf2-prod -t upload --upload-port <port>
pio run -e hd-wf2-prod -t uploadfs --upload-port <port>
```

For ESP32-S3-DevKitC-1, replace `hd-wf2-prod` with `esp32s3-devkitc-prod`.

→ [Firmware and first start](https://docs.idryer.org/en/projects/idryer/pixel/setup/)

## What is in the repository

| Path | Contents |
|---|---|
| `CAD/` | Case models: STL and STEP |
| `docs/` | Documentation |
| `src/` | Firmware |
| `lib/pixelkit/` | PixelKit: graphics, text, charts, GIF, transitions |
| `lib/pixel-board/` | Pins, matrix start-up, brightness |
| `lib/pixel-fonts/` | Pixel fonts |

## Status

Early development. The panel works, but screens, buttons and names may change.

## License

Code: [GNU GPL v3.0 or later](LICENSE), [NOTICE](NOTICE). Fonts: SIL Open Font License 1.1, [details](lib/pixel-fonts/README.md).

The iDryer name is not covered by the license — [TRADEMARKS.md](https://github.com/pavluchenkor/idryer-core/blob/main/TRADEMARKS.md).

## Acknowledgements

The project is inspired by the [BUSY Bar](https://github.com/busy-app/busybar-firmware) firmware by Flipper, and PIXEL uses its pixel fonts. Thanks to the team for the open code. The fonts are based on [Ark PIXEL Font](https://ark-pixel-font.takwolf.com/) by TakWolf.

## Help and contributing

[Forum](https://forum.idryer.org) · [Telegram](https://t.me/iDryer) · [Discord](https://discord.gg/jGce5eeHHz) · [YouTube](https://www.youtube.com/@iDryerProject)

Built your own PIXEL, improved the case or found a mistake? Open an issue or send a pull request.
