"""Screenshots of the oven's screens, in one or more languages.

Needs an instrumented build (diag_ui action: page change, screen capture,
quiet mode). The language in use is restored at the end.

The screen always tells that a test runs: blue pill first (tap to start, or
automatic after START_AFTER_S), then the red "TAP TO CANCEL" pill, hidden only
for the instant of each picture. A tap on it stops everything.

    python tests/screenshots.py OUT_DIR [lang ...] [--pages main,probe] [--host four-g.local]

lang: fr en de als es pt it hr uk (default: all). Files: OUT_DIR/<lang>_<page>.png
(480 x 320, RGB). Run with the ESPHome Builder Python (aioesphomeapi).
"""
import argparse
import asyncio
import base64
import json
import os
import struct
import zlib

import aioesphomeapi

LANGS = {"fr": "Français", "en": "English", "de": "Deutsch", "als": "Elsässisch", "es": "Español",
         "pt": "Português", "it": "Italiano", "hr": "Hrvatski", "uk": "Українська"}
# (file name, diag_ui page); None = tip alarm panel over the probe page
PAGES = [("main", "main"), ("menu", "menu"), ("settings", "settings"), ("lang", "lang"), ("settime", "settime"),
         ("settime_first", "settime_first"),
         ("sleep", "sleep"), ("timer", "timer"), ("setpoint", "setpoint"), ("power", "powers"), ("sound", "sound"),
         ("theme", "theme"), ("wifi", "wifi"), ("probe", "probe"), ("alarm", None), ("info", "info"),
         ("autotune", "autotune"), ("alert", "alert"), ("order", None)]
W, H = 480, 320
START_AFTER_S = 15


class Cancelled(Exception):
    """The user tapped the pill"""


async def wait_start(ui):
    """Blue pill: tapped, or countdown over"""
    for _ in range(START_AFTER_S + 5):
        if (await ui("arm", str(START_AFTER_S))).get("go"):
            return
        await asyncio.sleep(1)


async def announce(ui, text="SCREENSHOTS"):
    """Nature of the test shown 1 s, then nothing over the screen;
    a touch anywhere still cancels (diag_pill.h)"""
    await ui("quiet", "0")
    await ui("label", text)
    await asyncio.sleep(1)
    await ui("quiet", "1")


async def capture(ui) -> bytes:
    """RGB565 picture of the screen (the first part takes the picture)"""
    await asyncio.sleep(0.15)
    raw, at = bytearray(), 0
    while at < W * H:   # runs of a color: count - 1, RGB565 big-endian
        r = await ui("shot", str(at))
        data, at = base64.b64decode(r["data"]), r["next"]
        for i in range(0, len(data), 3):
            raw += bytes((data[i + 2], data[i + 1])) * (data[i] + 1)
    return bytes(raw)


def png(raw: bytes) -> bytes:
    """RGB565 little-endian frame -> PNG"""
    rows = bytearray()
    for y in range(H):
        rows.append(0)
        for x in range(W):
            v = raw[(y * W + x) * 2] | raw[(y * W + x) * 2 + 1] << 8
            rows += bytes(((v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3))

    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


async def main(out: str, langs: list[str], pages: list[str], host: str) -> None:
    os.makedirs(out, exist_ok=True)
    c = aioesphomeapi.APIClient(host, 6053, None)
    await c.connect(login=True)
    ents, services = await c.list_entities_services()
    svc = {s.name: s for s in services}
    if "diag_ui" not in svc:
        raise SystemExit("diag_ui missing: flash an instrumented build first")
    sel = next(e for e in ents if getattr(e, "name", "") == "Display language")
    states = {}
    c.subscribe_states(lambda st: states.__setitem__(st.key, getattr(st, "state", None)))
    await asyncio.sleep(2)
    before = states.get(sel.key)

    async def ui(cmd, arg=""):
        for attempt in range(6):   # link lost (Wi-Fi): connected again, same command sent again
            try:
                r = await c.execute_service(svc["diag_ui"], {"cmd": cmd, "arg": arg}, return_response=True, timeout=10)
                break
            except (aioesphomeapi.APIConnectionError, asyncio.TimeoutError) as e:
                if attempt == 5:
                    raise
                print(f"link lost ({type(e).__name__}), connecting again", flush=True)
                await c.disconnect(force=True)
                await asyncio.sleep(3)
                try:
                    await c.connect(login=True)
                except aioesphomeapi.APIConnectionError:
                    pass   # tried again by the next turn
        if r is None or not r.success:
            raise RuntimeError(f"diag_ui {cmd} failed")
        answer = json.loads(r.response_data)
        if answer.get("cancelled"):
            raise Cancelled
        return answer

    cancelled = False
    try:
        await wait_start(ui)
        for lang in langs:
            c.select_command(sel.key, LANGS[lang])
            await asyncio.sleep(3)
            for name, page in PAGES:
                if pages and name not in pages:
                    continue
                await announce(ui, f"SCREENSHOT {name.upper()} ({lang.upper()})")
                if name == "order":   # remote order window over the main screen
                    await ui("go", "main/none")
                    await asyncio.sleep(1.5)
                    await ui("order")
                elif page is None:
                    await ui("go", "probe/none")
                    await asyncio.sleep(1.5)
                    await ui("scroll", "0")
                    await ui("alarm", "1")
                else:
                    await ui("go", page + "/none")
                    if page in ("probe", "info"):   # top of the page, whatever was scrolled before
                        await asyncio.sleep(0.5)
                        await ui("scroll", "0")
                await asyncio.sleep(1.8)   # values refreshed every second
                raw = await capture(ui)
                with open(os.path.join(out, f"{lang}_{name}.png"), "wb") as f:
                    f.write(png(raw))
                if page is None and name != "order":
                    await ui("alarm", "0")   # panel closed: not left over the next captures
            print(lang, "done", flush=True)
    except Cancelled:
        cancelled = True
        print("cancelled from the screen", flush=True)
    finally:
        if not cancelled:   # cancelled: the screen is left as it is
            await ui("go", "main/none")
            await ui("quiet", "0")
            await ui("done", "pass")
        if before:
            c.select_command(sel.key, before)
        await asyncio.sleep(1)
        await c.disconnect()


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out")
    ap.add_argument("langs", nargs="*", help="language codes (default: all)")
    ap.add_argument("--pages", default="", help="comma-separated page names (default: all)")
    ap.add_argument("--host", default="four-g.local")
    a = ap.parse_args()
    unknown = [x for x in a.langs if x not in LANGS]
    if unknown:
        ap.error("unknown language(s): %s (known: %s)" % (", ".join(unknown), " ".join(LANGS)))
    pages = [x for x in a.pages.split(",") if x]
    bad = [x for x in pages if x not in [n for n, _ in PAGES]]
    if bad:
        ap.error("unknown page(s): %s" % ", ".join(bad))
    asyncio.run(main(a.out, a.langs or list(LANGS), pages, a.host))
