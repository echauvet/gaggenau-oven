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
 6. Smoothness, 3 times each: the boot animation (replayed silently) and
    the sleep screen (clock, without dimming): frames drawn per second and,
    above all, the longest gap between two frames (a hitch / freeze).
 7. Stress test, 30 s: random pages with random transitions
    (slides of every direction, covers, fades), the sleep screen, the boot
    animation replayed, scrolls, every 0.3 to 1 s. Checked: the device keeps
    answering, back on the main page, no internal RAM lost, no error.
 8. Log: warnings and errors received during the whole run; no reboot.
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
# (The autotune and alert pages are not in the tour: they close themselves
# at once when no autotune / alert is running.)
PAGES = ["main", "menu", "settings", "sound", "theme", "powers", "probe", "info", "setpoint", "timer", "settime", "wifi"]
LIMITS = {"main/idle": (35, 20), "*/idle": (12, 8), "*/scroll": (60, 45), "snow/idle": (50, 30),
          "transitions": (60, 45)}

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
        data = json.loads(r.response_data or b"{}")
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


START_AFTER_S = 60
PILL_S = 3   # red "tap to cancel" pill shown before each measured part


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
    measurement follows, the pill is shown PILL_S seconds then hidden (it slows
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
    await show_label(dev, "PAGES AND SCROLLING", quiet=True)
    for page in PAGES:
        r = await dev.ui("page", page)
        if not r.get("ok"):
            report("FAIL", f"open {page}", "unknown page")
            continue
        await asyncio.sleep(2.5)   # transition (260 ms) out of the next 2 s window
        pages, loop, draw, s = await window(dev)
        if pages[-1] != page:
            report("FAIL", f"open {page}", f"page shown: {pages[-1]}")
            continue
        judge(f"{page}/idle", loop, draw, f"{page}: idle", base)
        # Scroll everything that scrolls, down then back up
        r = await dev.ui("scroll", "down")
        n = r.get("scrollables", 0)
        if n == 0:
            continue
        pages, loop1, draw1, _ = await window(dev, 1)
        r = await dev.ui("scroll", "up")
        pages2, loop2, draw2, _ = await window(dev, 1)
        judge(f"{page}/scroll", max(loop1, loop2), max(draw1, draw2), f"{page}: scroll ({n} container(s))", base)
    await dev.ui("page", "main")


async def actions(dev, base):
    print("5. Actions (reversible, cooking untouched)", flush=True)
    await show_label(dev, "LANGUAGE, THEME, SNOW, TRANSITIONS", quiet=True)
    await asyncio.sleep(1.5)
    # Language FR -> EN -> FR
    if "display_language" in dev.ents:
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
        was = bool(dev.states.get("christmas_snow"))
        dev.restore["christmas_snow"] = ("switch", was)
        dev.switch("christmas_snow", True)
        pages, loop, draw, _ = await window(dev)
        cooling = dev.states.get("state") == "Cooling"
        judge("snow/idle", loop, draw, "main + Christmas snow" + ("" if cooling else " (snow only falls when cooling)"), base)
        dev.switch("christmas_snow", was)
        dev.restore.pop("christmas_snow", None)
        await asyncio.sleep(1.0)
        if bool(dev.states.get("christmas_snow")) != was:
            report("FAIL", "snow restored", str(dev.states.get("christmas_snow")))
    # Burst of page transitions (load while sliding)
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
    print("6. Smoothness (boot animation and sleep screen, 3 times each)", flush=True)
    await show_label(dev, "BOOT SMOOTHNESS", quiet=True)
    for i in range(1, 4):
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
    await show_label(dev, "SLEEP SMOOTHNESS", quiet=True)
    for i in range(1, 4):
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


CRAZY_SECONDS = 30
CRAZY_PAGES = ["main", "menu", "settings", "info", "probe", "sound", "theme", "powers", "setpoint", "timer", "sleep",
               "settime", "wifi"]
CRAZY_ANIMS = ["left", "right", "top", "bottom", "over_top", "over_bottom", "out_top", "out_bottom", "fade"]
MAX_SRAM_LOSS_KB = 4


async def crazy(dev):
    import random
    print(f"7. Stress test ({CRAZY_SECONDS} s of random navigation)", flush=True)
    await show_label(dev, "STRESS MODE", quiet=True)
    await dev.ui("page", "main")
    await asyncio.sleep(2.5)
    sram0 = (await dev.stats())["sram"]
    n_logs0 = len(dev.logs)
    counts = {"go": 0, "splash": 0, "scroll": 0}
    gaps, frames = [], []
    stop = [False]

    async def sampler():   # smoothness all along
        while not stop[0]:
            await asyncio.sleep(2.2)
            try:
                st = await dev.stats()
                gaps.append(st.get("gap_max_ms", 0))
                frames.append(st.get("frame_max_ms", 0))
            except Cancelled:
                raise
            except Exception:
                pass

    task = asyncio.create_task(sampler())
    end = time.time() + CRAZY_SECONDS
    last_splash = 0.0
    try:
        while time.time() < end:
            r = random.random()
            if r < 0.08 and time.time() - last_splash > 6:
                await dev.ui("splash", "")
                last_splash = time.time()
                counts["splash"] += 1
            elif r < 0.25:
                await dev.ui("scroll", random.choice(["down", "up"]))
                counts["scroll"] += 1
            else:
                await dev.ui("go", f"{random.choice(CRAZY_PAGES)}/{random.choice(CRAZY_ANIMS)}")
                counts["go"] += 1
            await asyncio.sleep(random.uniform(0.3, 1.0))
    finally:
        stop[0] = True
        await task
    report("PASS", "stress test actions",
           f"{counts['go']} page changes, {counts['splash']} boot animations, {counts['scroll']} scrolls")
    await asyncio.sleep(6)   # last boot animation over
    await dev.ui("page", "main")
    await asyncio.sleep(4.5)   # a whole 2 s window after the slide
    st = await dev.stats()
    if st.get("page") != "main":   # window still spanning the change: once more
        await asyncio.sleep(2.2)
        st = await dev.stats()
    report("PASS" if st.get("page") == "main" else "FAIL", "back on the main page", st.get("page"))
    loss = sram0 - st["sram"]
    report("PASS" if loss <= MAX_SRAM_LOSS_KB else "WARN", "internal RAM after the stress test",
           f"{st['sram']:.1f} kB ({-loss:+.1f} kB)")
    memory_watermarks(st)   # after the stress test: the lowest points of the run
    blocks = [int(m.group(1)) for l in dev.logs[n_logs0:]
              for m in [re.search(r"lvgl took a long time for an operation \((\d+) ms\)", l)] if m]
    report("PASS" if not blocks or max(blocks) < 300 else "WARN", "longest LVGL block during the stress test",
           f"{max(blocks) if blocks else '< 50'} ms (from the log), longest frame {max(frames) if frames else 0:.0f} ms")


async def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--quick", action="store_true", help="firmware + health + entities only")
    ap.add_argument("--no-wait", action="store_true", help="no 90 s rollback watch")
    ap.add_argument("--save-baseline", action="store_true", help="store the measured loads as reference")
    a = ap.parse_args()
    t_start = time.time()

    if not await check_firmware(wait=not a.no_wait):
        return 1
    dev = Device()
    try:
        await dev.connect()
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
                # It shows before each part (show_label) and for the verdict;
                # meanwhile a touch anywhere cancels (request of 2026-12-30).
                try:
                    await screens(dev, base)
                    await actions(dev, base)
                    await smoothness(dev)
                    await crazy(dev)
                except Cancelled:
                    report("WARN", "run cancelled from the screen", "settings restored, screen left as it is")
                    dev.undo()
                finally:
                    await dev.ui("quiet", "0")
        await asyncio.sleep(1)
        print("8. Log and stability", flush=True)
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
