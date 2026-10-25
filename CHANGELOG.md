# Changelog

**[Русская версия](CHANGELOG.ru.md)**

## Unreleased

### Added

- **Base.** Build for ESP32-S3-DevKitC-1 and Huidu HD-WF2. Portal connection through idryer-core: Wi-Fi, binding, MQTT over TLS. Connection status screen.
- **PixelKit.** Canvas, plates, text, progress bar, indicators, session chart, GIF, screen transitions.
- **BUSY fonts** in GFX format.
- **Device menu.** Indication, brightness, power supply rating. Panel on/off from the device card.
- **Feed.** Display ring: the panel requests items from the portal. Out-of-turn display, pause between requests.
- **Screens from the builder.** Delivered with the feed. Grid of 4 columns × 2–4 rows, per-cell styling.
- **Screen elements:**
  - value, text, indicator, animation;
  - fields: name, mode, temperature, humidity, weight, Wi-Fi signal, time left and elapsed, external source value.
- **Cell styling:**
  - font from the approved set, alignment, label;
  - element and text color, color by mode;
  - background — plate or fill, gradient depth.
- **Icons:**
  - built-in, 8 px;
  - portal catalog and own icons as files — 8, 16, 24, 32 px;
  - next to text — as tall as the letters; text without words — icon fills the cell.
- **Animations.** GIF over the pipe: screen background or cell. Only files the feed needs stay on the panel; extra ones are deleted.
- **System backgrounds computed on the panel:** waves, flow, lights, silk, aurora, six colors. Screen and cell background.
- **Screen effects:** shine and ring from the center.
- **Device error screen.** Wi-Fi bars indicator, shadow under text and icons.
- **Own screens:** up to 8 members — devices and external sources.
- **Link resilience.** Watchdog: no broker — Wi-Fi reconnect, after 5 minutes — reboot. The feed request does not pile up in memory on a stalled link.
- **Stand tools:** board binding, dryer simulator, timestamped board log.
- **Sound.** MAX98357A amplifier over I2S. Device error and mode change sounds — WAV files in LittleFS, startup sound with rings. Volume and volume limit in the menu, volume slider on the card, identify button.
- **Over-the-air update.** Firmware is received from the portal; during the update the panel shows UPDATE, the feed and animations stop.
- **Memory.** FreeRTOS, heap, ring buffer and RMT code moved to flash, task stacks sized by measurement: 84 KB free at runtime instead of 55 KB.
- **.pxa animations.** The portal converts a GIF to the .pxa format once; the panel plays it without a GIF decoder: about 10 KB of memory per playback instead of 38 KB. The AnimatedGIF library is removed.
