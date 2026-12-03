// Main changes of the current release, shown at the bottom of the Info page
// (after the errors), in English. Update at EACH release (user's request,
// 2026-12-03): newest first, short lines.
#pragma once

static const char FW_CHANGES[] =
    "- BBQ thermometers: Inkbird / iBBQ family (connection or broadcast), MEATER, "
    "Combustion Inc. Protocol of a connected device found from its services.\n"
    "- Plant sensors (Xiaomi Flower Care, MiBeacon): soil moisture shown.\n"
    "- Up to 3 Bluetooth devices (slots 1-3 at the top of the probe page).\n"
    "- Main screen: one line under the gauge; with several devices online, the next "
    "one scrolls in every 5 s.\n"
    "- Passive Bluetooth sensors recognised by themselves from their advertisements "
    "(BTHome v1/v2, pvvx, ATC1441, Xiaomi MiBeacon): temperature, humidity, battery.\n"
    "- Device results (battery history and state) stored by MAC address; erased when "
    "another device takes the slot.\n"
    "- Last known battery level shown as soon as a device is back.\n"
    "- Devices stay online until a set time without values (Info: 10 s to 5 min).\n"
    "- Battery: shown after 10 frames, never goes up, slow drop; time base = "
    "connected time (kept across power cuts and updates). Battery life smoothed.\n"
    "- Scan list: named devices only.\n"
    "- Settings menu with icons; next page button; back to the main screen after 10 s idle.";
