// Main changes of the current release, shown at the bottom of the Info page
// (after the errors), in English. Update at EACH release (user's request,
// 2026-12-03): newest first, new entries of one line on the screen (about
// 60 characters). The first 10 are shown, the others by a button.
// One string per entry: one LVGL label each (changes_show()), so the page
// only lays out and draws the entries in view while it scrolls.
#pragma once

#include "lvgl.h"

static const char *const FW_CHANGES[] = {
    "- Two modes: both elements heat together, no power limit.",
    "- Bottom heat and grill: same element, 2500 W.",
    "- Main screen: fan icons turn smoothly (40 pictures/s).",
    "- Thermostat alert: title no longer overlaps the state.",
    "- Main screen: fan icons turn 4 times faster.",
    "- Texts: same words everywhere, mistakes fixed.",
    "- User guide: cooking step by step, safety, troubleshooting.",
    "- Languages: English, Alsatian, French and German first.",
    "- Info: PID demand curve gray again, like its legend.",
    "- Info: answers at once while cooking (charts drawn 20x faster).",
    "- Info: charts and energy first, technical details below.",
    "- PID autotune: - / + buttons instead of sliders.",
    "- Main screen: more room around the time left.",
    "- Date and time: day, hour and minute turn with the finger.",
    "- Theme: color names in your language.",
    "- Tip alarm: OK button in the color of the theme, red = errors.",
    "- Timer: bigger digits, minutes go round past 59.",
    "- Top bar: icons lined up, the most useful next to the clock.",
    "- Start and OK buttons: solid color, no more visible bands.",
    "- Main screen: bigger temperature, time left and clock.",
    "- Top bar: Wi-Fi and Home Assistant icons only when lost.",
    "- Main screen: smaller gauge, more room for modes and timer.",
    "- Power page: big - / + buttons for each heating element.",
    "- Main screen: convection can be switched off (grill or bottom only).",
    "- Main screen: the fan has its own icon, it turns with the oven.",
    "- Main screen: fan, grill and bottom icons move while they heat.",
    "- Display and Sound: big - / + buttons instead of sliders.",
    "- Wi-Fi and probe lists: taller rows and buttons.",
    "- Touch: big or dry fingers no longer miss or double a tap.",
    "- Main screen: named heating modes, setpoint and timer framed.",
    "- Info: the log button turns red only when there are errors.",
    "- Setpoint: 160 to 240 degrees in one touch, bigger buttons.",
    "- Timer and clock: bigger buttons, wider rollers.",
    "- Settings: everyday pages first, technical ones last.",
    "- Plain words on the probe, Wi-Fi and thermostat pages.",
    "- Update screen: the new version is shown again (was \"?\").",
    "- Settings pages: solid colors only, no transparency.",
    "- Info: no more blank above the charts.",
    "- Info: buttons show or hide the error log and these notes.",
    "- Startup sound: no longer missing at boot, 100 % by default.",
    "- Bigger touch targets on every page.",
    "- Main screen: the whole top right corner opens the settings.",
    "- Sound: test buttons no longer move the volume slider.",
    "- Info: reset / restart buttons no longer cover the notes.",
    "- Section titles easier to read, buttons in the theme color.",
    "- Fix: abnormal rapid tip jumps are ignored for 4 minutes from the tip reading alone, regardless of oven state.",
    "- Built with ESPHome 2026.12.1 and ESP-IDF 6.1.1 (was 2026.11.3 / 5.5.6); a little more free internal RAM.",
    "- Fix: the screen could stay black when a page change came during the end of the boot animation (its fade took the dark level as the one to return to).",
    "- Memory guards: optional pictures and the slide image keep 512 kB of PSRAM free; low internal RAM or PSRAM is logged in the error list; last resort, a clean restart when internal RAM stays critical 5 min with the oven not heating.",
    "- Chip temperature watched (the oven surroundings reach 60 C): an error is logged above 85 C.",
    "- Info charts drawn with far fewer segments (same picture): no more 0.1 s pause of the screen at each new point.",
    "- Bluetooth page: the header stays in place and only the content scrolls (the whole screen was redrawn at each scroll step).",
    "- Smoother scrolling and slides: one render tile per strip (longest frame 20 to 30 % shorter); wide anti-aliased edges blended by the ESP32-S3 vector unit, same pixels.",
    "- Reminders can show a picture at their right: an emoji, an image or an animated GIF (MCP notify tool, image argument).",
    "- A reminder rings once, then again every 30 s until a touch (no longer without a pause).",
    "- The test pill of validation runs is always in US English.",
    "- A reminder not yet touched is no longer lost when a tip alarm covers it: it shows again afterwards; the notify action now tells whether the reminder was kept (4 max).",
    "- Info charts take the new theme colors at once (they kept the old ones until the next point).",
    "- Reminders: an assistant (MCP notify tool) or Home Assistant (notify action) "
    "can show a message now or later, e.g. \"Turn the chicken over\" in 20 min: "
    "confirmed on the screen, then shown with the ring until a touch.",
    "- Active-high relay GPIOs are driven low during early firmware startup; "
    "the real PT100 is marked uninstalled until it is connected.",
    "- Code review: Bluetooth battery life no longer reset every second on a "
    "full or empty battery; charts and error log kept when the oven stops "
    "before the time sync; same 5 s grace for both real-probe safety checks; "
    "factory PID gains from the settings; Sound tile status shown; lighter "
    "blinks and redraws; fewer flash writes while cooking.",
    "- Remote control shown: an order from Home Assistant, a voice assistant or "
    "the MCP server (oven, setpoint, timer, elements) wakes the screen and opens "
    "a \"Remote control\" window with the state reached and the previous orders, "
    "with a soft click; it closes by itself or on a touch.",
    "- Snow sway and wind use an interpolated sine table to reduce animation CPU load.",
    "- Failed OTA updates preserve the cooking-resume snapshot until the next write.",
    "- Smoother Info page scrolling: these notes are drawn entry by entry (the "
    "line breaks of one 13 KB text were recomputed for every frame).",
    "- 9 languages: Spanish, Portuguese, Italian, Croatian and Ukrainian added; "
    "dates in each language's order. Language page as a 3 x 3 grid, also opened "
    "from Settings > Display (button with the current language).",
    "- Fonts: only the extra characters the texts use (Croatian letters, "
    "Ukrainian Cyrillic); long sleep-screen dates switch to a smaller font.",
    "- Faster screens: a label is only rewritten when its text changes (Info "
    "page at rest: drawing 14 % -> 1 % of a core).",
    "- Project sorted into folders: firmware/ (core, oven, bt, ui, audio), "
    "tools/, tests/ (validation, multilingual screenshots, MCP check).",
    "- Date and time page: day, month, year, hour and minute (was the time only), "
    "the date in words to check it; also from a new tile of the settings menu "
    "\"Date & time\" (for an oven that never gets network time).",
    "- Text fonts: whole Latin-1 set and typographic characters.",
    "- German and Alsatian added (Settings > Display, first boot page, Home "
    "Assistant \"Display language\"); date \"Montag, 12. Dezember\" style; "
    "AZERTY keyboard in Alsatian too.",
    "- Captive portal access point named after the oven: \"GAGGENAU OVEN\" + the "
    "last two bytes of its Wi-Fi MAC (several ovens in reach).",
    "- ESPHome 2026.11.3.",
    "- Production build (no instrumentation).",
    "- Battery life: samples restart at any charge (0.02 V rise, or a charge found "
    "after a boot); measured slope kept within 1/2..2x the reference (41 h).",
    "- K1: the charge shown goes up when the smoothed voltage is 0.02 V above "
    "the one of the % shown (partial charge, or charged while the oven was off); "
    "battery life samples restart then.",
    "- K1 back from its charger: for 10 min the old charge stays (the voltage is "
    "inflated by the charge, falling back within minutes), then the settled "
    "voltage 0.02 V or more above the one before counts as a recharge (a "
    "partial charge is counted). Same after a boot (charged while the oven was "
    "off); the saved charge and life are shown meanwhile.",
    "- Code cleanup after a review: K1 taken back from an unknown device starts "
    "afresh, oldest minute dropped first in the battery %, new-device message "
    "keeps the screen awake, charts saved after the time sync, oven name from the "
    "portal sent only when changed, unused code removed.",
    "- K1 charge: 1.80 V = 0 %, 2.70 V = 100 % (was 1.79 / 2.71 V).",
    "- Received data: manufacturer data whole, with the company name when its "
    "id is real (\"MD 012D Sony:\"); a device's own address in place of the id "
    "shown as plain bytes (\"MD: 20 22 07 22 05 E1 ...\").",
    "- Instrumented build: diag_ui gatt / gattread / gattval / gattsub / "
    "gattwrite / gattnotes / gattsecure (GATT services of a connected device).",
    "- Received data in a fixed-width font (bytes in columns).",
    "- Screen fonts: whole Latin-1 set (Ç, Œ, Ÿ, « »...) in the text fonts, French "
    "capitals in the bold ones; a character missing from a font is drawn as the "
    "nearest letter (é -> e) or a space, never a box.",
    "- Captive portal: oven name limited to mDNS characters (letters, digits, "
    "hyphen).",
    "- Battery life: smoothed voltage sampled every 5 min of connected time "
    "(timestamped, by MAC), slope over the last 6 h. Shown as soon as the "
    "charge is known: reference rate (full in 41 h) first, the measured slope "
    "taking over within 2 h (was: 3 steps of 0.03 V, hours).",
    "- A device moved to another slot keeps its history, state, alarm and "
    "learned fields (all stored by MAC; erased only by FORGET).",
    "- Protected value refused (earbuds battery): link encryption asked, then "
    "read again.",
    "- Probe page: \"RECEIVED DATA\" section below the nearby devices (page "
    "scrolls): the last 10 frames with their time, newest first.",
    "- K1 offline after 10 s without a frame (other devices: Info setting).",
    "- Paired devices listened to from the boot (was 15 s after).",
    "- New device proposed during sleep too (the screen wakes up); BTHome v1 "
    "sensors never proposed (pairable from the scan list).",
    "- Instrumented build: diag_ui \"ble\" (advertisement cost, slot internals, "
    "battery life steps).",
    "- Probe page: device whose values are not known yet (earbuds, protocol "
    "being learned): no value captions, the battery alone.",
    "- Probe page and \"Probe N raw data\": also the last manufacturer data not "
    "decoded (to identify a device, e.g. a battery in it).",
    "- Manufacturer also from the Bluetooth company id of the advertisements "
    "(4,088 companies, 29 kB) when the address is random (Sony earbuds...).",
    "- Google Fast Pair (earbuds, headphones): recognised, battery of the earbuds "
    "when sent; never proposed, no learning.",
    "- Info charts and error log also saved every minute while cooking: kept "
    "after a power loss.",
    "- Info charts and error log kept across an update or a restart (saved with "
    "the time at shutdown; the reboot shown as a gap in the charts, dropped "
    "after more than 10 min).",
    "- Probe page: manufacturer on the state line (\"Probe connected\").",
    "- Manufacturer from the MAC address (IEEE registry, 40,000 prefixes, "
    "compressed: 282 kB) after the protocol on the probe page and in the "
    "new-device message (public addresses only).",
    "- Unknown protocol: the whole frame shown (address included), up to a full "
    "31-byte advertisement.",
    "- Version 1.2. Startup sound at 70 % after a factory reset (was 100 %).",
    "- K1-BT probe never switched to learning (\"Auto\") when its first frame is "
    "late (several connections); the 8 s wait counts from the notifications on.",
    "- K1-BT advertisement decoded (MAC, tip, ambient, voltage): values even "
    "without a connection; a K1 taken for an unknown device (\"Auto\") becomes a "
    "K1 again (voltage, its battery curve).",
    "- Learning of unknown devices: their own address at the start of an "
    "advertisement (whole, reversed, or split with the company id) is skipped, "
    "never taken for a value (a K1 address byte was read as 34 % battery). "
    "Devices learned before are learned again.",
    "- Probe page: protocol of a connected device (K1, iBBQ, MEATER) shown as soon "
    "as it is recognised, in any slot.",
    "- SCAN: list shown at once, listening 31 % of the time (was 10 % with no "
    "device paired); the scan goes on after a pairing, stopped only by the user "
    "(SEARCHING button, close, page left); a device already in a slot is not "
    "paired again (its connection was dropped). Slot shown: ringed in the accent "
    "color, the ring pulsing during the scan.",
    "- New probe message: recognised protocol and last frame received (live).",
    "- Probe page: K1 battery voltage next to the battery icon (was the raw value).",
    "- Probe page: detected protocol in brackets after the address.",
    "- Unknown devices: the battery is learned too (a % byte, or 16-bit millivolts), "
    "next to the temperatures; given once the learning is fixed, only when clear.",
    "- K1 probe: bytes 4-5 are the battery voltage (LTO cell, 1/100 V); charge linear "
    "from 1.79 V (0 %) to 2.71 V (100 %) (now 1.80 / 2.70 V); voltage strongly smoothed (readings far "
    "from the median dropped, means of 10+ readings, 10 min median, 20 min average); Home "
    "Assistant \"Probe N voltage\" in volts (was \"charge raw\").",
    "- Device seen as K1 but sending no K1 frame within 8 s: learned like an "
    "unknown device.",
    "- Plant sensors (Mi Flora / Flower Care) never proposed as probes.",
    "- Old Bluetooth data migration (before 1.1.105) removed.",
    "- French: \"PRÊT DANS\" (the oven) instead of \"PRÊTE DANS\".",
    "- Proposed Bluetooth device left without an answer: remembered, listed first "
    "(\"Suggested\") in the scan results of the probe page, paired with one tap.",
    "- LVGL messages logged whole (they were cut at the first parenthesis).",
    "- Main screen: the setpoint in the gauge no longer blinks.",
    "- Full code review: comments, dead code, BTHome v2 sizes, IEEE float special "
    "values, splash end, sleep on the language page.",
    "- Build without any warning: LVGL 9.6 flag functions, buffer sizes, image format "
    "of ESPHome 2026.11.",
    "- New supported Bluetooth probe in reach: proposed (ADD to a free slot / IGNORE); "
    "no answer within 15 s: not now.",
    "- Oven language also chosen in the captive portal (page switches at once).",
    "- Keyboard: AZERTY in French, QWERTY in English.",
    "- Time: 24 h in French, 12 h AM / PM in English (top bar, sleep screen, end times).",
    "- Oven name: set in Info (EDIT) or in the captive portal; shown on the boot "
    "splash and sent to Home Assistant (\"Oven name\").",
    "- RESET EVERYTHING erases all persistent data (settings, Wi-Fi networks, "
    "Bluetooth pairings and history, language, energy, autotune): like a new oven. "
    "Factory values gathered at the top of the configuration.",
    "- Main screen probe line: ambient shown as its value alone (gray); the whole "
    "probe area is one touch zone.",
    "- Fix: the sleep screen came only after a cooking had been started (after a "
    "restart the oven believed it was already asleep).",
    "- Captive portal \"GAGGENAU OVEN\" (open access point when no known network is "
    "in reach), page in the look of the boot splash; the network chosen there joins "
    "the remembered ones.",
    "- Language page at the first boot and after a factory reset.",
    "- Info: RESTART button (press twice) under RESET EVERYTHING.",
    "- Boot splash: animated Wi-Fi icon while connecting, clock while waiting for the "
    "network time (instead of the step text).",
    "- Main screen: device battery under 10 % blinks smoothly; probe line text 15 px "
    "(the Bluetooth icon was cut in French).",
    "- Code review: Wi-Fi list no longer loses a remembered network when the home "
    "network is picked; slide / fade cut short no longer ends the next one at once; "
    "fewer flash writes (energy counter, snapshots); bounded lists; Bluetooth: no "
    "memory left behind at each pairing, no overflow after 49 days; tuning values "
    "gathered at the top of the configuration. ESPHome 2026.11.2.",
    "- Tip alarm per Bluetooth device: tap the tip temperature on the probe page; two "
    "bounds, each on / off: not below / not above. When crossed: message over any page, "
    "only once the tip has been inside the range; ring repeated until the screen is "
    "touched, screen woken up. Never acts on the oven. "
    "Kept by MAC. Time to reach each bound estimated from the tip trend.",
    "- Weber iGrill (mini, 2, 3, Pulse): authentication, 4 probes, battery.",
    "- iBBQ clones sold under other names: tried when a device gives no K1 frame.",
    "- Any BLE thermometer: standard Health Thermometer / Environmental Sensing / "
    "Battery Level decoded; unknown devices: temperature fields learned by themselves "
    "from their frames (\"Auto\"), kept by MAC.",
    "- Splash sound: own volume in the Sound page (\"Startup\", test button; first "
    "value = build setting splash_volume); the chord keeps resonating while Wi-Fi is "
    "not connected, then fades out.",
    "- Status bar: dots under the Bluetooth icon, one per connected device (from 2).",
    "- Bigger probe line under the gauge (16 px text, icon and battery).",
    "- BBQ thermometers: Inkbird / iBBQ family (connection or broadcast), MEATER, "
    "Combustion Inc. Protocol of a connected device found from its services.",
    "- Plant sensors (Xiaomi Flower Care, MiBeacon): soil moisture shown.",
    "- Up to 3 Bluetooth devices (slots 1-3 at the top of the probe page).",
    "- Main screen: one line under the gauge; with several devices online, the next "
    "one scrolls in every 5 s.",
    "- Passive Bluetooth sensors recognized by themselves from their advertisements "
    "(BTHome v1/v2, pvvx, ATC1441, Xiaomi MiBeacon): temperature, humidity, battery.",
    "- Device results (battery history and state) stored by MAC address; erased when "
    "another device takes the slot.",
    "- Last known battery level shown as soon as a device is back.",
    "- Devices stay online until a set time without values (Info: 10 s to 5 min).",
    "- Battery: shown after 10 frames, never goes up, slow drop; time base = "
    "connected time (kept across power cuts and updates). Battery life smoothed.",
    "- Scan list: named devices only.",
    "- Settings menu with icons; next page button; back to the main screen after 10 s idle.",
};
static constexpr uint32_t FW_CHANGES_COUNT = sizeof(FW_CHANGES) / sizeof(FW_CHANGES[0]);
static constexpr uint32_t FW_CHANGES_SHORT = 10;   // shown first; the others on demand

// Shows the n newest entries in the release-notes box of the Info page: only
// the missing labels are created, the ones in excess are deleted. Text style
// (font, color, line spacing) is inherited from the box; texts are static (no copy).
static inline void changes_show(lv_obj_t *box, uint32_t n) {
  if (n > FW_CHANGES_COUNT) n = FW_CHANGES_COUNT;
  uint32_t have = lv_obj_get_child_count(box);
  if (have == 0) {
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(box, 3, 0);   // = text_line_space: same look as one text
  }
  for (; have > n; have--) lv_obj_delete(lv_obj_get_child(box, -1));
  for (; have < n; have++) {
    lv_obj_t *l = lv_label_create(box);
    lv_obj_set_width(l, lv_pct(100));
    lv_label_set_text_static(l, FW_CHANGES[have]);
  }
}
