<div align="center">

# Gaggenau Oven

**A touch-screen brain for a vintage Gaggenau EB 838 oven**<br>
ESPHome · LVGL · ESP32-S3 · Home Assistant · Bluetooth probes · AI control

[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![ESPHome](https://img.shields.io/badge/ESPHome-2026.12.1-blue.svg)](https://esphome.io)
[![LVGL](https://img.shields.io/badge/LVGL-9.6-orange.svg)](https://lvgl.io)
[![Languages](https://img.shields.io/badge/languages-9-lightgrey.svg)](#screens)
[![Version](https://img.shields.io/badge/firmware-1.3.4-purple.svg)](#development)

<img src="docs/images/main.png" width="640" alt="Main screen while cooking: oven at 158.6 degrees out of a 160 degree target on a large orange gauge, hot air and bottom heat on, 34 minutes 31 left, Bluetooth probe tip at 20.7 degrees, and an orange STOP button.">

</div>

> [!WARNING]
> This project switches **mains-powered heating elements**. Installation must be
> performed or checked by a qualified person. The oven's original thermostat
> remains in series with the controller and is the final master switch.
> In the current configuration, real relays may intentionally run from the
> emulated temperature model. This relies on the oven's original thermostat;
> it is not closed-loop temperature control from the PT100.
> The ESPHome API and OTA are currently unencrypted and have no password
> configured. Keep the device on a trusted network.

## Contents

📖 **[User guide](docs/user-guide/Gaggenau_Oven_User_Guide.pdf)**: every screen explained, in the nine languages, one printable A4 PDF.

- [Features](#features)
- [Screens](#screens)
- [Wiring and hardware status](#wiring-and-hardware-status)
- [Getting started](#getting-started)
- [Voice and AI assistants](#voice-and-ai-assistants)
- [Development](#development)
- [License](#license)

## Features

| | |
|---|---|
| 🔥 **Cooking** | setpoint, preheat, timer, convection / bottom / grill chosen on the main screen, PID with autotune, resume after a power cut, COOLING shown until the oven is below 50 °C |
| 🌡️ **Bluetooth** | up to 3 probes or sensors (K1, iBBQ, MEATER, BTHome, Xiaomi…), unknown ones learned, battery life, tip alarm |
| 🖥️ **Screen** | made for big or dry fingers: large buttons, − / + instead of sliders, wheels for the time; 9 languages, themes, charts, sleep clock, date and time without network, smooth page transitions |
| 📶 **Network** | Wi-Fi kept on the device, captive portal, OTA, Home Assistant |
| 🧪 **No wiring needed** | a thermal model emulates the oven to try everything first |
| 🔐 **Safety** | real relays and probes stay separate; confirmations protect remote heating and relay changes |
| 🤖 **AI** | [MCP server](mcp/README.md): Claude, Gemini, Copilot… read and control the oven with confirmations, and leave reminders on the screen ("turn the chicken over in 20 min") |

## Screens

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/images/menu.png" alt="Settings menu: eight tiles, Display, Sound, Theme, Date and time, Probe, Wi-Fi, Power, Info."><br><sub>Settings</sub></td>
    <td align="center" width="33%"><img src="docs/images/probe.png" alt="Bluetooth probe page: tip 20.7 degrees, ambient 22.0 degrees, battery 97 percent."><br><sub>Bluetooth probe</sub></td>
    <td align="center" width="33%"><img src="docs/images/alarm.png" alt="Tip alarm: lower and upper bounds with switches, current tip temperature and trend."><br><sub>Tip alarm</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/power.png" alt="Power page: a minus and a plus button for each heating element and for the minimum relay time."><br><sub>Heating elements</sub></td>
    <td align="center"><img src="docs/images/timer.png" alt="Timer: hour and minute wheels, and buttons from 10 minutes to 1 hour."><br><sub>Timer</sub></td>
    <td align="center"><img src="docs/images/time.png" alt="Date and time: wheels for day, month, year, hour and minute, the date written out below."><br><sub>Date and time</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/lang.png" alt="Language page: 3 by 3 grid of the nine languages."><br><sub>9 languages</sub></td>
    <td align="center"><img src="docs/images/uk_main.png" alt="Main screen in Ukrainian while cooking, with the stop button СТОП."><br><sub>Українська</sub></td>
    <td align="center"><img src="docs/images/de_time.png" alt="Date and time page in German: Mittwoch, 30. Dezember 2026."><br><sub>Deutsch</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/fr_menu.png" alt="Settings menu in French."><br><sub>Français</sub></td>
    <td align="center"><img src="docs/images/als_main.png" alt="Main screen in Alsatian while cooking, ÀNHALTE stop button."><br><sub>Elsässisch</sub></td>
    <td align="center"><img src="docs/images/es_sleep.png" alt="Sleep clock in Spanish: Miércoles 30 de diciembre."><br><sub>Español</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/user-guide/screenshots/fr_order.png" alt="Remote control window in French over the main screen: timer 60 min, setpoint 160 degrees."><br><sub>Remote order (Français)</sub></td>
    <td align="center"><img src="docs/user-guide/screenshots/uk_order.png" alt="Remote control window in Ukrainian."><br><sub>Українська</sub></td>
    <td align="center"><img src="docs/user-guide/screenshots/de_order.png" alt="Remote control window in German: FERNSTEUERUNG."><br><sub>Deutsch</sub></td>
  </tr>
  <tr>
    <td align="center" colspan="3"><img src="docs/images/portal.png" width="720" alt="Captive portal on a phone, three steps: language, oven name and list of networks; then the password of the chosen network; then the confirmation that the oven is connecting."><br><sub>Captive portal on the phone, without a known network (English or French)</sub></td>
  </tr>
</table>

## Wiring and hardware status

<img src="docs/images/wiring.png" alt="Wiring diagram: WT32-SC01 Plus EXT connector to a 2-relay module (IO11 convection, IO21 bottom or grill) and a MAX31865 with a 3-wire PT100 (IO10, 12, 13, 14); mains through the original thermostat, then the relays, to the elements.">

| EXT pin | GPIO | To |
|---|---|---|
| 1 / 2 | +5 V / GND | relays, MAX31865 |
| 4 | IO11 | relay 1: convection |
| 8 | IO21 | relay 2: bottom or grill (optional; not wired yet) |
| 3 · 5 · 6 · 7 | IO10 · 12 · 13 · 14 | MAX31865 CS · CLK · SDI · SDO (optional) |

Current hardware status:

- the WT32-SC01 Plus and its 480 × 320 touch screen are the controller;
- convection relay output IO11 is wired;
- relay output IO21 is prepared but **not wired**: with convection switched off, bottom or grill alone would heat nothing;
- the 3-wire PT100/MAX31865 is prepared but not connected;
- the thermal model and virtual probe allow development and validation without wiring the oven;
- real relay and real-probe modes are enabled independently in the Info page;
- early firmware initialization drives active-high relay GPIOs low, but only
  hardware pull-downs can guarantee their state during reset and bootloader startup.

Bottom heat and grill are the same removable 2500 W element, plugged in below or above. With the 2200 W
convection element it exceeds the 3400 W of the rating plate: when both are selected, they heat in turn while
cooking, but **together during the preheat (4700 W, 21 A)**. If your supply line, breaker or relays are not rated for
it, set `preheat_together: "false"` at the top of `four.yaml`.

## Getting started

Prerequisites:

- ESPHome and an ESP32-S3 toolchain;
- a WT32-SC01 Plus board;
- Wi-Fi access for OTA updates and Home Assistant;
- a local copy of `secrets.yaml` is never committed.

```bash
git clone https://github.com/echauvet/gaggenau-oven.git
cd gaggenau-oven
esphome run four.yaml --device four-g.local
```

> [!NOTE]
> Connecting the oven saves time and brings greater consistency to your cooking. Should you prefer not to
> connect it, skip steps 3 and 5, and set the date and time on the screen.

1. Flash by USB when the oven has no reachable OTA device yet.
2. On first boot, pick the language or join **GAGGENAU OVEN xxxx** from a phone.
3. Choose a Wi-Fi network; the device stores up to five networks and can also keep the network from the captive portal.
4. Set the date and time if network time is not available within the configured boot delay.
5. Add the device to Home Assistant through its ESPHome API.
6. Verify the virtual temperature model first. Enable real relays or the real probe only after the wiring has been checked.

## Voice and AI assistants

The oven is a Home Assistant device, so assistants reach it through Home Assistant, with no code:

| Want | Way |
|---|---|
| 📱 See and control it | Home Assistant app |
| 🎙️ Voice, free and local | **Assist** in the Home Assistant app (below) |
| 🗣️ "Hey Google, oven temperature?" | Home Assistant Cloud (subscription) → Google Assistant or Alexa |
| 💬 A conversational AI | Assist in Home Assistant, with Gemini, Claude or ChatGPT as its conversation agent |

> [!CAUTION]
> Expose only readings (temperatures, probe, timer) to voice assistants. The **Oven** switch also starts heating:
> keep it unexposed, and expose [this script](docs/home-assistant/stop_oven.yaml) instead, which only turns it off.

**Assist in three steps** (no Google, no subscription):

1. Android: Home Assistant app settings → Assistant → make it the **default digital assistant** (long press on Home opens Assist). iPhone: the Assist button of the app, or a Siri shortcut.
2. Add [the stop script](docs/home-assistant/stop_oven.yaml) and [its voice sentences](docs/home-assistant/voice_stop_oven.yaml) (Settings → Automations & scenes, *Edit in YAML*); Assist set to your language.
3. Say "arrête le four" (or "stop the oven"): Assist answers "Four arrêté."

The [MCP server](mcp/README.md) connects AI apps on a computer of the home network (Claude Desktop, Claude Code, Cursor…): status, control with confirmations, and reminders shown on the oven (`notify`, also the `esphome.four_g_notify` action in Home Assistant).

## Development

```
four.yaml        configuration (build settings at the top)
firmware/        C++ headers: core · oven · bt · ui · audio
esphome_ext/     patched ESPHome components
components/      SIMD drawing
tools/           generators, version bump
tests/           on-device checks
mcp/             AI control server
```

| Command | Does |
|---|---|
| `python tools/bump_version.py` | next version, before each build |
| ESPHome Builder: `python -m esphome run four.yaml --device four-g.local --no-logs` | compile and flash OTA |
| Builder Python: `python -I tests/validate.py` | checks the flashed oven: firmware, health, pages, actions and log |
| Builder Python: `python -I tests/validate.py --quick` | firmware, health and essential entities only |
| `python tests/screenshots.py out/ fr de` | screenshots per language from an instrumented build |
| `python tests/portal_shots.py` | pictures of the captive portal, without the oven (needs `playwright`) |
| `python tests/ui_check.py` | static checks: pages, button sizes, release notes, user guide |
| `python tests/i18n_check.py` | static checks of the on-screen texts in the nine languages |
| `python -m unittest discover -s tests` | MCP confirmations and Bluetooth tip filter (needs `mcp/requirements.txt`) |
| `python tests/mcp_smoke.py` | MCP server against the oven, read only |
| `python docs/user-guide/gen_user_guide.py docs/user-guide/screenshots` | rebuilds the [user guide](docs/user-guide/README.md) |
| `python tests/ble_fuzz.py` (Linux, C++ compiler) | millions of damaged Bluetooth frames against the decoders |

Production builds comment out the `instrumentation` package at the top of
[`four.yaml`](four.yaml). Instrumented builds enable on-device diagnostics and
the page/action checks used by `validate.py`; rebuild and reflash after the
instrumentation package is changed.

Work on `dev` and open pull requests to `main`. Code conventions: labels are
rewritten only when text changes, long texts are split per paragraph, fonts
contain only used characters, and large history data is kept in PSRAM.

## License

[MIT](LICENSE) © 2026 Éric Chauvet. Gaggenau is a trademark of its owner; this project is not affiliated with Gaggenau or BSH.
