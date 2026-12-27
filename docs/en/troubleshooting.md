# Troubleshooting

!!! warning
    Turn the power off before you check the wires.

## The panel does not light up

| What to check | What to do |
|---|---|
| Power | make sure the power supply gives 5 V and the wires of the panels and the controller are in place |
| Ribbon cable | it must go to the **input** of the first panel; on HD-WF2, from connector **75EX1** |
| Screen is off | press **Turn on** on the panel card or turn on **DISPLAY ON** |
| Brightness is 0 | raise **BRIGHTNESS** |
| Firmware | load it again; on HD-WF2, check that the GPIO0 jumper is removed |

## The picture is distorted or flickers

1. Turn the power off.
2. Check the HUB75 wires against the [table](wiring.md). Make them shorter.
3. Turn the power on.

If you cannot make them shorter, lower the clock: in the file `platformio.ini`, replace `HZ_20M` with `HZ_16M` in the `-DPIXEL_PANEL_CLOCK` line and load the firmware again. The colours will be slightly coarser.

## The panel is dim

Check **PSU POWER**. With the default value, 20 W, the brightness does not go above 45%. See [Power supply rating](settings.md#psu-limit).

<a id="lost"></a>

## The panel loses its connection or restarts

Signs: the connection drops on bright screens, the panel restarts by itself. The signal level may be good all the while.

The usual cause is weak power.

1. Turn the power off.
2. Connect the panels to the 5 V power supply, not to USB.
3. Connect the ground of the power supply to GND of the controller.
4. Check the contacts and the thickness of the power wires.
5. Set the real power of your power supply in **PSU POWER**.
6. If the voltage still drops, fit a 1000 µF, 10–16 V electrolytic capacitor on the controller's supply, between 5 V and GND, as close to the board as possible. Mind the polarity: plus to 5 V, minus to GND.

It also helps to check the wiring between the controller and the panel: bad wires interfere with Wi-Fi.

## Wi-Fi setup fails

| What happens | What to do |
|---|---|
| The camera opens a web page instead of the app | install the app, or tap **Connect a new device** in it |
| The app says the device did not confirm the connection | check the password; make sure the network is 2.4 GHz; move the panel closer to the router |
| The network name field is empty (Android) | turn on location or type the name by hand |
| **The Wi-Fi password must contain at least 8 characters** | check that you typed the whole password |

## Pairing fails

| Message in the app | What to do |
|---|---|
| **No unbound device found on the network** | the phone and the panel must be on the same network; a guest network often gets in the way |
| **Could not reach the device on the network** | try again; check that the panel is on |
| **The portal did not issue a pairing token** | check the internet on the phone and tap **Pair** again |
| **The device took the token but has not come online yet** | check that the network has internet access and try again |
| **The pairing code expired…** | tap **Pair** again |
| The device is linked to another account | the previous owner must delete the panel from their account |
| **This device is already linked to an account** | the panel is linked to another account; the previous owner must delete it there |

## What the screens mean when the connection is lost

| Screen | What is happening |
|---|---|
| **CONNECTING · WI-FI** | the network is gone, the panel is trying to come back |
| **WI-FI SETUP** | no network for about 90 seconds; the panel is waiting for new details, the old network is not erased |
| **CONNECTING · PORTAL.IDRYER.ORG** | there is Wi-Fi, but the portal is not reachable |

A paired panel without a connection to the portal restarts after 5 minutes and tries the old network again. So it comes back by itself after the router is turned on, but sometimes only after a few minutes. If it does not, turn the power off and on.

## The panel is online but shows nothing

| What you see | What to do |
|---|---|
| **ONLINE · WAITING FOR DATA** | no devices in the account are online: add something to the [feed](feed.md) |
| The feed does not change | press **Save**; check that the right set is **on the panel**; turn off **IGNOR EXT CMD** |
| A screen does not appear | check that it is turned on, is in the feed and its **display condition** is met |
| Blank space instead of letters | write in Latin letters |

## The printer does not respond

1. Check that the panel it was added through is online.
2. Make sure the printer and the panel are on the same network.
3. Check the address, port and key or password.
4. For Klipper, check the `iDryerDataSource` macro.

## No sound or distorted sound

1. Make sure the screen is on.
2. Check **VOLUME**: at 0 there is no sound.
3. Check the wires of the amplifier and the speaker against the [diagram](wiring.md). Make the I2S wires shorter.
4. On HD-WF2, solder in the [capacitor](wiring.md#sound-drops).
5. If a five-note tune plays instead of the signals, load the sounds with the [`uploadfs`](setup.md#flash-sounds) command.

## If nothing helped

Write on the [forum](https://forum.idryer.org), in [Telegram](https://t.me/iDryer) or on [Discord](https://discord.gg/jGce5eeHHz). Give your controller, power supply, firmware version and what the panel shows.
