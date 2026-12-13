<div align="center">

# Gaggenau Oven

**A touch-screen brain for a vintage Gaggenau EB 838 oven**<br>
ESPHome · LVGL · ESP32-S3 · Home Assistant · Bluetooth probes · AI control

[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![ESPHome](https://img.shields.io/badge/ESPHome-2026.11.3-blue.svg)](https://esphome.io)
[![LVGL](https://img.shields.io/badge/LVGL-9.6-orange.svg)](https://lvgl.io)
[![Languages](https://img.shields.io/badge/languages-9-lightgrey.svg)](#screens)

<img src="docs/images/main.png" width="640" alt="Main screen while preheating: oven at 67.6 degrees out of a 180 degree target on a large orange gauge, ready in 4 minutes 30, Bluetooth probe tip at 22.1 degrees, and an orange STOP button.">

</div>

> [!WARNING]
> Switches **mains-powered heating elements**: wiring by a qualified person only.
> The oven's original thermostat stays in series and in charge.

## Features

| | |
|---|---|
| 🔥 **Cooking** | setpoint, preheat, timer, convection / bottom / grill, PID with autotune, resume after a power cut |
| 🌡️ **Bluetooth** | up to 3 probes or sensors (K1, iBBQ, MEATER, BTHome, Xiaomi…), unknown ones learned, battery life, tip alarm |
| 🖥️ **Screen** | 9 languages, themes, charts, sleep clock, date and time without network |
| 📶 **Network** | Wi-Fi kept on the device, captive portal, OTA, Home Assistant |
| 🧪 **No wiring needed** | a thermal model emulates the oven to try everything first |
| 🤖 **AI** | [MCP server](mcp/README.md): Claude, Gemini, Copilot… read and drive the oven |

## Screens

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/images/menu.png" alt="Settings menu: eight tiles, Display, Sound, Theme, Oven, Wi-Fi, BT probe, Date and time, Info."><br><sub>Settings</sub></td>
    <td align="center" width="33%"><img src="docs/images/probe.png" alt="Bluetooth probe page: tip 22.1 degrees, ambient 23.4 degrees, battery 69 percent."><br><sub>Bluetooth probe</sub></td>
    <td align="center" width="33%"><img src="docs/images/alarm.png" alt="Tip alarm: lower and upper bounds with switches, current tip temperature and trend."><br><sub>Tip alarm</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/power.png" alt="Oven settings: convection 2200 W, grill off, bottom 1200 W, minimum relay time 10 s."><br><sub>Heating elements</sub></td>
    <td align="center"><img src="docs/images/timer.png" alt="Timer: hour and minute rollers and presets from 10 minutes to 2 hours."><br><sub>Timer</sub></td>
    <td align="center"><img src="docs/images/time.png" alt="Date and time: day, month, year, hour and minute, the date written out below."><br><sub>Date and time</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/lang.png" alt="Language page: 3 by 3 grid of the nine languages."><br><sub>9 languages</sub></td>
    <td align="center"><img src="docs/images/uk_main.png" alt="Main screen in Ukrainian with the start button ПУСК."><br><sub>Українська</sub></td>
    <td align="center"><img src="docs/images/de_time.png" alt="Date and time page in German: Samstag, 12. Dezember 2026."><br><sub>Deutsch</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/fr_menu.png" alt="Settings menu in French."><br><sub>Français</sub></td>
    <td align="center"><img src="docs/images/als_main.png" alt="Main screen in Alsatian while preheating, ÀNHALTE stop button."><br><sub>Elsässisch</sub></td>
    <td align="center"><img src="docs/images/es_sleep.png" alt="Sleep clock in Spanish: Sábado 12 de diciembre."><br><sub>Español</sub></td>
  </tr>
</table>

## Wiring

<img src="docs/images/wiring.png" alt="Wiring diagram: WT32-SC01 Plus EXT connector to a 2-relay module (IO11 convection, IO21 bottom or grill) and a MAX31865 with a 3-wire PT100 (IO10, 12, 13, 14); mains through the original thermostat, then the relays, to the elements.">

| EXT pin | GPIO | To |
|---|---|---|
| 1 / 2 | +5 V / GND | relays, MAX31865 |
| 4 | IO11 | relay 1: convection |
| 8 | IO21 | relay 2: bottom or grill |
| 3 · 5 · 6 · 7 | IO10 · 12 · 13 · 14 | MAX31865 CS · CLK · SDI · SDO (optional) |

Nothing wired yet? Temperature, relays and thermostat are emulated; real parts are switched on from the Info page.

## Getting started

```bash
git clone https://github.com/echauvet/gaggenau-oven.git && cd gaggenau-oven
esphome run four.yaml
```

1. Pick the language. 2. Join the **GAGGENAU OVEN xxxx** Wi-Fi with a phone and choose your network. 3. Add the oven in Home Assistant.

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

The [MCP server](mcp/README.md) is for developer tools (Claude Code, Cursor…), not needed here.

## Development

```
four.yaml        configuration (build settings at the top)
firmware/        C++ headers: core · oven · bt · ui · audio
esphome_ext/     patched ESPHome components    components/  SIMD drawing
tools/           generators, version bump      tests/       on-device checks
mcp/             AI control server
```

| Command | Does |
|---|---|
| `python tools/bump_version.py` | next version, before each build |
| `python tests/validate.py` | checks the flashed oven: firmware, health, pages, log |
| `python tests/screenshots.py out/ fr de` | screenshots per language (instrumented build) |

Work on `dev`, pull requests to `main`. Lean code: labels rewritten only on change, long texts split per paragraph, fonts limited to used characters, history in PSRAM.

## License

[MIT](LICENSE) © 2026 Éric Chauvet. Gaggenau is a trademark of its owner; this project is not affiliated with Gaggenau or BSH.
