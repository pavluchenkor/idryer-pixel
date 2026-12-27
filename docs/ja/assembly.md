# Case assembly

First you build the front, then you fit the electronics from the back. It is easier to connect the wires as you go, so keep [Wiring](wiring.md) open next to this page.

Before you start:

- print the [case parts](cad.md) and press the M3 heat-set inserts into them;
- prepare the [front](bom.md#front-part): the acrylic or another screen;
- [load the firmware](setup.md#flash-firmware) into the controller.

!!! danger
    Keep the mains cord unplugged during the whole assembly.

## Front

### 1. Outer frame

The white frame has four parts: two sides, a top and a bottom.

![Outer frame parts](../img/pixel-asm-01a.jpg)

Put the parts together and fasten the joints with screws from the back.

![The joints are fastened with screws from the back](../img/pixel-asm-01b.jpg)

![Outer frame assembled](../img/pixel-asm-01c.jpg)

### 2. Inner frame

The black frame goes together without screws. Its parts are held by dovetail inserts, the `butterfly key` part, one for each of the four joints.

![Inner frame parts and inserts](../img/pixel-asm-02a.jpg)

![Inner frame assembled](../img/pixel-asm-02b.jpg)

### 3. Panels

Lay both LED panels in the black frame with the LEDs facing up.

The output of the first panel must sit next to the input of the second, so that the [ribbon cable](wiring.md) can join them.

![The first panel in the frame](../img/pixel-asm-03.jpg)

### 4. Grid

Lay the two halves of the grid on the panels. It separates the pixels so that their light does not mix.

![The grid on the panels](../img/pixel-asm-04.jpg)

### 5. Screen

Lay the acrylic, or the other screen you chose, on top.

![The screen on top of the grid](../img/pixel-asm-05.jpg)

### 6. White frame on top

Cover everything with the white frame.

![The white frame covers the screen](../img/pixel-asm-06.jpg)

Hold the frames together and turn the assembly face down.

![The back of the panels](../img/pixel-asm-07.jpg)

## The back

### 7. Ribbon cables and the first cover

1. Connect a ribbon cable to the input of the first panel and pass it through the opening in the side cover.
2. Fit the side cover.
3. Connect the output of the first panel to the input of the second with a ribbon cable.

![Ribbon cables connected, first side cover fitted](../img/pixel-asm-08.jpg)

### 8. Panel power and the other covers

1. Fit the narrow covers at the top and bottom.
2. Connect the power cables to the panels.
3. Fit the second side cover.
4. Fasten the covers with screws.

![Power cables connected to both panels](../img/pixel-asm-09a.jpg)

![The cover is fastened with screws](../img/pixel-asm-09b.jpg)

### 9. Controller, amplifier and speaker

1. Fix the controller, amplifier and speaker in the first half of the electronics bay.
2. Connect the amplifier to the controller and the speaker using the [table](wiring.md#amp).
3. Screw the bay to the case.
4. Connect the ribbon cable of the first panel to connector **75EX1** on the controller.

![Controller, amplifier and speaker in the electronics bay](../img/pixel-asm-10a.jpg)

![The first half of the electronics bay in place](../img/pixel-asm-10b.jpg)

### 10. Power supply

Screw on the second half of the electronics bay and try the power supply in it. Measure and cut the 5 V and GND wires, then crimp the terminals.

![The power supply in the case](../img/pixel-asm-11.jpg)

### 11. Mains inlet and switch

!!! danger "Mains voltage, 110/230 V"
    If you have no experience with mains voltage, ask an electrician to do this step.

1. Take the power supply out.
2. Solder the wires to the mains inlet and the switch. Cover the contacts with heat-shrink tubing.
3. Fit the inlet and the switch into the case.
4. Put the power supply back and connect the wires to the [terminals](wiring.md#psu).
5. Check the polarity of 5 V and GND and that every terminal screw is tight.

![Soldering the wires of the mains inlet and switch](../img/pixel-asm-12a.jpg)

![All wires connected](../img/pixel-asm-12b.jpg)

### 12. Stands or hooks

Screw on the stands if PIXEL will stand, or the hooks if it will hang.

![Stands screwed to the electronics bay](../img/pixel-asm-13.jpg)

### 13. Covers

Close both halves of the electronics bay with the covers and fasten them with screws.

![The first cover in place](../img/pixel-asm-14a.jpg)

![Assembly finished](../img/pixel-asm-14b.jpg)

## Next

[First start](setup.md#boot).
