# Gaggenau Oven — ESPHome touch controller

[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![ESPHome](https://img.shields.io/badge/ESPHome-2026.11-blue.svg)](https://esphome.io)
[![LVGL](https://img.shields.io/badge/LVGL-9.6-orange.svg)](https://lvgl.io)

Touch-screen controller for a **Gaggenau EB 838** oven on a **WT32-SC01 Plus**
(ESP32-S3, 3.5" display): PID regulation, timer, Bluetooth meat probes and
Home Assistant, with [ESPHome](https://esphome.io) and [LVGL](https://lvgl.io).

<p align="center">
  <img src="docs/images/main.png" width="45%" alt="Main screen">
  &nbsp;
  <img src="docs/images/menu.png" width="45%" alt="Settings menu">
</p>

> [!WARNING]
> Switches mains-powered heating elements: wiring by a qualified person only.
> The oven's original thermostat stays in series and in charge.

## Features

- **Cooking**: setpoint, preheat, timer, convection / bottom / grill, PID with
  autotune, resume after a power cut or an update.
- **Bluetooth** (3 devices): K1, iBBQ / Inkbird, MEATER, Weber iGrill, standard
  GATT, BTHome, pvvx, ATC, MiBeacon, Combustion; **unknown devices learned**;
  battery % and remaining time, tip alarm, maker from the MAC address.
- **Screen**: French / English, themes, charts, sleep clock, boot splash.
- **Network**: Wi-Fi remembered on the device, captive portal, OTA, Home Assistant API.

## Hardware

| EXT pin | IO | Use |
|---|---|---|
| 3, 5, 6, 7 | 10, 12, 13, 14 | MAX31865 + PT100 (CS, CLK, SDI, SDO), optional |
| 4 | 11 | relay 1: convection |
| 8 | 21 | relay 2: bottom or grill |

## Build

```bash
git clone https://github.com/echauvet/gaggenau-oven.git && cd gaggenau-oven
esphome run four.yaml
```

- First boot: choose the language, then join the **GAGGENAU OVEN** access
  point to set Wi-Fi.
- Settings: `substitutions:` at the top of `four.yaml`.
- Diagnostics: uncomment `instrumentation:` under `packages:`;
  `validate.py` checks the device after a flash.

## Development

Work on **`dev`**, pull requests to **`main`** (protected). Code and comments
in English, screen texts in `i18n.h`.

## License

[MIT](LICENSE) © 2026 Éric Chauvet. Not affiliated with Gaggenau or BSH.
