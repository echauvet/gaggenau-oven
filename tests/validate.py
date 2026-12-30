"""Validation of the oven firmware after a change: run it after each flash.

  python -I tests/validate.py                  full run (~5 min)
  python -I tests/validate.py --no-wait        no 90 s rollback watch (firmware
                                         already known to be in place)
  python -I tests/validate.py --quick          firmware + health + entities only
  python -I tests/validate.py --save-baseline  also stores the measured loads as
                                         the new reference (perf_baseline.json)

Use the ESPHome Builder Python (aioesphomeapi):
  /c/Users/Eric/AppData/Local/io.esphome.builder/python/python.exe -I tests/validate.py

Checks, each PASS / WARN / FAIL, exit code 1 if any FAIL:
 1. Firmware: the running build (API device_info) is the one just compiled
    (build_info_data.cpp of the ESPHome build folder) and is still the same
    after ~90 s (an OTA image is only confirmed after ~1 min: a crash before
    that silently rolls back to the previous firmware).
 2. Health: free internal RAM, largest internal block, free PSRAM, Wi-Fi.
 3. Entities: the essential ones exist and have a value.
 4. Screens (needs the instrumentation package: API actions diag_ui /
    diag_stats, no Home Assistant entity): every page is opened (slide
    transition), must really be shown, its idle load is measured; every
    scrollable container is scrolled to its end and back, load measured
    while scrolling.
 5. Actions, chosen to be harmless and reversible, never touching the
    cooking (no start / stop, setpoint, timer, relays, sounds): language
    FR -> EN -> FR (relabels every page), theme changed and restored,
    Christmas snow on / off on the main screen (load measured), a burst of
    page transitions. Original language, theme and snow are restored.
 6. Coverage: every language with the texts of every page as really laid
    out (cut, out of their box, one over another), every theme, reminder
    scheduled then cancelled, commands that must be refused, repeated API
    connections, values of the entities.
 7. Smoothness, 3 times each: the boot animation (replayed silently) and
    the sleep screen (clock, without dimming): frames drawn per second and,
    above all, the longest gap between two frames (a hitch / freeze).
 8. Stress test, 3 minutes, like an impatient user: every page in a random
    order, bursts that cut the transitions, scrolls, boot animation, theme /
    language / snow changed meanwhile. Checked: every action accepted,
    longest freeze, longest frame and what led to it, settings restored, back on the main
    page, no internal RAM lost. --seed N plays a sequence again.
 9. Log: warnings and errors received during the whole run; no reboot.
While the run drives the screen, a "test running" pill is shown on it:
drag it out of the way, or tap it to cancel. The run then restores the
settings it changed (language, theme, snow), stops and leaves the screen
as it is. Otherwise the screen is left on the main page at the end.
Loads are % of one core: "loop" = ESPHome loop task (core 1), "draw" =
LVGL draw tasks (both cores). Limits below; compared with the stored
reference too (regression = more than +5 points).
"""
import argparse
import asyncio
import json
import os
import random
import re
import sys
import time

import aioesphomeapi
from aioesphomeapi import LogLevel

sys.stdout.reconfigure(encoding="utf-8")

HOST = "four-g.local"
HERE = os.path.dirname(os.path.abspath(__file__))
# (compiled on another machine: path of its copy in the BUILD_INFO variable)
BUILD_INFO = os.environ.get("BUILD_INFO",
                            r"C:\esphb\RjadVoik\build\four-g\src\esphome\core\build_info_data.cpp")
BASELINE = os.path.join(HERE, "perf_baseline.json")

MIN_FREE_SRAM_KB = 50
MIN_SRAM_BLOCK_KB = 20
MIN_FREE_PSRAM_KB = 1000
# Lowest free sizes since boot (heap watermarks): WARN under the first value,
# FAIL under the second = mem_guard.h's "low" limits (firmware/core)
MIN_SRAM_EVER_KB = (14, 12)   # 16 kB measured while a sound plays over the boot animation
MIN_PSRAM_EVER_KB = (900, 384)
MIN_WIFI_DBM = -80
REGRESSION_POINTS = 5.0

# Pages opened by the tour, and load limits (loop %, draw %):
# idle = page shown without touching it; scroll = while it scrolls (LVGL
# renders as fast as it can: high load expected, only big regressions)
# (Autotune and alert are in PANELS: they close themselves, no load measured)
PAGES = ["main", "menu", "settings", "sound", "theme", "powers", "probe", "info", "setpoint", "timer", "settime", "wifi",
         "wifipass", "lang"]
LIMITS = {"main/idle": (35, 20), "*/idle": (12, 8), "*/scroll": (60, 45), "snow/idle": (50, 30),
          "transitions": (60, 45)}

# name shown, page, command that opens it, command that closes it (diag_ui)
PANELS = [("PROBE ALARM PANEL", "probe", ("alarm", "1"), ("alarm", "0")),
          ("INFO: RELEASE NOTES", "info", ("info_changes", ""), ("info_changes", "")),
          ("INFO: LOG", "info", ("info_log", ""), ("info_log", "")),
          ("REMOTE ORDER WINDOW", "main", ("order", ""), None),
          ("AUTOTUNE PAGE", "autotune", None, None),
          ("ALERT PAGE", "alert", None, None)]

ESSENTIAL = ["temperature", "state", "setpoint", "oven", "uptime"]

results = []   # (status, check, detail)
STATE = ["unknown"]   # oven state during the run: part of the reference keys


class Cancelled(Exception):
    """The user tapped the "test running" pill on the screen."""


measured = {}  # "state:page/idle" -> {"loop": x, "draw": y}


def report(status, check, detail=""):
    results.append((status, check, detail))
    print(f"  [{status}] {check}" + (f" : {detail}" if detail else ""), flush=True)


def local_build_time():
    try:
        with open(BUILD_INFO, encoding="utf-8") as f:
            txt = f.read()
        m = re.search(r'ESPHOME_BUILD_TIME_STR\[\][^=]*=\s*"([^"]+)"', txt)
        return m.group(1) if m else None
    except OSError:
        return None


def parse_cpu(text):
    """'loopTask 19.2 (LVGL 17.8, ...) | swdraw 7.2 | swdraw 1.1 | ...' -> (loop, draw)"""
    loop = re.search(r"loopTask ([\d.]+)", text or "")
    draw = sum(float(x) for x in re.findall(r"swdraw ([\d.]+)", text or ""))
    return (float(loop.group(1)) if loop else 0.0), draw


class Device:
    def __init__(self):
        self.c = None
        self.ents = {}
        self.keys = {}
        self.states = {}
        self.services = {}
        self.logs = []
        self.restore = {}   # oid -> ("select" | "switch", original value) while changed

    async def connect(self, timeout=8):
        self.c = aioesphomeapi.APIClient(HOST, 6053, None)
        await asyncio.wait_for(self.c.connect(login=True), timeout)
        ents, services = await self.c.list_entities_services()
        self.ents = {e.object_id: e for e in ents}
        self.keys = {e.key: e.object_id for e in ents}
        self.services = {s.name: s for s in services}

        def on_state(s):
            k = self.keys.get(s.key)
            if k is not None:
                self.states[k] = getattr(s, "state", None)

        self.c.subscribe_states(on_state)

        def on_log(m):
            self.logs.append(re.sub(r"\x1b\[[0-9;]*m", "", m.message.decode("utf-8", "replace")))

        self.c.subscribe_logs(on_log, log_level=LogLevel.LOG_LEVEL_WARN)

    async def call(self, name, **args):
        r = await self.c.execute_service(self.services[name], args, return_response=True, timeout=10)
        if r is None or not r.success:
            raise RuntimeError(f"{name} failed: {r.error_message if r else 'no answer'}")
        data = json.loads(r.response_data or b"{}", strict=False)   # nonsense sent back as it is
        if data.get("cancelled"):
            raise Cancelled()
        return data

    async def stats(self):
        return await self.call("diag_stats")

    async def ui(self, cmd, arg):
        return await self.call("diag_ui", cmd=cmd, arg=arg)

    def select(self, oid, option):
        self.c.select_command(self.ents[oid].key, option)

    def switch(self, oid, on):
        self.c.switch_command(self.ents[oid].key, on)

    def undo(self):
        """Puts back every setting still changed by the run"""
        for oid, (kind, value) in list(self.restore.items()):
            if kind == "select":
                self.select(oid, value)
            else:
                self.switch(oid, value)
            print(f"   restored {oid} = {value}", flush=True)
        self.restore.clear()

    async def close(self):
        if self.c is not None:
            try:
                await self.c.disconnect()
            except Exception:
                pass


async def build_time_now():
    c = aioesphomeapi.APIClient(HOST, 6053, None)
    try:
        await asyncio.wait_for(c.connect(login=True), 6)
        i = await c.device_info()
        await c.disconnect()
        return i.compilation_time
    except Exception as e:
        return f"unreachable ({type(e).__name__})"


async def check_firmware(wait):
    print("1. Firmware", flush=True)
    local = local_build_time()
    t0 = time.time()
    running = "unreachable"
    while time.time() - t0 < 60:   # the device may still be rebooting
        running = await build_time_now()
        if not running.startswith("unreachable"):
            break
        await asyncio.sleep(3)
    if running.startswith("unreachable"):
        report("FAIL", "device reachable", running)
        return False
    if local is None:
        report("WARN", "build compared", "local build_info_data.cpp not found")
    elif running != local:
        report("FAIL", "running build = compiled build", f"running {running}, compiled {local}")
    else:
        report("PASS", "running build = compiled build", running)
    if wait:
        print("   rollback watch, 90 s...", flush=True)
        end = time.time() + 90
        while time.time() < end:
            await asyncio.sleep(10)
            now = await build_time_now()
            if not now.startswith("unreachable") and now != running:
                report("FAIL", "no rollback", f"build changed to {now} (crash -> previous firmware)")
                return True
        report("PASS", "no rollback", "same build after 90 s")
    return True


def num(dev, oid):
    try:
        return float(dev.states.get(oid))
    except (TypeError, ValueError):
        return None


def memory_watermarks(s):
    """Lowest free internal RAM / PSRAM since boot, and mem_guard's state"""
    for key, (warn, fail), label in (("sram_min", MIN_SRAM_EVER_KB, "lowest free internal RAM since boot (kB)"),
                                     ("psram_min", MIN_PSRAM_EVER_KB, "lowest free PSRAM since boot (kB)")):
        v = s.get(key)
        if v is None:
            report("WARN", label, "missing (older firmware)")
            continue
        report("PASS" if v >= warn else "WARN" if v >= fail else "FAIL", label, f"{v:.1f} (warn < {warn}, fail < {fail})")
    if s.get("mem_low"):
        report("FAIL", "memory guard", "the firmware reports low memory (mem_guard.h)")


async def check_health(dev):
    print("2. Health", flush=True)
    await show_label(dev, "HEALTH AND ENTITIES")
    i = await dev.c.device_info()
    report("PASS", "firmware version", f"{i.project_version} ({i.compilation_time})")
    await asyncio.sleep(2)
    if "diag_stats" in dev.services:
        s = await dev.stats()
        for key, lim, label in (("sram", MIN_FREE_SRAM_KB, "free internal RAM (kB)"),
                                ("sram_block", MIN_SRAM_BLOCK_KB, "largest internal RAM block (kB)"),
                                ("psram", MIN_FREE_PSRAM_KB, "free PSRAM (kB)")):
            v = s.get(key)
            shown = f"{v:.1f}" if v is not None else "missing"
            report("PASS" if v is not None and v >= lim else "FAIL", label, f"{shown} (min {lim})")
        memory_watermarks(s)
    else:
        report("WARN", "RAM", "instrumentation package off: not measured")
    w = num(dev, "wi-fi_signal")
    if w is not None:
        report("PASS" if w >= MIN_WIFI_DBM else "WARN", "Wi-Fi signal (dBm)", f"{w:.0f}")


def check_entities(dev):
    print("3. Entities", flush=True)
    for oid in ESSENTIAL:
        if oid not in dev.ents:
            report("FAIL", f"entity {oid}", "missing")
        elif dev.states.get(oid) is None:
            report("WARN", f"entity {oid}", "no state")
        else:
            report("PASS", f"entity {oid}", str(dev.states.get(oid)))


async def wait_state(dev, oid, value, timeout=6.0):
    """Waits until an entity reports `value` (selects are polled every 2 s)"""
    end = time.time() + timeout
    while time.time() < end:
        if dev.states.get(oid) == value:
            return True
        await asyncio.sleep(0.3)
    return dev.states.get(oid) == value


COOKING = ["oven", "setpoint", "grill", "bottom_heat"]   # must be the same after the run
START_AFTER_S = 60
PILL_S = 1   # nature of the test shown before each one (user's request, 2026-12-30)


async def wait_start(dev):
    """Blue pill on the screen: the user starts the run with a tap, or it
    starts by itself after START_AFTER_S seconds"""
    if "diag_ui" not in dev.services:
        return
    print(f"   waiting for a tap on the screen pill (auto start in {START_AFTER_S} s)...", flush=True)
    t0 = time.time()
    while time.time() - t0 < START_AFTER_S + 15:
        r = await dev.call("diag_ui", cmd="arm", arg=str(START_AFTER_S))
        if r.get("go"):
            how = "tapped" if time.time() - t0 < START_AFTER_S - 1 else "automatic"
            print(f"   started ({how}, after {time.time() - t0:.0f} s)", flush=True)
            return
        await asyncio.sleep(1)


async def show_label(dev, text, quiet=False):
    """Nature of the test in progress, shown on the screen's pill. quiet: a
    measurement follows, the pill is shown PILL_S second then hidden (it slows
    the animations down); a touch anywhere then cancels (diag_pill.h)"""
    if "diag_ui" in dev.services:
        await dev.ui("quiet", "0")
        await dev.ui("label", text)
        if quiet:
            await asyncio.sleep(PILL_S)
            await dev.ui("quiet", "1")


def limit(key):
    return LIMITS.get(key) or LIMITS.get("*/" + key.split("/")[1]) or (100, 100)


def judge(key, loop, draw, label, base):
    ref = f"{STATE[0]}:{key}"   # e.g. "cooking:main/idle"
    measured[ref] = {"loop": round(loop, 1), "draw": round(draw, 1)}
    lim_loop, lim_draw = limit(key)
    status = "PASS" if loop <= lim_loop and draw <= lim_draw else "FAIL"
    detail = f"loop {loop:.1f} % (max {lim_loop}), draw {draw:.1f} % (max {lim_draw})"
    if ref in base:
        dl, dd = loop - base[ref]["loop"], draw - base[ref]["draw"]
        detail += f", vs reference {dl:+.1f} / {dd:+.1f}"
        if status == "PASS" and (dl > REGRESSION_POINTS or dd > REGRESSION_POINTS):
            status, detail = "WARN", detail + " (regression)"
    report(status, label, detail)


async def window(dev, n=2):
    """n consecutive 2 s measurement windows: (pages seen, mean loop, mean draw, last stats)"""
    pages, loops, draws, s = [], [], [], {}
    for _ in range(n):
        await asyncio.sleep(2.2)
        s = await dev.stats()
        lo, dr = parse_cpu(s.get("cpu"))
        pages.append(s.get("page"))
        loops.append(lo)
        draws.append(dr)
    return pages, sum(loops) / n, sum(draws) / n, s


async def screens(dev, base):
    print("4. Screens (open, idle load, scroll)", flush=True)
    for page in PAGES:
        await show_label(dev, f"PAGE {page.upper()}: LOAD", quiet=True)
        r = await dev.ui("go", page + "/left")
        if not r.get("ok"):
            report("FAIL", f"open {page}", "unknown page")
            continue
        await asyncio.sleep(2.5)   # transition (260 ms) out of the next 2 s window
        pages, loop, draw, s = await window(dev)
        if pages[-1] != page:
            report("FAIL", f"open {page}", f"page shown: {pages[-1]}")
            continue
        judge(f"{page}/idle", loop, draw, f"{page}: idle", base)
        # Rollers (timer, clock) kept turning during the measurement
        if (await dev.ui("roll", "0")).get("rollers", 0):
            await show_label(dev, f"PAGE {page.upper()}: ROLLERS", quiet=True)

            async def turning():
                for k in range(14):
                    await dev.ui("roll", "4" if k % 2 == 0 else "-4")
                    await asyncio.sleep(0.3)

            turns = asyncio.create_task(turning())
            _, loop, draw, _ = await window(dev, 1)
            await turns
            judge(f"{page}/scroll", loop, draw, f"{page}: rollers turning", base)
        # Scroll everything that scrolls, down then back up ("0": to the top,
        # nothing moves, only counts what can scroll)
        if (await dev.ui("scroll", "0")).get("scrollables", 0) == 0:
            continue
        await show_label(dev, f"PAGE {page.upper()}: SCROLLING", quiet=True)
        await asyncio.sleep(1)   # button out of the measurement window
        n = (await dev.ui("scroll", "down")).get("scrollables", 0)
        pages, loop1, draw1, _ = await window(dev, 1)
        r = await dev.ui("scroll", "up")
        pages2, loop2, draw2, _ = await window(dev, 1)
        judge(f"{page}/scroll", max(loop1, loop2), max(draw1, draw2), f"{page}: scroll ({n} container(s))", base)
    # What opens over or inside a page: panels, folded lists, windows, and the
    # pages that close themselves when they have nothing to say
    for name, page, opening, closing in PANELS:
        await show_label(dev, name, quiet=True)
        ok = (await dev.ui("go", page + "/fade")).get("ok")
        await asyncio.sleep(1.2)
        if opening:
            ok = (await dev.ui(*opening)).get("ok") and ok
            await asyncio.sleep(1.5)
        if name.startswith("INFO"):
            await dev.ui("scroll", "down")
            await asyncio.sleep(1.5)
            await dev.ui("scroll", "up")
            await asyncio.sleep(1)
        if closing:
            await dev.ui(*closing)
        report("PASS" if ok else "FAIL", f"opened: {name.lower()}")
    await dev.ui("page", "main")


async def actions(dev, base):
    print("5. Actions (reversible, cooking untouched)", flush=True)
    # Language FR -> EN -> FR
    if "display_language" in dev.ents:
        await show_label(dev, "LANGUAGE CHANGE", quiet=True)
        opts = list(dev.ents["display_language"].options)
        cur = dev.states.get("display_language")
        other = next((o for o in opts if o != cur), None)
        if cur and other:
            n_logs = len(dev.logs)
            dev.restore["display_language"] = ("select", cur)
            dev.select("display_language", other)
            await dev.stats()   # cancellation check
            ok1 = await wait_state(dev, "display_language", other)
            dev.select("display_language", cur)
            ok2 = await wait_state(dev, "display_language", cur)
            dev.restore.pop("display_language", None)
            report("PASS" if ok1 and ok2 else "FAIL", "language switched and restored",
                   f"{cur} -> {other} -> {dev.states.get('display_language')}")
            if len(dev.logs) > n_logs:
                report("WARN", "log during the language switch", dev.logs[-1][:150])
    # Theme: another one, then back
    if "theme" in dev.ents:
        await show_label(dev, "THEME CHANGE", quiet=True)
        opts = list(dev.ents["theme"].options)
        cur = dev.states.get("theme")
        other = next((o for o in opts if o != cur), None)
        if cur and other:
            dev.restore["theme"] = ("select", cur)
            dev.select("theme", other)
            await dev.stats()   # cancellation check
            ok1 = await wait_state(dev, "theme", other)
            dev.select("theme", cur)
            ok2 = await wait_state(dev, "theme", cur)
            dev.restore.pop("theme", None)
            report("PASS" if ok1 and ok2 else "FAIL", "theme changed and restored",
                   f"{cur} -> {other} -> {dev.states.get('theme')}")
    # Christmas snow on the main screen: load measured, then restored
    if "christmas_snow" in dev.ents:
        await show_label(dev, "CHRISTMAS SNOW", quiet=True)
        was = bool(dev.states.get("christmas_snow"))
        dev.restore["christmas_snow"] = ("switch", was)
        dev.switch("christmas_snow", True)
        await dev.ui("cooling", "1")   # snow and fan icons as while cooling
        await asyncio.sleep(1)   # button out of the measurement window
        pages, loop, draw, _ = await window(dev)
        await dev.ui("cooling", "0")
        judge("snow/idle", loop, draw, "main + Christmas snow, cooling", base)
        dev.switch("christmas_snow", was)
        dev.restore.pop("christmas_snow", None)
        await asyncio.sleep(1.0)
        if bool(dev.states.get("christmas_snow")) != was:
            report("FAIL", "snow restored", str(dev.states.get("christmas_snow")))
    # Burst of page transitions (load while sliding)
    await show_label(dev, "PAGE TRANSITIONS", quiet=True)
    loops, draws = [], []
    for i in range(6):
        await dev.ui("page", "settings" if i % 2 == 0 else "main")
        await asyncio.sleep(0.7)
    await asyncio.sleep(0.5)
    s = await dev.stats()
    lo, dr = parse_cpu(s.get("cpu"))
    judge("transitions", lo, dr, "6 page transitions", base)
    await dev.ui("page", "main")


# Smoothness limits: min frames/s, max gap between two frames (ms).
# Sleep screen: the second hand slides 0.9 s out of each second, hence a
# natural ~100 ms pause every second.
# Boot animation: measured over its animated part only (see smoothness()):
# 23-24 frames/s, gaps <= 52 ms, frames <= 34 ms (1.2.57).
SMOOTH = {"splash": (20, 100), "sleep": (15, 200)}


async def smooth_windows(dev, n):
    """n measurement windows: (min fps, max frame ms, max gap ms, mean loop %, mean draw %)"""
    fps, fmax, gmax, loops, draws = [], [], [], [], []
    for _ in range(n):
        await asyncio.sleep(2.2)
        s = await dev.stats()
        fps.append(s.get("fps", 0))
        fmax.append(s.get("frame_max_ms", 0))
        gmax.append(s.get("gap_max_ms", 0))
        lo, dr = parse_cpu(s.get("cpu"))
        loops.append(lo)
        draws.append(dr)
    return min(fps), max(fmax), max(gmax), sum(loops) / n, sum(draws) / n


def judge_smooth(kind, i, fps, fmax, gmax, loop, draw):
    min_fps, max_gap = SMOOTH[kind]
    status = "PASS" if fps >= min_fps and gmax <= max_gap else ("WARN" if gmax <= 2 * max_gap else "FAIL")
    report(status, f"{kind} smoothness #{i}",
           f"{fps:.0f} frames/s (min {min_fps}), longest frame {fmax:.0f} ms, "
           f"longest gap {gmax:.0f} ms (max {max_gap}), loop {loop:.0f} % + draw {draw:.0f} %")
    measured[f"{STATE[0]}:{kind}/smooth#{i}"] = {"loop": round(loop, 1), "draw": round(draw, 1),
                                                   "fps": round(fps, 1), "gap_ms": round(gmax, 1)}


async def smoothness(dev):
    print("7. Smoothness (boot animation and sleep screen, 3 times each)", flush=True)
    for i in range(1, 4):
        await show_label(dev, f"BOOT ANIMATION {i}/3", quiet=True)
        r = await dev.ui("splash", "")
        if not r.get("ok"):
            report("WARN", "boot animation", "not replayed (disabled, or still running)")
            break
        # Measured exactly over the animated part (splash.h run(): logo from
        # 0.25 s, last fade over at 2.9 s); still afterwards until 4 s, where
        # the page under it may refresh (clock): no false gap counted
        await asyncio.sleep(0.3)
        await dev.ui("mark", "")
        await asyncio.sleep(2.5)
        st = await dev.stats()
        lo, dr = parse_cpu(st.get("cpu"))
        judge_smooth("splash", i, st.get("m_fps", 0), st.get("m_frame_max_ms", 0), st.get("m_gap_max_ms", 0), lo, dr)
        await asyncio.sleep(4.6)   # end of the animation and of its sound
    for i in range(1, 4):
        await show_label(dev, f"SLEEP SCREEN {i}/3", quiet=True)
        await dev.ui("sleep_screen", "")
        await asyncio.sleep(1.0)   # backlight fade over
        # The seconds bar sweeps for 900 ms each second but jumps back to 0
        # without animation at the minute change: about 1 s with nothing to
        # draw, not a hitch. The 4.4 s window is kept clear of it (both
        # clocks on NTP).
        s = time.time() % 60
        if s > 54:
            await asyncio.sleep(61 - s)
        await dev.ui("mark", "")
        await asyncio.sleep(4.4)
        st = await dev.stats()
        lo, dr = parse_cpu(st.get("cpu"))
        judge_smooth("sleep", i, st.get("m_fps", 0), st.get("m_frame_max_ms", 0), st.get("m_gap_max_ms", 0), lo, dr)
        await dev.ui("go", "main/fade")   # like a real wake-up: fade
        await asyncio.sleep(1.0)


# Pages whose texts are checked in every language (their texts are ours: not
# the Wi-Fi and probe lists, which show names of devices)
LAYOUT_PAGES = ["main", "menu", "settings", "sound", "theme", "powers", "info", "setpoint", "timer", "settime", "probe",
                "wifi", "wifipass"]
API_LOOPS = 8


async def coverage(dev):
    print("6. Coverage (languages, texts, themes, reminder, refusals, connections)", flush=True)
    # Every language: texts of every page
    if "display_language" in dev.ents:
        opts = list(dev.ents["display_language"].options)
        cur = dev.states.get("display_language")
        dev.restore["display_language"] = ("select", cur)
        bad, texts, missed = {}, 0, []
        for lang in [o for o in opts if o != cur] + [cur]:   # ends on the original one
            await show_label(dev, f"TEXTS: {opts.index(lang) + 1}/{len(opts)}", quiet=True)
            dev.select("display_language", lang)
            if not await wait_state(dev, "display_language", lang):
                missed.append(lang)
            for page in LAYOUT_PAGES:
                await dev.ui("go", page + "/none")
                await asyncio.sleep(0.35)
                r = await dev.ui("layout", "")
                texts += r.get("labels", 0)
                for i in r.get("issues", []):
                    bad.setdefault(f"{page}: {i}", []).append(lang)
        if not missed:
            dev.restore.pop("display_language", None)
        report("FAIL" if missed else "PASS", f"{len(opts)} languages selected and restored", ", ".join(missed))
        report("WARN" if bad else "PASS", "texts cut, out of their box or overlapping", f"{len(bad)} of {texts} checked")
        for k, langs in list(bad.items())[:20]:
            print(f"      {k}  [{', '.join(langs)}]", flush=True)
    # Every theme
    if "theme" in dev.ents:
        await show_label(dev, "ALL THEMES", quiet=True)
        await dev.ui("go", "main/none")
        cur = dev.states.get("theme")
        dev.restore["theme"] = ("select", cur)
        opts = list(dev.ents["theme"].options)
        missed = []
        for th in [o for o in opts if o != cur] + [cur]:
            dev.select("theme", th)
            if not await wait_state(dev, "theme", th):
                missed.append(th)
        if not missed:
            dev.restore.pop("theme", None)
        report("FAIL" if missed else "PASS", f"{len(opts)} themes selected and restored", ", ".join(missed))
    # Reminder: scheduled in 1 h, cancelled (never rings). Only without a
    # reminder of the user: cancelling drops them all
    if "notify" in dev.services and "notify_cancel" in dev.services:
        await show_label(dev, "REMINDER", quiet=True)
        r0 = await dev.call("notify", message="", delay_s=3600)   # empty: refused, tells what is pending
        if r0.get("pending"):
            report("PASS", "reminder", f"not tested: {r0['pending']} pending reminder(s) left alone")
        else:
            r1 = await dev.call("notify", message="Test reminder", delay_s=3600)
            await dev.c.execute_service(dev.services["notify_cancel"], {})
            await asyncio.sleep(0.5)
            r2 = await dev.call("notify", message="", delay_s=3600)
            good = not r0.get("ok") and r1.get("ok") and r1.get("pending") == 1 and r2.get("pending") == 0
            report("PASS" if good else "FAIL", "reminder scheduled then cancelled, empty one refused", "" if good else f"{r0} {r1} {r2}")
    # Wheels turned as with the finger; the pages are left without OK: nothing is set
    await show_label(dev, "CLOCK AND TIMER WHEELS", quiet=True)
    bad = []
    if (await dev.ui("go", "settime/none")).get("ok"):
        await asyncio.sleep(1)

        async def date(d, mo, y, want):
            for step in ("0:0", f"2:{y - 2024}", f"1:{mo - 1}", f"0:{d - 1}"):
                r = await dev.ui("wheel", step)
            if r["rows"][0] + 1 != want or str(y) not in r["text"] or str(want) not in r["text"]:
                bad.append(f"{d}/{mo}/{y}: {r['rows']} {r['text']}")

        for case in ((31, 1, 2027, 31), (31, 2, 2027, 28), (31, 2, 2028, 29), (31, 4, 2027, 30), (29, 2, 2099, 28),
                     (1, 1, 2024, 1), (31, 12, 2099, 31)):
            await date(*case)
        # The month changed under the 31st: the day follows
        for step in ("1:0", "0:30", "2:3", "1:1"):
            r = await dev.ui("wheel", step)
        if r["rows"][0] != 27:
            bad.append(f"31 January then February 2027: day {r['rows'][0] + 1}")
        for step, k, want in (("3:23", 3, 23), ("3:0", 3, 0), ("4:59", 4, 59), ("4:0", 4, 0)):
            r = await dev.ui("wheel", step)
            if r["rows"][k] != want:
                bad.append(f"wheel {step}: {r['rows']}")
    if (await dev.ui("go", "timer/none")).get("ok"):
        await asyncio.sleep(1)
        texts = set()
        for h, m in ((0, 0), (0, 1), (0, 59), (1, 0), (4, 59)):
            await dev.ui("wheel", f"0:{h}")
            r = await dev.ui("wheel", f"1:{m}")
            texts.add(r["text"])
            if r["rows"] != [h, m]:
                bad.append(f"timer {h}:{m:02d}: {r['rows']}")
        if len(texts) != 5:
            bad.append(f"timer summaries: {sorted(texts)}")
    await dev.ui("go", "main/none")
    report("FAIL" if bad else "PASS", "clock and timer wheels (short months, leap years, limits)", "; ".join(bad[:4]))
    # Commands that must be refused, without harm
    await show_label(dev, "INVALID COMMANDS", quiet=True)
    wrong = [("go", "nowhere/left"), ("page", "nowhere"), ("page", ""), ("nothing", "at all"), ("go", "x" * 600)]
    taken = [c for c, a in wrong if (await dev.ui(c, a)).get("ok")]
    report("FAIL" if taken else "PASS", f"{len(wrong)} invalid commands refused", ", ".join(taken))
    # API sessions opened and closed: nothing left behind
    await show_label(dev, "CONNECTIONS", quiet=True)
    await dev.ui("go", "main/none")
    await asyncio.sleep(2.5)
    ram0 = (await dev.stats())["sram"]
    failed, slowest = 0, 0.0
    for _ in range(API_LOOPS):
        t = time.time()
        c = aioesphomeapi.APIClient(HOST, 6053, None)
        try:
            await asyncio.wait_for(c.connect(login=True), 8)
            await c.list_entities_services()
            slowest = max(slowest, time.time() - t)
        except Exception:
            failed += 1
        finally:
            try:
                await c.disconnect()
            except Exception:
                pass
        await dev.stats()   # cancellation, main session alive
    await asyncio.sleep(2.5)
    ram1 = (await dev.stats())["sram"]
    report("FAIL" if failed else "PASS", f"{API_LOOPS} API connections", f"{failed} failed, slowest {slowest:.1f} s")
    report("PASS" if ram0 - ram1 <= MAX_SRAM_LOSS_KB else "WARN", "internal RAM after the connections", f"{ram1:.1f} kB ({ram1 - ram0:+.1f} kB)")
    # Values that make sense
    odd = []
    t, sp = num(dev, "temperature"), num(dev, "setpoint")
    if t is None or not -20 <= t <= 330:
        odd.append(f"temperature {t}")
    e = dev.ents.get("setpoint")
    if e is not None and hasattr(e, "min_value") and (sp is None or not e.min_value <= sp <= e.max_value):
        odd.append(f"setpoint {sp}")
    report("FAIL" if odd else "PASS", "values of the entities within their limits", ", ".join(odd))


CRAZY_SECONDS = 180   # 3 minutes (user's request, 2026-12-30); --stress N for another duration
CRAZY_CHANGE_S = 12   # one setting changed that often
CRAZY_PAGES = ["main", "menu", "settings", "info", "probe", "sound", "theme", "powers", "setpoint", "timer", "sleep",
               "settime", "wifi", "lang"]
CRAZY_ANIMS = ["left", "right", "top", "bottom", "over_top", "over_bottom", "out_top", "out_bottom", "fade", "none"]
CRAZY_SETTINGS = ["theme", "display_language", "christmas_snow"]   # changed while the pages move
MAX_SRAM_LOSS_KB = 4
MAX_CRAZY_BLOCK_MS = 300   # main loop held longer than this: WARN


async def crazy(dev, seed, seconds):
    """Impatient user: every page at least once in a random order, bursts of
    page changes that cut the transitions, scrolls on moving pages, boot
    animation, settings changed meanwhile, wheels spun, windows and panels
    opened over anything, several orders at the same time, nonsense, other
    Home Assistant sessions coming and going. Same seed = same sequence"""
    rnd = random.Random(seed)
    print(f"8. Stress test ({seconds} s of random actions, --seed {seed} plays them again)", flush=True)
    await dev.ui("page", "main")
    await show_label(dev, "STRESS TEST", quiet=True)
    await asyncio.sleep(2.5)
    sram0 = (await dev.stats())["sram"]
    n_logs0 = len(dev.logs)
    counts = {"pages": 0, "bursts": 0, "scrolls": 0, "boot animations": 0, "settings": 0, "wheels": 0,
              "windows": 0, "orders at once": 0, "nonsense": 0, "sessions": 0}
    trail, refused = [], []        # last actions; actions the oven did not accept
    worst = {"frame": (0, ""), "sram": (1e9, "")}
    slowest = (0.0, "")            # longest answer of the oven
    deck = []

    async def act(cmd, arg=""):
        nonlocal slowest
        trail.append(f"{cmd} {arg}".strip())
        t = time.time()
        r = await dev.ui(cmd, arg)
        dt = time.time() - t
        if dt > slowest[0]:
            slowest = (dt, trail[-1])
        if not r.get("ok"):
            refused.append(trail[-1])

    async def go():
        nonlocal deck
        if not deck:   # every page once before any comes back
            deck = CRAZY_PAGES[:]
            rnd.shuffle(deck)
        await act("go", f"{deck.pop()}/{rnd.choice(CRAZY_ANIMS)}")
        counts["pages"] += 1

    async def wheels():            # spun again before they stop
        await act("go", f"{rnd.choice(['settime', 'timer'])}/{rnd.choice(CRAZY_ANIMS)}")
        for _ in range(rnd.randint(3, 10)):
            await act("roll", str(rnd.randint(-40, 40)))
            await asyncio.sleep(rnd.uniform(0.0, 0.12))
        counts["wheels"] += 1

    async def window():            # over whatever page is there, even moving
        cmd, arg = rnd.choice([("order", ""), ("info_log", ""), ("info_changes", ""), ("alarm", "1"), ("alarm", "0"),
                               ("cooling", "1"), ("cooling", "0")])
        await act(cmd, arg)
        counts["windows"] += 1

    async def at_once():           # three orders sent together
        orders = [("go", f"{rnd.choice(CRAZY_PAGES)}/{rnd.choice(CRAZY_ANIMS)}") for _ in range(2)]
        orders.append(("scroll", rnd.choice(["down", "up"])))
        await asyncio.gather(*(act(c, a) for c, a in orders))
        counts["orders at once"] += 1

    async def nonsense():          # refused, whatever is going on
        cmd, arg = rnd.choice([("go", "x" * rnd.randint(1, 900)), ("page", ""), ("wheel", "99:99999"),
                               ("".join(chr(rnd.randint(32, 0x24F)) for _ in range(rnd.randint(1, 60))), "\x01%s%n")])
        r = await dev.ui(cmd, arg)
        if r.get("ok") and cmd != "wheel":
            refused.append(f"accepted: {cmd[:20]!r}")
        counts["nonsense"] += 1

    async def session():           # another client, cut without a goodbye half of the time
        c = aioesphomeapi.APIClient(HOST, 6053, None)
        try:
            await asyncio.wait_for(c.connect(login=True), 10)
            await c.list_entities_services()
            await c.disconnect(force=rnd_s.random() < 0.5)
            counts["sessions"] += 1
        except Exception as e:
            lost.append(type(e).__name__)

    rnd_s = random.Random(seed + 1)   # sessions run beside the sequence: their own draw
    lost, others = [], set()

    async def sample():
        st = await dev.stats()
        last = " > ".join(trail[-4:])
        if st.get("frame_max_ms", 0) > worst["frame"][0]:
            worst["frame"] = (st["frame_max_ms"], last)
        if st["sram"] < worst["sram"][0]:
            worst["sram"] = (st["sram"], last)

    # Original settings, put back at the end (or by undo() if cancelled)
    todo = [o for o in CRAZY_SETTINGS if o in dev.ents and dev.states.get(o) is not None]
    before = {o: dev.states[o] for o in todo}
    for o in todo:
        dev.restore[o] = ("switch" if o == "christmas_snow" else "select", before[o])
    now = dict(before)
    rnd.shuffle(todo)
    start = time.time()
    next_change = start + min(CRAZY_CHANGE_S, seconds / 4)
    next_sample, next_note, last_splash = start + 2.2, start + 60, 0.0
    while time.time() - start < seconds:
        if time.time() > next_note:   # a sign of life every minute, RAM drift visible
            next_note += 60
            print(f"   {time.time() - start:.0f} s: {sum(counts.values())} actions, lowest RAM seen {worst['sram'][0]:.1f} kB",
                  flush=True)
        if todo and time.time() > next_change:
            next_change = time.time() + min(CRAZY_CHANGE_S, seconds / 4)
            o = todo.pop(0)
            todo.append(o)         # each in turn
            await go()             # in the middle of a transition
            if o == "christmas_snow":
                now[o] = not now[o]
                dev.switch(o, now[o])
            else:
                now[o] = rnd.choice([x for x in dev.ents[o].options if x != now[o]])
                dev.select(o, now[o])
            trail.append(f"change {o}")
            counts["settings"] += 1
        r = rnd.random()
        if r < 0.05 and time.time() - last_splash > 12:
            await act("splash")
            last_splash = time.time()
            counts["boot animations"] += 1
        elif r < 0.18:             # scroll, sometimes cut by the opposite one
            await act("scroll", rnd.choice(["down", "up"]))
            if rnd.random() < 0.6:
                await asyncio.sleep(0.08)
                await act("scroll", rnd.choice(["down", "up"]))
            counts["scrolls"] += 1
        elif r < 0.45:             # burst: the previous transition is not over
            for _ in range(rnd.randint(5, 15)):
                await go()
                await asyncio.sleep(rnd.uniform(0.0, 0.04))
            counts["bursts"] += 1
        elif r < 0.55:
            await wheels()
        elif r < 0.67:
            await window()
        elif r < 0.77:
            await at_once()
        elif r < 0.82:
            await nonsense()
        elif r < 0.86 and len(others) < 2:
            t = asyncio.create_task(session())
            others.add(t)
            t.add_done_callback(others.discard)
        else:
            await go()
        if time.time() > next_sample:
            await sample()
            next_sample = time.time() + 2.2
        await asyncio.sleep(rnd.uniform(0.0, 0.15))
    if others:
        await asyncio.wait(others)
    await dev.ui("cooling", "0")
    await dev.ui("alarm", "0")
    report("WARN" if lost else "PASS", "other sessions during the stress test", f"{counts['sessions']} opened, {len(lost)} lost {lost[:3]}")
    report("FAIL" if refused else "PASS", "stress test actions",
           ", ".join(f"{v} {k}" for k, v in counts.items()) + (f"; refused: {refused[:5]}" if refused else ""))

    for o, v in before.items():
        (dev.switch if o == "christmas_snow" else dev.select)(o, v)
    back = [await wait_state(dev, o, v) for o, v in before.items()]
    if all(back):
        for o in before:
            dev.restore.pop(o, None)
    report("PASS" if all(back) else "FAIL", "settings restored", ", ".join(f"{o} = {dev.states.get(o)}" for o in before))
    await asyncio.sleep(max(0.0, 6 - (time.time() - last_splash)))   # last boot animation over
    await dev.ui("page", "main")
    await asyncio.sleep(4.5)   # a whole 2 s window after the slide
    st = await dev.stats()
    if st.get("page") != "main":   # window still spanning the change: once more
        await asyncio.sleep(2.2)
        st = await dev.stats()
    report("PASS" if st.get("page") == "main" else "FAIL", "back on the main page", st.get("page"))
    loss = sram0 - st["sram"]
    report("PASS" if loss <= MAX_SRAM_LOSS_KB else "WARN", "internal RAM after the stress test",
           f"{st['sram']:.1f} kB ({-loss:+.1f} kB), lowest seen {worst['sram'][0]:.1f} kB")
    memory_watermarks(st)   # after the stress test: the lowest points of the run
    report("PASS" if slowest[0] < 2 else "WARN", "slowest answer during the stress test",
           f"{slowest[0] * 1000:.0f} ms: {slowest[1]}")
    # Real freezes: a component holding the main loop. The time between two
    # frames is no measure here: a still page has nothing to draw
    blocks = [(int(m.group(2)), m.group(1)) for l in dev.logs[n_logs0:]
              for m in [re.search(r"(\w+) took a long time for an operation \((\d+) ms\)", l)] if m]
    ms, who = max(blocks, default=(0, ""))
    frame, where = worst["frame"]
    report("PASS" if ms < MAX_CRAZY_BLOCK_MS else "WARN", "longest freeze during the stress test",
           (f"{ms} ms ({who})" if blocks else "< 50 ms") + f" (max {MAX_CRAZY_BLOCK_MS}); longest frame {frame:.0f} ms after: {where}")


async def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--quick", action="store_true", help="firmware + health + entities only")
    ap.add_argument("--no-wait", action="store_true", help="no 90 s rollback watch")
    ap.add_argument("--save-baseline", action="store_true", help="store the measured loads as reference")
    ap.add_argument("--stress", type=int, default=CRAZY_SECONDS, help="duration of the stress test (s)")
    ap.add_argument("--seed", type=int, default=random.randrange(10000), help="stress test: sequence to play again")
    ap.add_argument("--only-stress", action="store_true", help="stress test and log only, on the firmware in place")
    a = ap.parse_args()
    t_start = time.time()

    if not a.only_stress and not await check_firmware(wait=not a.no_wait):
        return 1
    dev = Device()
    try:
        await dev.connect()
        for _ in range(20):   # first states received
            if all(dev.states.get(o) is not None for o in COOKING if o in dev.ents):
                break
            await asyncio.sleep(0.25)
        cooking0 = {o: dev.states.get(o) for o in COOKING}   # before anybody touches the screen
        await wait_start(dev)
        i0 = await dev.stats() if "diag_stats" in dev.services else {}
        await check_health(dev)
        check_entities(dev)
        STATE[0] = str(dev.states.get("state") or "unknown").lower()
        print(f"   oven state: {STATE[0]} (reference loads are kept per state)", flush=True)
        if not a.quick:
            if "diag_ui" not in dev.services:
                report("WARN", "screens / actions", "instrumentation package off: skipped")
            else:
                base = {}
                if os.path.exists(BASELINE):
                    with open(BASELINE, encoding="utf-8") as f:
                        base = json.load(f).get("loads", {})
                # No pill on the screen while loads and smoothness are measured
                # (user's request, 2026-12-15): over an animation it makes the
                # frames up to three times longer (boot animation, 1.2.54).
                # It shows 1 s before each test (show_label) and for the verdict;
                # meanwhile a touch anywhere cancels (request of 2026-12-30).
                try:
                    if not a.only_stress:
                        await screens(dev, base)
                        await actions(dev, base)
                        await coverage(dev)
                        await smoothness(dev)
                    await crazy(dev, a.seed, a.stress)
                except Cancelled:
                    report("WARN", "run cancelled from the screen", "settings restored, screen left as it is")
                    dev.undo()
                finally:
                    await dev.ui("quiet", "0")
        await asyncio.sleep(1)
        print("9. Log and stability", flush=True)
        # The tests never touch the cooking: a change comes from somebody, from
        # the end of the timer... or from a bug
        moved = [f"{o}: {v} -> {dev.states.get(o)}" for o, v in cooking0.items() if dev.states.get(o) != v]
        report("WARN" if moved else "PASS", "cooking unchanged by the run", ", ".join(moved))
        errs = [l for l in dev.logs if "[E]" in l]
        warns = [l for l in dev.logs if "[W]" in l]
        report("FAIL" if errs else "PASS", "no error in the log", f"{len(errs)} error(s)" if errs else "")
        for l in errs[:8]:
            print("      " + l[:200])
        if warns:
            report("WARN", "warnings in the log", f"{len(warns)}")
            for l in warns[:8]:
                print("      " + l[:200])
        i1 = None
        if i0:
            try:
                i1 = await dev.stats()
            except Cancelled:
                pass
        if i0 and i1:
            report("PASS" if i1["uptime"] >= i0["uptime"] else "FAIL", "no reboot during the run",
                   f"uptime {i0['uptime']} -> {i1['uptime']} s")
        if a.save_baseline and measured:
            i = await dev.c.device_info()
            loads = {}
            if os.path.exists(BASELINE):
                with open(BASELINE, encoding="utf-8") as f:
                    loads = json.load(f).get("loads", {})
            loads.update(measured)
            with open(BASELINE, "w", encoding="utf-8") as f:
                json.dump({"version": i.project_version, "build": i.compilation_time,
                           "saved": time.strftime("%Y-%m-%d %H:%M"), "loads": loads},
                          f, indent=2, sort_keys=True)
            print(f"   reference saved: {BASELINE}")
    except Exception as e:
        report("FAIL", "API session", f"{type(e).__name__}: {e}")
        dev.undo()
    n_fail = sum(1 for r in results if r[0] == "FAIL")
    n_warn = sum(1 for r in results if r[0] == "WARN")
    verdict = "FAIL" if n_fail else ("PASS with warnings" if n_warn else "PASS")
    # Verdict on the screen: the pill turns green / orange / red until tapped
    try:
        if "diag_ui" in dev.services and not a.quick:
            await dev.ui("done", "fail" if n_fail else ("warn" if n_warn else "pass"))
    except Exception:
        pass   # cancelled from the pill, or connection lost
    await dev.close()
    print(f"\nVERDICT: {verdict}  ({n_fail} fail, {n_warn} warn, {time.time() - t_start:.0f} s)")
    return 1 if n_fail else 0


if __name__ == "__main__":
    sys.exit(asyncio.run(main()))
