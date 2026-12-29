# iDryer PIXEL

![iDryer PIXEL and sample screens](../img/pixel-hero.jpg)

iDryer PIXEL is a 128×32 LED panel driven by an ESP32-S3 controller. It cycles through:

- your iDryer devices: dryers, storage units, chamber heaters;
- 3D printers on your local network;
- YouTube subscribers and viewers, Discord members;
- values from websites and from your own scripts;
- animations.

Every device in the iDryer project has a set of built-in screens, and the panel shows them in turn. You can also build your own screens from the data of your devices and from external [sources](sources.md): printers, YouTube, Discord, websites and your scripts.

You choose what to show and in what order on the portal, [portal.idryer.org](https://portal.idryer.org/), or in the iDryer app.

![PIXEL in a rack: drying, humidity chart, printer](../img/pixel-photo-shelf.jpg)

A finished PIXEL in a rack. Top: a dryer at work. Bottom: a humidity chart and an idle printer.

## What you need

You build PIXEL yourself from ready-made modules. The case is 3D printed.

| Item | Qty | Note |
|---|---|---|
| Huidu HD-WF2 or ESP32-S3-DevKitC-1 controller (8 MB flash) | 1 | HD-WF2 is the main option |
| HUB75 panel, 64×32, P4, 1/16 scan | 2 | placed side by side |
| **5 V** power supply | 1 | MEAN WELL LRS-35-5 or LRS-50-5 |
| MAX98357A amplifier and a 4–8 Ω speaker | 1 each | for sound |
| Ceramic capacitor, 470 pF | 1 | for HD-WF2 if the sound drops out |
| USB cable with data lines | 1 | for flashing |
| Dupont wires, female–female | set | up to 20 cm |
| Phone with the iDryer app | 1 | for Wi-Fi setup and pairing |
| Computer | 1 | for flashing |

The full list with requirements and links is in [Parts list](bom.md). The case parts are in [Models for printing](cad.md).

You also need a **2.4 GHz** Wi-Fi network with internet access and an iDryer account. The account is free; create it on [portal.idryer.org](https://portal.idryer.org/) or in the app.

!!! note
    The project is in early development. Screens, buttons and names may change.

## Steps in short

!!! danger "Power: 5 V only"
    Do not use a 12 V or 24 V power supply.

!!! warning
    Never connect or disconnect the panels or the amplifier while the power is on.

1. Load the firmware and sounds into the controller before you connect the panels: [Firmware](setup.md#flash-firmware).
2. Build the case and connect the wires with the power off: [Assembly](assembly.md) and [Wiring](wiring.md).
3. Turn the panel on. It shows **WI-FI SETUP** and a QR code.
4. Scan the code with your phone. In the iDryer app, send the panel your network name and password: [Wi-Fi setup](setup.md#wifi).
5. In the same place, pair the panel with your account: [Pairing](setup.md#account).
6. On the portal or in the app, open the device menu and set the power of your power supply: **DISPLAY → PSU POWER**. See [Menu](settings.md#menu-items).
7. Put together the feed: [Feed and screens](feed.md).

## The first picture

Until you change the feed, the panel shows in turn your own screens, the devices in your account that are online now, and the printers.

If there is nothing to show, the panel stays on the **ONLINE** screen with the line **WAITING FOR DATA**. This is normal. Add something to the feed: a [data source](sources.md), an animation or a screen from the gallery.

## Sections

| Section | What is in it |
|---|---|
| [Case assembly](assembly.md) | the order of assembly, with photos |
| [Wiring](wiring.md) | which wire goes where |
| [Feed and screens](feed.md) | what the panel shows, screen editor, animations, icons, gallery |
| [Data sources](sources.md) | printers, YouTube, Discord, numbers from websites, own values |
| [Bambu Lab check](bambu-check.md) | how to find out whether iDryer understands your printer |
| [Controls and menu](settings.md) | on/off, brightness, sound, settings, updates |
| [Troubleshooting](troubleshooting.md) | what to do if something doesn't work |

Each panel has its own feed. Sources, screens, animations and icons are shared by every PIXEL in your account.

## Help

- [Forum](https://forum.idryer.org)
- [Telegram](https://t.me/iDryer)
- [Discord](https://discord.gg/jGce5eeHHz)
