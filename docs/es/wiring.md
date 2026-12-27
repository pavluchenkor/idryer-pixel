# Wiring

[Load the firmware](setup.md#flash-firmware) first, then connect the wires.

!!! danger "Power: 5 V only"
    The panels, controller and amplifier run on 5 V. Use a power supply with a 5 V output. The grounds of all devices must be connected.

!!! warning
    Never connect or disconnect the panels or the amplifier while the power is on.

!!! danger "Mains voltage, 110/230 V"
    Unplug the mains cord before any work on the 110/230 V wiring.

To see how everything fits into the case, go to [Case assembly](assembly.md).

<a id="psu"></a>

## Power supply

Suitable models: **MEAN WELL LRS-35-5** (5 V, 7 A) and **MEAN WELL LRS-50-5** (5 V, 10 A).

Requirements:

- output voltage: 5 V;
- current: 7 A or more;
- the ground of the power supply is connected to the GND contact of the controller.

Which one to choose:

- **LRS-35-5** is enough for normal use, and the author has this one. The highest brightness with it is 82%.
- **LRS-50-5** is for full brightness with a margin: by calculation, a fully white screen draws up to 8 A.

The panel itself will not exceed the power you set in the menu. Both power supplies have the same size and mounting holes.

Connect the power supply according to its manufacturer's recommendations.

Power supply terminals:

| Terminal | What to connect |
|---|---|
| **L**, **N** | two wires from the C8 mains inlet; one of them goes through the switch |
| **−V** | GND of the panels and the controller |
| **+V** | 5 V of the panels and the controller |

Crimp terminals onto the wires and cover the contacts of the inlet and the switch with heat-shrink tubing.

!!! danger "No experience with mains voltage?"
    Ask an electrician to do this part.

Before you connect it:

1. Check that the label on the power supply says 5 V.
2. Measure the voltage at the output terminals with a multimeter.
3. Unplug the power supply from the mains.

After the first start, set the power of your power supply in the panel menu: **DISPLAY → PSU POWER**. The panel will limit the brightness to match. More in [Power supply rating](settings.md#psu-limit).

!!! warning "Do not power the panels from USB"
    The USB port of a computer or a board cannot supply the current the panels need. The panel loses its connection and restarts. USB is only good for flashing and for a test at low brightness.

![Inside the case: controller, amplifier, speaker and power supply](../img/pixel-build-inside.jpg)

## Huidu HD-WF2

The main controller option. The panel connectors and the power terminal are already on the board.

!!! warning
    Allowed supply voltage of the controller: 4.2–5.5 V.

![HD-WF2 board: power terminal, connectors 75EX1 and 75EX2](../img/pixel-hd-wf2-board.png)

### Panels and power

The power is off.

1. Connect **75EX1** on the controller to the **input** of the first panel with a ribbon cable.
2. Connect the output of the first panel to the input of the second with a ribbon cable.
3. Connect 5 V and GND of the power supply to the **5V / GND** terminal of the controller.
4. Connect both panels to the **+V** and **−V** terminals of the power supply with the power cables that came with them.
5. Check the polarity: plus to plus, minus to minus.

The panel works only from connector **75EX1**. The two connectors do not work at the same time. The amplifier goes to the free **75EX2**.

![Ribbon cable between the panels: output of the first to input of the second](../img/pixel-panels-ribbon.jpg)

![Panels with ribbon cables and power connected](../img/pixel-panels-power.jpg)

<a id="amp"></a>

### Sound amplifier

!!! warning "Short wires"
    Keep the wires between the controller and the amplifier as short as possible. Long wires pick up noise. Then you hear clicks, crackling or hiss instead of sound, or nothing at all.

Pin 1 of connector **75EX2** is the square pad next to the ▶ mark. This connector has no 5 V, so the amplifier takes its power from the controller's terminal.

| MAX98357A | Where to connect |
|---|---|
| BCLK | 75EX2, pin 1 |
| LRC | 75EX2, pin 2 |
| DIN | 75EX2, pin 3 |
| GND | GND terminal of the controller |
| Vin | 5V terminal of the controller |
| GAIN, SD | not connected |

Connect the 4–8 Ω speaker to the **+** and **−** contacts of the amplifier module.

![Connecting the panels, power and amplifier to HD-WF2](../img/pixel-wiring-hd-wf2-sound.png)

Connector 75EX2, top view:

```text
   ▶  ■ 1  ← BCLK     ○ 2  ← LRC
      ○ 3  ← DIN      ○ 4  GND (for checking)
      ○ 5             ○ 6
      ○ 7             ○ 8
      ○ 9             ○ 10
      ○ 11            ○ 12
      ○ 13            ○ 14
      ○ 15            ○ 16 GND
```

![Amplifier pins on connector 75EX2](../img/pixel-hd-wf2-75ex2-sound.png)

To check that you have not mixed up the sides of the connector, turn the power off and test pin 4 for continuity with the GND terminal.

<a id="sound-drops"></a>

### If the sound drops out

The sound cuts out, comes in fragments, or you hear only clicks. Solder a 470 pF ceramic capacitor (marked `471`) between the **BCLK** and **GND** pins. Solder it on the side of the module marked **MAX98357A**. Any capacitor from 100 to 470 pF (`101`–`471`) will do.

On this side the pins run from left to right: Vin, GND, SD, GAIN, DIN, BCLK, LRC. The capacitor goes on the second and sixth pins from the left.

![Capacitor on the GND and BCLK pins, side marked MAX98357A](../img/pixel-max98357a-cap471.jpeg)

The firmware does not use the **S1** button on the board.

## ESP32-S3-DevKitC-1

An option for a custom build. You need a board with 8 MB flash. The panel is connected with wires to pin header **J1**.

### Panels and power

The HUB75 connector has two columns of 8 pins. Hold the connector upright: pin 1 is at the top left, 2 is to its right, 3 is below the first. Odd pins are in the left column, even pins in the right.

| HUB75 signal | HUB75 pin | Board GPIO |
|---|---|---|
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

1. Connect the wires to the **input** connector of the first panel. The power supply is off and USB is unplugged.
2. Connect the output of the first panel to the input of the second with a ribbon cable.
3. Connect both panels to the 5 V power supply.
4. Connect the ground of the power supply to the GND pin of the board.
5. Turn the power supply on.

Signal wires must be no longer than 20 cm and neatly routed.

!!! warning
    Do not power the panels from the board's USB port.

### Sound amplifier

!!! warning "Short wires"
    Keep the wires between the controller and the amplifier as short as possible. Long wires pick up noise and spoil the sound.

| MAX98357A | Where to connect |
|---|---|
| BCLK | GPIO 13 |
| LRC | GPIO 14 |
| DIN | GPIO 21 |
| GND | GND of the power supply and the board |
| Vin | +5 V of the power supply |
| GAIN, SD | not connected |

Connect the 4–8 Ω speaker to the **+** and **−** contacts of the module.

![Connecting the amplifier to ESP32-S3-DevKitC-1](../img/pixel-wiring-devkitc-sound.png)

## Next

[First start](setup.md#boot).
