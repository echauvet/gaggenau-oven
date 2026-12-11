# Gaggenau Oven — ESPHome + LVGL touch controller

A touch-screen controller for a **Gaggenau EB 838** built-in oven, running
[ESPHome](https://esphome.io) and [LVGL](https://lvgl.io) on a
**WT32-SC01 Plus** board (ESP32-S3, 3.5" 480×320 display, capacitive touch,
speaker). It regulates the oven with a PID loop driving relays, shows the
cooking on a large gauge and timer, reads Bluetooth meat probes and sensors,
and exposes everything to Home Assistant.

> **Safety first.** This project switches mains-powered heating elements.
> The oven's original thermostat stays **in series and in charge**: the
> controller can only switch heating off below it, never above it. Mains
> wiring must be done by a qualified person; use it at your own risk (see the
> license).

## Features

- **Cooking**: setpoint, preheat then cooking with a timer, convection and
  bottom / grill elements, PID regulation with an adaptive integral and a
  minimum relay time, PID autotune (relay method), heat-blocked detection.
- **Resume after a power cut or an update**: timestamped snapshot, cooking
  resumed when the outage was short; Info charts and error log kept too.
- **Bluetooth devices (up to 3)**:
  - connected probes: K1-BTS, Inkbird / iBBQ family, MEATER, Weber iGrill,
    standard Health Thermometer / Environmental Sensing;
  - broadcasting sensors: BTHome v1/v2, pvvx, ATC1441, Xiaomi MiBeacon,
    Combustion Inc., Google Fast Pair (identification);
  - **unknown devices**: temperature and battery fields learned by themselves
    from their frames;
  - battery: smoothed voltage, charge %, remaining time estimated from
    timestamped samples (regression), recharge detection after the charger;
  - tip alarm (low / high bounds), proposal of new devices in reach,
    manufacturer shown from the MAC address (IEEE registry) or the Bluetooth
    company id, received frames log for debugging.
- **Screen**: French / English, themes, settings menu, sleep screen with a
  clock, boot splash with synthesized sound, smooth slides and fades, LVGL
  drawing on both cores with Espressif SIMD routines.
- **Network**: Wi-Fi networks remembered on the device, captive portal when
  none is in reach, OTA updates with a version check and a cancel button,
  Home Assistant API.

## Hardware

| Part | Use |
|---|---|
| WT32-SC01 Plus (ESP32-S3, 16 MB flash, 2 MB PSRAM) | controller and display |
| 2-channel relay module (IO11, IO21) | convection element, bottom / grill element |
| MAX31865 + PT100 (3 wires), SPI on IO10/12/13/14 | oven temperature (optional: a thermal model stands in) |
| Bluetooth LE probes and sensors | food / ambient temperatures |

The EXT connector pinout and the wiring choices are described in the comments
at the top of `four.yaml`.

## Building

Requirements: ESPHome **2026.11** (ESP-IDF 5.5, LVGL 9.6).

1. Create a `secrets.yaml` if your configuration needs one (it is not in the
   repository). Wi-Fi networks are set on the device itself (Wi-Fi page or
   captive portal "GAGGENAU OVEN").
2. Build and flash:

   ```bash
   esphome run four.yaml
   ```

3. Build settings are grouped at the top of `four.yaml` (substitutions):
   log level, LVGL frame time and buffer, boot splash, tuning values,
   factory defaults.

**Production vs. instrumented build**: the line
`instrumentation: !include instrumentation.yaml` under `packages:` switches
on diagnostics (RAM / CPU sensors, `diag_stats` / `diag_ui` API actions used by
`validate.py`, GATT exploration commands). Keep it commented out for daily use.

## Repository layout

| Path | Content |
|---|---|
| `four.yaml` | main ESPHome configuration (pages, scripts, sensors) |
| `i18n.h` | every text shown on screen, French and English |
| `ble_scan.h`, `ble_link.h` | Bluetooth: scan, decoders, learning, probes, protocols of connected devices |
| `oui.h`, `oui_table.h`, `gen_oui.py` | maker lookup (compressed IEEE and Bluetooth SIG tables) |
| `resume.h`, `reboot_keep.h`, `energy.h`, `pid_autotune.h` | cooking resume, kept data, energy, autotune |
| `splash.h`, `snow.h`, `charts.h`, `fast_slide.h`, ... | screen effects and helpers |
| `esphome_ext/` | local copies of ESPHome components (font, captive portal, dual-core LVGL) |
| `components/lvgl_simd_esp32s3` | Espressif SIMD drawing routines for LVGL |
| `validate.py` | after-flash check (firmware, health, pages, actions, log) |
| `gen_*.py` | generators for icons, sounds and tables |

## License

[MIT](LICENSE) © 2026 Éric Chauvet. Gaggenau is a trademark of its owner; this
project is not affiliated with or endorsed by Gaggenau or BSH.
