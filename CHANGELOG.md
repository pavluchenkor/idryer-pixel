# Changelog

**[Русская версия](CHANGELOG.ru.md)**

## [Unreleased] — 0.1.3

### Added

- Polling of Bambu Lab printers in the local network. You can add a printer after the portal is updated. Tested with simulated printers, not tested with a real printer. To check your printer, see [Bambu Lab check](https://docs.idryer.org/en/projects/pixel/bambu-check/).

### Changed

- The web installer recognises the panel by the name "iDryer Pixel".
- The Wi-Fi receive queue is limited to 8 packets, which leaves memory for polling Bambu Lab.

### Fixed

- If no feed item has a suitable screen, the panel asks the portal every 5 seconds. Before, it asked without a pause.

## [0.1.2] — 2026-12-28

### Changed

- The `info`, `warning` and `error` signals are the same as in the iDryer app.
- When called with the bell, the panel plays the tune with coloured rings, as it does at startup.

## [0.1.1] — 2026-12-28

### Added

- Own `info`, `warning` and `error` sounds.
- A new firmware version is confirmed after the panel connects to the portal. If it does not start, the panel returns to the previous version.

### Changed

- The core is idryer-core 3.1.2. PlatformIO downloads it, a second repository is not needed for the build.
- The Bambu Lab button is removed from the integrations: the panel connected to the printer but did not show its data.
- The memory for an animation frame is allocated once at start-up.
- The snapshot of the previous screen for a transition and the file list take 5 KB less memory.

### Fixed

- The screen no longer stays black after a file is received: the animation list is protected from reading during an update.
- Printer polling is part of the normal build. Before, a build from the repository did not contain it.
- The build stops if the firmware does not fit the partition.

## [0.1.0] — 2026-12-08

### Added

**Base**

- Build for ESP32-S3-DevKitC-1 and Huidu HD-WF2.
- License: GPL-3.0-or-later.
- The panel connects to the portal: Wi-Fi, binding, MQTT over TLS.
- Connection status screen.
- On the "WI-FI SETUP" screen, a QR code opens the setup page.
- PixelKit drawing library: canvas, plates, text, progress bar, indicators, chart, screen transitions.
- BUSY fonts in GFX format.

**Feed**

- The panel requests items to show from the portal in a loop.
- A feed item can be shown out of turn. There is a pause between requests.
- A screen stays visible for at least 5 seconds.
- The panel requests the list of screens from the portal and caches it.

**Menu and device card**

- Menu: indication, brightness, power supply rating.
- The panel turns on and off from the device card.
- Brightness changes from the card on the fly, in 1 % steps.
- "Sound" menu: volume and volume limit. The volume slider and the identify button are on the card.

**Screens from the builder**

- Screens arrive with the feed. There are screens for a specific device, text size, and a boot screen.
- Grid: 4 columns, 2 to 4 rows, no gaps.
- The element font comes from the approved set. For the device name and mode, the font comes from the cell.
- Cell background: plate or fill. Background of three colors.
- Color by mode. Text color on the background: white or black.
- A cell shows: device name, mode, temperature, target temperature, humidity, heater temperature, power, fan, weight (channels 1–4 and the sum), Wi-Fi signal, time left and elapsed, session progress, member name.
- A cell shows a value from an external source. The portal takes it from the response by path, for example `printer.temp`.
- The portal sends up to 12 such values with a feed item. A cell selects the one it needs by number.
- A value is shown as a number or as time: `h:mm` or `mm:ss`.
- The progress bar can take its value from such a cell.
- "Text" element. Long text scrolls as a ticker.
- "Icon" element from the contract set. Icon to the left of a number.
- "Indicator" element. The Wi-Fi indicator is shown as bars.
- "Plate" widget: several layouts, main and second value, bars and captions.
- "Progress" and "Name" fields. The `l0` caption hides the progress value.
- A screen is shown only if its condition is met. An item with no suitable screen is skipped.
- Screen sound and a volume sample sound.
- Effects over the screen: shine, ring from the center. Cell shine.
- Device error screen: ring from the center, shadow under text and icons.
- Waiting-for-set screen.

**Icons**

- Built-in icons are 8 px.
- Icons from files: portal catalog and own icons. Sizes: 8, 16, 24 and 32 px.
- An icon element scales to fit the cell.
- An icon next to text is as tall as the letters. Text without words: one icon fills the cell.
- Shadow under icons. The icon and the number are on one line.

**Backgrounds and animations**

- An animation is a screen or cell background, up to 8 members, no splash.
- An animation as a feed item.
- Computed system backgrounds: waves, flow, lights, silk, aurora.
- Computed cell background: a window into the picture of the whole screen.
- The panel keeps only the animation files the feed needs. Extra ones are deleted.

**Printers**

- The panel polls up to 10 printers over HTTP in the local network.
- Printer screen: printing, pause, waiting, DONE, no connection.
- The job name is shown in turn with the printer name.
- The E, HB and CH captions are aligned to the bottom line.
- A Klipper error is shown on a service screen.
- A printer with builder screens draws them. Without them the built-in screen is shown.
- Printer sound only on error and at the end of a print.

**Sound**

- Sound through the MAX98357A amplifier over I2S.
- Sounds for a device error and a mode change.
- Sounds are WAV files. Without a file, a tune with rings plays.

**Update and connection**

- The panel receives a firmware update from the portal. During the update the UPDATE screen is shown, the feed and animations stop.
- Link watchdog: no broker for 90 seconds with Wi-Fi up — the panel reconnects Wi-Fi. After 5 minutes it reboots.

**Documentation**

- README, component list, "Connection" chapter with diagrams, troubleshooting.
- Frame (STEP), P4 mounting drawing, panel power consumption summary.
- YouTube key for the data source: when you need your own key, what it gives, how to create it.

**For developers**

- Firmware version is in `src/version.h`. A debug build adds the suffix `-debug.<time>`.
- Debug and release firmware are published to the flasher.
- Stand: build and binding for the local portal, dryer simulator, board log with timestamps.
- Printer polling probe (`PIXEL_PRINTER_PROBE`), memory probe (`PIXEL_MEM_PROBE`), printer simulators.
- A `DISP` line is written to the log when brightness changes.
- Rendering yields the CPU on a long frame. The longest frame of the minute is written to the log.
- Memory for TLS in production: library watchdog, settings set as in Touch and Link.
- Memory, brightness and power measurements are in `dev-docs`.

### Changed

- Animations are sent in the .pxa format instead of GIF. Memory per playback: about 10 KB instead of 38 KB.
- Built-in screens are removed from the firmware. The error screen and the waiting-for-set screen remain.
- The panel clock is 20 MHz. If the wiring is poor and the image breaks up, set 16 MHz.
- Memory is freed: 84 KB free at runtime instead of 55 KB.
- Brightness limit is 100 %.
- The widget has no fill of its own: the background is set by the common field.
- The widget has no green colors by default: white text, orange bar.
- The widget shrinks its font when height is short. The unit and the second value shrink by width only.

### Fixed

- The power-dip threshold is 2.84 V instead of 2.44 V. On a dip the panel now reboots with the BROWNOUT reason. Before, the connection dropped silently.
- Binding no longer fails with the error "SSL - Memory allocation failed".
- After an update the device reports the same version as the build. The portal closes the update.
- The feed request does not pile up in memory on a stalled link.
- The link watchdog count is not reset by its own Wi-Fi reconnect.
- A menu value outside the allowed limits is not applied. The portal field does not stick.
- A screen with a single system background and no cells is no longer dropped.
- When an item has no suitable screen, the panel does not show the connection screen. The current frame stays.
- The widget unit and second value are no larger than the number.
