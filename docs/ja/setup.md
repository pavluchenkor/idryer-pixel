# Firmware and first start

!!! warning
    Never connect or disconnect the panels or the amplifier while the power is on.

<a id="flash-firmware"></a>

## Loading the firmware

Flash the controller before you assemble the panel. You don't need the panels or the power supply for this: the controller is powered from USB.

### In the browser

The installer has the firmware for HD-WF2. For DevKitC-1, [build it from source](#flash-sounds).

<a id="new-board"></a>

#### New board: short two contacts

With the factory Huidu firmware, the computer does not see the port of the board. Before you flash it for the first time, short the **GPIO0** and **GND** contacts. They are circled in the photo.

![HD-WF2: the GPIO0 and GND contacts are circled](../img/pixel-hd-wf2-gpio0.jpg)

!!! warning
    Do not touch the row of four contacts next to them: one of them carries 5 V.

1. Disconnect the board from USB and from the power supply.
2. Short the two contacts with a piece of wire or metal tweezers.
3. Keep them shorted and connect USB. The board appears in the list of ports as **USB JTAG/serial debug unit**.
4. Flash the board with the steps below. Do not enter Wi-Fi in the installer window: the firmware does not start while the contacts are shorted.
5. Disconnect USB, remove the jumper and connect USB again.

You do not need the jumper when you update PIXEL.

The firmware is for HD-WF2 boards with the ESP32-S3 chip and has been tested on V7.2.0. Board V6.1.1 has a different chip, and the firmware does not work on it.

#### Flashing

1. Connect HD-WF2 to the computer through its USB-A connector with a USB cable that has data lines.
2. Open [install.idryer.org](https://install.idryer.org/) in Chrome or Edge and choose **iDryer Pixel**.
3. Start flashing and choose the port of the board.
4. Press **Install** and wait until it finishes.
5. Enter your Wi-Fi network in the same window, or [set it up from the phone](#wifi) later.

!!! warning "Flashing can erase the settings"
    If the memory is erased, the panel loses its Wi-Fi network, pairing and list of printers. Set them up again.

Next: [Case assembly](assembly.md) and [Wiring](wiring.md).

### From source

This way is for people who change the firmware. If you are just building a PIXEL, use the browser. The firmware is built with [PlatformIO](https://platformio.org/), and the commands are typed in a terminal.

You need PlatformIO, Git and a USB cable with data lines:

| Controller | Cable and connector | Environment |
|---|---|---|
| Huidu HD-WF2 | USB-A to USB-A (male–male), USB-A connector on the board | `hd-wf2-prod` |
| ESP32-S3-DevKitC-1 | a cable that fits the board, **UART** port | `esp32s3-devkitc-prod` |

#### Download the files

PlatformIO downloads the iDryer library itself during the build.

```sh
git clone https://github.com/pavluchenkor/idryer-pixel
cd idryer-pixel
```

<a id="flash-sounds"></a>

#### Load the firmware and sounds

Connect the controller to the computer and find its port:

```sh
pio device list
```

The commands below are for HD-WF2. For DevKitC, replace `hd-wf2-prod` with `esp32s3-devkitc-prod`. Replace `<port>` with your port, for example `/dev/cu.usbserial-210`.

1. Load the firmware:

    ```sh
    pio run -e hd-wf2-prod -t upload --upload-port <port>
    ```

2. Load the sounds:

    ```sh
    pio run -e hd-wf2-prod -t uploadfs --upload-port <port>
    ```

The first build takes a few minutes.

!!! note
    Always give the port. Then the firmware won't go to another device or look for someone else's port.

!!! warning "The uploadfs command erases the files on the panel"
    Along with the sounds, it overwrites the animations and icons received from the portal. The panel will request them from the portal again.

### HD-WF2: if the board won't flash

PlatformIO usually puts the board into download mode by itself. If the board does not respond over USB, [short the two contacts](#new-board) first. If that does not help, flash it through a USB–UART adapter with **3.3 V** logic.

![UART connector and GPIO0 contacts on HD-WF2](../img/pixel-hd-wf2-uart.png)

| Connector | Contacts |
|---|---|
| UART, 4 pins | GND (◁ mark), RX, TX, 5V |
| Download mode, 2 pins | GND (square pad), GPIO0 |

!!! warning
    If the board is powered from the terminal, do not connect the 5V pin of the adapter. Decide this before you connect the wires.

1. Turn the power off.
2. Connect the adapter's TX to the board's RX, the adapter's RX to the board's TX, and GND to GND.
3. Short GPIO0 to GND.
4. Power the board: from the 5 V power supply through the terminal, or from the adapter's 5V pin, but never from both at once.
5. Load the firmware.
6. Turn the power off.
7. Remove the GPIO0 jumper.
8. Turn the power on.

The firmware does not start while the jumper is in place.

<a id="boot"></a>

## First start

Turn the power on. The panel plays a five-note tune, and coloured rings spread across the screen.

The first line of the screen always shows the name **iDryer Pixel**, the firmware version and the Wi-Fi signal level. Below it is what the panel is doing now.

| Text on the panel | What it means | What to do |
|---|---|---|
| **WI-FI SETUP**, **SCAN THE CODE** and a QR code | the panel is waiting for a network name and password | scan the code |
| **CONNECTING**, **WI-FI** | connecting to the network | wait |
| **NOT LINKED**, **ADD DEVICE IN THE APP** | there is a network but no account | pair the panel in the app |
| **CONNECTING**, **PORTAL.IDRYER.ORG** | connecting to the portal | wait |
| **ONLINE**, **WAITING FOR DATA** | the panel is online but has nothing to show yet | put together the [feed](feed.md) |

<a id="wifi"></a>

## Wi-Fi setup

!!! note "2.4 GHz only"
    The panel cannot see 5 GHz networks. Connect your phone to the network the panel will use, and do not use a guest network: the phone may not find the panel on it.

Setup is done from the iDryer app on your phone. PIXEL cannot be set up from a computer yet.

![WI-FI SETUP screen with a QR code](../img/pixel-status-wifi-setup.png)

### Step 1. Open the app

Point the phone's camera at the QR code and open it.

- **The app is installed**: the **New device** window opens straight away. If you are not signed in, sign in first.
- **The app is not installed**: a page opens where you can get it: [App Store](https://apps.apple.com/app/idryer/id6760609044) or [Google Play](https://play.google.com/store/apps/details?id=org.idryer.mobile). Sign in and scan the code again.

If the code won't open, you can do without it: on the app's home screen, tap **Connect a new device**.

![App home screen, Connect a new device button](../img/pixel-app-home.png){ width="320" }

### Step 2. Send the network details

1. Check the **Wi-Fi name (SSID)** field. The app fills in the current network.
2. Enter the **password**.
3. Tap **Connect device**.
4. Wait for the message **Device connected** with an address. This takes up to 90 seconds.
5. Tap **Next**.

Meanwhile the panel switches to the **NOT LINKED** screen.

![NOT LINKED screen](../img/pixel-status-not-linked.png)

![New device window, Wi-Fi tab](../img/pixel-app-wifi.png){ width="320" }

If the password is wrong, the app says that the device did not confirm the connection. The panel waits for setup again. Check the password and repeat.

<a id="account"></a>

## Pairing with your account

You don't need a PIN code. The app finds the panel on the network and pairs it with your account.

1. Make sure the phone is on the same Wi-Fi network as the panel.
2. On the **Pairing** tab, tap **Pair**.
3. Wait. The app finds the panel, sends it a token and waits for it to come online.
4. When you see **Device paired. It will appear in the device list**, tap **Done**.

The panel shows **CONNECTING · PORTAL.IDRYER.ORG**, then **ONLINE**.

![ONLINE screen](../img/pixel-status-online.png)

The panel is now in the device list in the app and on [portal.idryer.org](https://portal.idryer.org/).

![Pairing tab with the panel found](../img/pixel-app-pairing.png){ width="320" }

Next:

1. Set the [power supply rating](settings.md#psu-limit).
2. Put together the [feed](feed.md).

<a id="new-wifi"></a>

## Changing the Wi-Fi network

The panel has no Wi-Fi reset button. It switches to setup by itself when it cannot connect to the old network for about 90 seconds.

1. Turn off the old network, or turn the panel on where that network is out of range.
2. Wait for the **WI-FI SETUP** screen.
3. Scan the code and send the new network, as in [Wi-Fi setup](#wifi).

A paired panel without a connection restarts every 5 minutes. If the code disappears, wait about 90 seconds more.

The pairing with your account is kept. You don't need to pair the panel again: close the window after the message that the device is connected.

## Unlinking the panel or giving it to someone else

Delete the panel while it is on and online. Then it gets the command at once.

**In the app:**

1. Open the panel, then its settings.
2. In the **Danger zone** section, tap **Delete device…**.
3. Confirm with **Delete**.

**On the portal:**

1. Open the panel's page.
2. In the **Danger zone** section, tap **Delete device…**.
3. Follow the prompts: type the device name and press **Delete forever**.

The panel erases its access key and shows **NOT LINKED**. It still remembers the Wi-Fi network. To erase the network too, flash the panel again through [install.idryer.org](https://install.idryer.org/) with the memory erased (**Erase device**). The new owner connects the panel to their own network, as in [Changing the Wi-Fi network](#new-wifi), and pairs it with their account.
