<div align="center">

# Gaggenau Oven

**A touch-screen brain for a vintage Gaggenau EB 838 oven**<br>
ESPHome · LVGL · ESP32-S3 · Home Assistant · Bluetooth probes

[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![ESPHome](https://img.shields.io/badge/ESPHome-2026.11.3-blue.svg)](https://esphome.io)
[![LVGL](https://img.shields.io/badge/LVGL-9.6-orange.svg)](https://lvgl.io)
[![Languages](https://img.shields.io/badge/languages-9-lightgrey.svg)](#languages)

<img src="docs/images/main.png" width="640" alt="Main screen while preheating: oven at 67.6 degrees out of a 180 degree target on a large orange gauge, ready in 4 minutes 30, convection fan icon lit, Bluetooth probe line showing a tip at 22.1 degrees, and an orange STOP button.">

</div>

> [!WARNING]
> This project switches **mains-powered heating elements**. Wiring must be done
> by a qualified person. The oven's original thermostat stays in series and in
> charge: the controller can only switch heating off, never heat above it.

## What it does

| | |
|---|---|
| **Cooking** | Setpoint, preheat, timer, convection / bottom / grill, PID regulation with autotune, resume after a power cut or an update |
| **Bluetooth probes** | Up to 3 devices: K1, Inkbird / iBBQ, MEATER, Weber iGrill, standard GATT, BTHome, Xiaomi; **unknown devices learned by themselves**; battery and remaining time, tip alarm |
| **Screen** | 9 languages, colour themes, charts, sleep clock, date and time setting for ovens without network |
| **Network** | Wi-Fi remembered on the device, captive portal per oven, OTA updates, Home Assistant |
| **Without wiring** | A thermal model emulates the oven: everything can be tried before touching mains |
| **AI control** | An [MCP server](mcp/README.md) lets an AI assistant read and drive the oven (heating only with explicit confirmation) |

## Screens

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/images/menu.png" alt="Settings menu: eight tiles in two rows, Display, Sound, Theme, Oven, Wi-Fi, BT probe, Date and time, Info, each with an orange icon and a status line.">
      <br><sub><b>Settings menu</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/images/probe.png" alt="Bluetooth probe page: K1 probe connected, tip 22.1 degrees and ambient 23.4 degrees in large digits, battery 69 percent at 2.40 volts.">
      <br><sub><b>Bluetooth probe</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="docs/images/alarm.png" alt="Tip alarm panel: two bounds, not below and not above, each with minus and plus buttons and an on/off switch, the current tip temperature and its trend.">
      <br><sub><b>Probe tip alarm</b></sub>
    </td>
    <td align="center">
      <img src="docs/images/power.png" alt="Oven settings: sliders for convection 2200 watts, grill disconnected, bottom heat 1200 watts and minimum relay time 10 seconds.">
      <br><sub><b>Heating elements</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="docs/images/timer.png" alt="Timer page: hour and minute rollers, preset buttons from 10 minutes to 2 hours, and a confirm button.">
      <br><sub><b>Timer</b></sub>
    </td>
    <td align="center">
      <img src="docs/images/time.png" alt="Date and time page: five columns, day, month, year, hour and minute, each with up and down buttons, the date written out below, cancel and confirm buttons.">
      <br><sub><b>Date and time</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" colspan="2">
      <img src="docs/images/sleep.png" width="50%" alt="Sleep screen: a large white clock reading 12:42 and the date Saturday 12 December below.">
      <br><sub><b>Sleep clock</b></sub>
    </td>
  </tr>
</table>

### Languages

Nine languages, switched at once from the screen or Home Assistant: French, English, German, Alsatian, Spanish, Portuguese, Italian, Croatian and Ukrainian. Dates follow each language's own order.

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/images/lang.png" alt="Language page: a 3 by 3 grid of the nine languages, each written in its own language, Português framed as the current one.">
      <br><sub><b>Language page</b> · first start, or Settings › Display</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/images/fr_menu.png" alt="Settings menu in French: Écran, Son, Thème, Four, Wi-Fi, Sonde BT, Date et heure, Infos.">
      <br><sub><b>Français</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="docs/images/uk_main.png" alt="Main screen in Ukrainian: oven off at 20 degrees, timer 20:00, Bluetooth probe tip 19.3 degrees, and the start button ПУСК.">
      <br><sub><b>Українська</b></sub>
    </td>
    <td align="center">
      <img src="docs/images/de_time.png" alt="Date and time page in German: Tag, Monat, Jahr, Stunde, Minute, and the date Samstag, 12. Dezember 2026.">
      <br><sub><b>Deutsch</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="docs/images/es_sleep.png" alt="Sleep screen in Spanish: large clock and the date Sábado 12 de diciembre.">
      <br><sub><b>Español</b></sub>
    </td>
    <td align="center">
      <img src="docs/images/als_main.png" alt="Main screen in Alsatian while preheating: VORHEIZE, PARAT IN 00:40, oven at 169.4 degrees towards 180, and the ÀNHALTE stop button.">
      <br><sub><b>Elsässisch</b></sub>
    </td>
  </tr>
</table>

## Wiring

<img src="docs/images/wiring.png" alt="Wiring diagram. WT32-SC01 Plus EXT connector: +5 V and GND to the relay module and the MAX31865; IO11 to relay input 1 (convection), IO21 to relay input 2 (bottom or grill); IO10, IO12, IO13, IO14 to the MAX31865 CS, CLK, SDI, SDO; PT100 on three wires. Mains: L through the original oven thermostat, then through the relay contacts, to the convection and bottom/grill elements, back to N.">

| EXT pin | GPIO | Connected to |
|---|---|---|
| 1 / 2 | +5 V / GND | relay module and MAX31865 supply |
| 4 | IO11 | relay 1: convection |
| 8 | IO21 | relay 2: bottom or grill |
| 3 · 5 · 6 · 7 | IO10 · 12 · 13 · 14 | MAX31865 CS · CLK · SDI · SDO (PT100, optional) |

The diagram is generated by `tools/gen_wiring.py` from the pins of `four.yaml`.

## Without wiring: emulation

The board runs on its own with nothing connected:

- **Temperature**: a thermal model of the oven heats with the requested power and cools down after; it is kept across reboots and corrected for the time off.
- **Relays**: virtual until **Real mode (physical relays)** is switched on (Info page or Home Assistant).
- **Oven thermostat**: **Original thermostat (simulation)** emulates it, to test the heat-blocked alert.

Real parts are declared once wired (`relays_installed`, `probe_installed` in `four.yaml`) and then selected on the Info page. A real probe in fault stops the heating; the emulated one never does.

## Getting started

```bash
git clone https://github.com/echauvet/gaggenau-oven.git
cd gaggenau-oven
esphome run four.yaml
```

1. Choose the language on the first screen.
2. Join the **GAGGENAU OVEN xxxx** access point (xxxx: end of the oven's MAC address) with a phone and pick your Wi-Fi network. No network? Set the date and time from **Settings → Date and time**.
3. Add the oven in Home Assistant (discovered automatically).

Build settings live in `substitutions:` at the top of `four.yaml`. For diagnostics, uncomment `instrumentation:` under `packages:` (CPU per task, drawing time by kind of work, test actions); `tests/validate.py` checks the device after a flash.

## AI control (MCP)

The [`mcp/`](mcp/README.md) folder holds a [Model Context Protocol](https://modelcontextprotocol.io)
server: an AI assistant can read the oven and drive it through the ESPHome API.

| Tool | |
|---|---|
| `oven_status` | state, temperature, setpoint, time remaining, power, energy, probes |
| `start_oven` / `stop_oven` | heating starts **only with `confirm=true`**; stopping is always allowed |
| `set_setpoint`, `set_timer`, `set_elements` | within the oven's limits |
| `list_entities`, `set_entity` | everything else; restart, reset and real relays need `confirm=true` |

Two ways to run it:

- **Local (stdio)**, for Claude Code, Claude Desktop, Gemini CLI, VS Code…:
  the repository's [`.mcp.json`](.mcp.json) declares it.

  ```bash
  pip install -r mcp/requirements.txt
  ```

- **Network (HTTP or HTTPS)**, for assistants that connect to a server:

  ```bash
  export OVEN_MCP_TOKEN="$(python -c 'import secrets; print(secrets.token_urlsafe(24))')"
  python mcp/oven_mcp.py --https        # https://<this computer>:8765/mcp
  ```

  Bearer token required, **local network only** (public addresses refused),
  TLS with your certificate or a self-signed one made on first start.

The oven's original thermostat stays in charge whatever the assistant asks.

## Development

```
four.yaml              ESPHome configuration (build settings at the top)
instrumentation.yaml   diagnostic package (off in production builds)
firmware/              C++ headers, by domain
  core/                on-screen texts (i18n.h), changelog, boot, system info
  oven/                resume after power loss, PID autotune, energy, charts
  bt/                  Bluetooth probes and sensors, manufacturer lookup
  ui/                  page transitions, splash, Wi-Fi page, animations
  audio/               synthesized sounds
esphome_ext/           local copies of ESPHome components (font, captive portal, dual-core LVGL)
components/            SIMD drawing routines for LVGL
tools/                 generators (icons, sounds, manufacturer table, wiring) and version bump
tests/                 on-device validation, multilingual screenshots, MCP check
mcp/                   MCP server (AI control)
```

| Command (from the repository root) | Does |
|---|---|
| `python tools/bump_version.py` | next firmware version, before each build |
| `esphome run four.yaml --device four-g.local` | build and flash over the air |
| `python tests/validate.py` | firmware running (no rollback), health, every page and action, log |
| `python tests/screenshots.py out/ fr de uk` | screenshots in the given languages (instrumented build) |
| `python tests/mcp_smoke.py` | read-only check of the MCP server against the oven |

Work happens on **`dev`**; **`main`** is protected and receives pull requests only. Code and comments are in English; every screen text lives in `firmware/core/i18n.h`, one column per language. Code aims at clean and lean: labels are only rewritten when their text changes (`label_set`), long texts in scrolling pages are split into one label per paragraph (LVGL then skips what is out of view), fonts carry only the characters the texts use, history buffers live in PSRAM.

## License

[MIT](LICENSE) © 2026 Éric Chauvet. Gaggenau is a trademark of its owner; this project is not affiliated with or endorsed by Gaggenau or BSH.
