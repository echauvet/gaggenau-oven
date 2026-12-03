// Main changes of the current release, shown at the bottom of the Info page
// (after the errors), in English. Update at EACH release (user's request,
// 2026-12-03): newest first, short lines.
#pragma once

static const char FW_CHANGES[] =
    "- Two Bluetooth probes at once (slots 1 and 2, picked at the top of the probe page; "
    "two rows under the gauge when both are online).\n"
    "- Passive Bluetooth sensors recognised by themselves from their advertisements "
    "(BTHome v1/v2, pvvx, ATC1441, Xiaomi MiBeacon): temperature, humidity, battery, "
    "no connection needed.\n"
    "- Probes stay online until a set time without values (Info: 10 s to 5 min).\n"
    "- Probe battery: shown after 10 frames, never goes up, slow drop; time base = "
    "connected time, kept across power cuts and updates (per probe MAC).\n"
    "- Battery life smoothed; \"Estimating...\" until enough history.\n"
    "- Settings menu with icons; top bar icons open it; next page button and swipes "
    "in the settings order; back to the main screen after 10 s idle.\n"
    "- Info: CPU per task table shows every task.";
