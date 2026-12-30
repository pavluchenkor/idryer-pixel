# Parts list

Everything you need for the build. The links lead to Amazon and to matching AliExpress listings. Before you order, compare the listing with the “Requirements” column.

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
| Electrolytic capacitor | 1 | 1000 µF, 10–16 V; needed only if the panel [restarts because of voltage drops](troubleshooting.md#lost) | | |
| **Sound** | | | | |
| Amplifier | 1 | MAX98357A, I2S, class D | [MAX98357A](https://www.amazon.com/dp/B0HBBN1B29) | [listing](https://de.aliexpress.com/item/1005012452360614.html) |
| Speaker | 1 | 3 W, 4 Ω | [3 W 4 Ω](https://www.amazon.com/dp/B0D6XN8191) | [listing](https://aliexpress.com/item/1005010527052212.html) |
| Capacitor | 1 | ceramic, 470 pF, marked `471`; for HD-WF2 if the sound drops out, see [Wiring](wiring.md#sound-drops) | [search](https://www.amazon.com/s?k=ceramic+capacitor+470pF+471) | [search](https://www.aliexpress.com/wholesale?SearchText=ceramic+capacitor+470pF+471) |
| **Wires** | | | | |
| USB-A to USB-A cable | 1 | USB-A plugs on both ends (male–male), with data lines; for flashing HD-WF2 | [search](https://www.amazon.com/s?k=USB+A+male+to+male+data+cable) | [search](https://www.aliexpress.com/wholesale?SearchText=USB+A+male+to+male+data+cable) |
| Dupont wires | set | female–female, up to 20 cm; for the amplifier and, with ESP32-S3-DevKitC-1, for the panel | [search](https://www.amazon.com/s?k=dupont+jumper+wires+female+to+female+20cm) | [search](https://www.aliexpress.com/wholesale?SearchText=dupont+jumper+wires+female+to+female+20cm) |
| HUB75 ribbon cable | 2 | 16 pins; usually comes with the panel; ESP32-S3-DevKitC-1 needs only one | | |
| Panel power cable | 2 | fits the panel's power connector; usually comes with the panel | | |
| 5 V and GND wires | — | cross-section to suit the current of the power supply | | |
| 110/230 V wires | — | double-insulated | | |
| Crimp terminals | — | for the terminals of the power supply, inlet and switch | | |
| Heat-shrink tubing | — | for the 110/230 V wires | | |
| **Fasteners** | | | | |
| Screw M3×6, countersunk head | 16 | ISO 10642 (DIN 7991) | | |
| Screw M3×8, countersunk head | 4 | ISO 10642 (DIN 7991) | | |
| Screw M3×10, countersunk head | 20 | ISO 10642 (DIN 7991) | | |
| Screw M3×12, countersunk head | 4 | ISO 10642 (DIN 7991) | | |
| Screw M3×6, button head | 12 | ISO 7380-1; ISO 4762 (DIN 912) socket head cap screws also fit | | |
| Screw M3×8, button head | 6 | ISO 7380-1; ISO 4762 (DIN 912) socket head cap screws also fit | | |
| Screw M3×14, button head | 4 | ISO 7380-1; ISO 4762 (DIN 912) socket head cap screws also fit | | |
| Screw M3×8, socket head cap | 8 | ISO 4762 (DIN 912) | | |
| M3 insert | 58 | heat-set threaded insert, length 5 mm, outer diameter 4.2 mm | | |
| **Front** | | | | |
| Acrylic sheet | 1 | clear, 2 mm thick, 542×158 mm | | |
| Window tint film | 1 | for car windows, 20% light transmission | | |
| Sanding disc | 1 | P120, for frosting the acrylic | | |
| **Case** | | | | |
| Printing filament | — | PLA; for the parts see [Models for printing](cad.md) | | |

??? example "The list as plain text, ready to copy"

    ```text
    DISPLAY AND CONTROLLER
    - P4 LED panel — 2: HUB75, 64×32, 4 mm pitch, SMD, indoor, 1/16 scan, 256×128 mm
    - Controller, option 1 — 1: Huidu HD-WF2
    - Controller, option 2 — 1: ESP32-S3-DevKitC-1, N8R8 (8 MB flash, 8 MB PSRAM)

    POWER
    - Power supply — 1: 5 V only; MEAN WELL LRS-35-5 (5 V, 7 A, 35 W) or LRS-50-5 (5 V, 10 A, 50 W); same mounting holes
    - IEC C8 power inlet — 1: panel-mount C8 socket (2 pins)
    - Mains cord — 1: 2-pin, C7 connector for the C8 inlet
    - Switch — 1: KCD11 rocker, 2 pins, 2 positions, 10×15 mm cut-out
    - Electrolytic capacitor — 1: 1000 µF, 10–16 V; needed only if the panel restarts because of voltage drops

    SOUND
    - Amplifier — 1: MAX98357A, I2S, class D
    - Speaker — 1: 3 W, 4 Ω
    - Capacitor — 1: ceramic, 470 pF, marked 471; for HD-WF2 if the sound drops out, see Wiring

    WIRES
    - USB-A to USB-A cable — 1: USB-A plugs on both ends (male–male), with data lines; for flashing HD-WF2
    - Dupont wires — set: female–female, up to 20 cm; for the amplifier and, with ESP32-S3-DevKitC-1, for the panel
    - HUB75 ribbon cable — 2: 16 pins; usually comes with the panel; ESP32-S3-DevKitC-1 needs only one
    - Panel power cable — 2: fits the panel's power connector; usually comes with the panel
    - 5 V and GND wires: cross-section to suit the current of the power supply
    - 110/230 V wires: double-insulated
    - Crimp terminals: for the terminals of the power supply, inlet and switch
    - Heat-shrink tubing: for the 110/230 V wires

    FASTENERS
    - Screw M3×6, countersunk head — 16: ISO 10642 (DIN 7991)
    - Screw M3×8, countersunk head — 4: ISO 10642 (DIN 7991)
    - Screw M3×10, countersunk head — 20: ISO 10642 (DIN 7991)
    - Screw M3×12, countersunk head — 4: ISO 10642 (DIN 7991)
    - Screw M3×6, button head — 12: ISO 7380-1; ISO 4762 (DIN 912) socket head cap screws also fit
    - Screw M3×8, button head — 6: ISO 7380-1; ISO 4762 (DIN 912) socket head cap screws also fit
    - Screw M3×14, button head — 4: ISO 7380-1; ISO 4762 (DIN 912) socket head cap screws also fit
    - Screw M3×8, socket head cap — 8: ISO 4762 (DIN 912)
    - M3 insert — 58: heat-set threaded insert, length 5 mm, outer diameter 4.2 mm

    FRONT
    - Acrylic sheet — 1: clear, 2 mm thick, 542×158 mm
    - Window tint film — 1: for car windows, 20% light transmission
    - Sanding disc — 1: P120, for frosting the acrylic

    CASE
    - Printing filament: PLA; for the parts see Models for printing
    ```

!!! danger "Power supply: 5 V only"
    Use only a power supply with a 5 V output.

    1. Before you order, find the output voltage in the name and the specifications of the listing.
    2. When it arrives, check that the label on the power supply says 5 V.
    3. Before you connect it, measure the voltage at the terminals with a multimeter.

!!! warning
    Unplug the mains cord before any work on the 110/230 V wiring.

Choose a mains cord with a plug that fits the sockets in your country. Do not use adapters.

## Controller

Both controllers use the same firmware. They differ in connectors and in how the panel is connected.

| Controller | Panel connection | Purpose |
|---|---|---|
| Huidu HD-WF2 | ribbon cable to connector 75EX1; power terminal on the board | main option |
| ESP32-S3-DevKitC-1 N8R8 | wires to the board's pin header | for a custom build |

## Panel mounting

The case is designed for the [P4 SMD indoor full-color LED display module](https://www.muenleddisplay.com/sale-13709394-p4-smd-indoor-full-color-led-display-module.html) made by Muen LED Display. The Amazon panel in the list looks the same.

Mounting dimensions the case is designed for:

- from the panel edge to the centre of the mounting hole: 8 mm;
- between the hole centres along the short side: 112 mm.

!!! warning "Check the mounting holes of your panel"
    Check both dimensions in the listing before you order. The P4 label only means a pixel pitch of 4 mm.

<a id="front-part"></a>

## Front

The front protects the panels, diffuses the light of the LEDs and raises the contrast. The materials are sold in local shops.

### Acrylic sheet

Ready-made tinted sheets are also available.

Cut a larger sheet down to 542×158 mm. The frame covers 4 mm along each edge, so an error of up to 3–4 mm does not show.

### Diffuser

Choose the diffuser by what matters more to you: brightness or the shape of the pixel.

| Diffuser | Brightness | Pixels |
|---|---|---|
| Frosted acrylic (the author's choice) | drops slightly | edges slightly softened |
| Thin white paper or film | drops a lot | even and square |

To make frosted acrylic, sand the sheet with an orbital sander. A P120 disc gives a deep frost. You can also try a coarser one, P80–P100.

The easiest place to find a suitable film is among the wrapping materials in gift and flower shops. They have plenty of thin plastic wrap, white and matte. The thinner the material, the brighter the picture.

### Contrast

For deeper blacks and more contrast, stick tint film with 20% light transmission onto the clear acrylic. Clear smoked acrylic works instead of the film.

The best result for contrast and brightness is acrylic frosted with a P120 disc and covered with tint film: the brightness hardly drops, and black stays black.

![Left: thin white film. Right: dark matte screen](../img/pixel-front-compare.jpg)

Left: thin white film. Right: dark matte screen. The difference in contrast is clear.

![Diffuser samples on a lit panel](../img/pixel-front-samples.jpg)

Samples on a lit panel: different films and grits. The second from the right is acrylic frosted with P120 and covered with tint film.
