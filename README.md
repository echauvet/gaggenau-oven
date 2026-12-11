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
  <br>
  <img src="docs/images/power.png" width="45%" alt="Oven settings">
  &nbsp;
  <img src="docs/images/alarm.png" width="45%" alt="Probe tip alarm">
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

## Wiring

![Proposed wiring](docs/images/wiring.png)

The relay contacts are in series **after** the oven thermostat: the controller
can only switch heating off. Drawn by `gen_wiring.py` from the pins of `four.yaml`.

## Without wiring: emulation

The board works on its own, with nothing connected to its GPIOs:

- **Temperature**: a thermal model of the oven (heat capacity, losses: settings
  `oven_heat_j_per_c`, `oven_loss_w_per_c`) heats with the requested power and
  cools down after; it is kept across reboots and corrected for the time off.
- **Relays**: virtual until **Real mode (physical relays)** is switched on
  (Info page or Home Assistant); icons, power, energy and PID run the same.
- **Oven thermostat**: **Original thermostat (simulation)** sets an emulated
  thermostat, to test the heat-blocked alert.

Real parts are declared once wired (`relays_installed`, `probe_installed` in
`four.yaml`), then selected on the Info page (**Real probe**, **Real mode**).
A real probe in fault stops the heating; the emulated one never does.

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
