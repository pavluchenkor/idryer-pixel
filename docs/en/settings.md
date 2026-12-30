# Controls and menu

The panel itself has no control buttons. Everything is set from the iDryer app or the portal.

## Panel card

| Control | What it does |
|---|---|
| **Turn off** / **Turn on** | turns the screen off or on |
| **Brightness** | changes the brightness at once |
| **Volume** | changes the volume and plays a test signal |
| The bell in the header (**Find — flash LED** on the portal) | the panel plays a sound |

On the portal:

![Panel card](../img/pixel-ui-card.png)

In the app:

![Panel brightness and volume in the app](../img/pixel-app-card.png){ width="320" }

When the screen is off, the panel stays online but shows nothing and plays no sounds for events.

<a id="menu-items"></a>

## Device menu

On the portal, this is the **Device menu** block on the panel's page. In the app, it is the panel's settings. The item names are in English.

| Item | Values | Default | What it does |
|---|---|---|---|
| DISPLAY → DISPLAY ON | on / off | on | turns the screen on |
| DISPLAY → BRIGHTNESS | 0–100%, step 1 | 40% | brightness |
| DISPLAY → PSU POWER | 5–100 W, step 5 | 20 W | power of your power supply |
| DISPLAY → SCREEN TIME | 5–120 s, step 5 | 15 s | how long one screen is shown |
| SOUND → VOLUME | 0–100%, step 1 | 50% | volume; 0 is silent |
| SOUND → VOLUME LIMIT | 10–100%, step 5 | 80% | volume limit |
| IGNOR EXT CMD | on / off | off | leave it off |
| UNITS | 1 | 1 | service item, does not change |
| LANGUAGE | 0–1 | 1 | service item, leave it alone |

!!! warning "Do not turn on IGNOR EXT CMD"
    The panel gets its feed from the portal as commands. With this switch on, it stops accepting them, and the feed is not updated.

On the portal:

![Device menu](../img/pixel-ui-menu.png)

In the app:

![Device menu in the app](../img/pixel-app-menu.png){ width="320" }

<a id="psu-limit"></a>

### Power supply rating

!!! warning
    Enter the real power of your power supply. If you enter more, the voltage will drop on bright screens: the panel will lose its connection or restart.

The panel limits the brightness by this value. So the brightness slider can stand higher than the panel actually shines.

| PSU POWER | Highest brightness |
|---|---|
| 20 W (default) | 45% |
| 35 W (LRS-35-5) | 82% |
| 50 W (LRS-50-5) | 100% |

The calculation is based on an estimate of what the panels draw, not on a measurement of your build.

### Volume limit

Use **VOLUME LIMIT** if the speaker distorts at full volume. With a limit of 80%, a volume of 100% equals 80% of full sound power.

## Sounds

Press a name to listen.

| Sound | Length | When it plays |
|---|---|---|
| [Info](../img/sound-info.wav) | about 1 s | the mode of a device in the feed changed, for example drying finished; a printer finished printing; the volume was changed |
| [Error](../img/sound-error.wav) | about 7 s | a device or printer has a new error |
| [Warning](../img/sound-warning.wav) | about 5 s | on a screen for which you chose **Warning** |

The same error does not sound again on the next loops.

When it starts or is called with the bell, the panel plays a five-note tune with coloured rings. The same tune plays instead of the signals if you have not loaded the sounds with the `uploadfs` command.

## Updating the firmware

You can update the panel from a computer over USB: through [install.idryer.org](https://install.idryer.org/) or from source.

From source:

1. Open the folder where you downloaded the files.
2. Update them:

    ```sh
    git -C idryer-pixel pull
    ```

3. Go to `idryer-pixel` and [load the firmware](setup.md#flash-sounds) again.

The network, pairing and menu settings are kept. After the `uploadfs` command, the panel gets its animations and icons from the portal again.

The panel can also receive an update over Wi-Fi from the portal. Then it shows **UPDATE** and **DO NOT POWER OFF**.

!!! danger
    Do not turn the power off while **UPDATE** is shown.

The firmware version is in the first line of the connection screen and on the panel's page.
