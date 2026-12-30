"""Static check of the on-screen texts (firmware/core/i18n.h), without the oven.

  - nine columns, same % specifiers in the same order;
  - no text shared by two keys that differ in another language (i18n_relabel);
  - keys no longer used;
  - with --fonts DIR (the ESPHome font cache): texts wider than their widget,
    in the nine languages. Needs Pillow.

Prints the problems only, then one summary line. Exit code 1 on a problem.
"""
import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
LANGS = ["fr", "en", "de", "als", "es", "pt", "it", "hr", "uk"]
# Same text as another key in some languages: these labels are set by key
BY_KEY = {"S_MODE_FAN", "S_MODE_CONVECTION", "S_MODE_BOTTOM"}
# key: (Inter weight, size, room in pixels, letter spacing)
ROOM = {
    "S_MODE_FAN": (500, 12, 46, 0), "S_MODE_CONVECTION": (500, 14, 70, 0),
    "S_OVEN_GRILL": (500, 14, 70, 0), "S_MODE_BOTTOM": (500, 14, 70, 0),
    # state, under the gauge
    "S_STATE_OFF": (700, 16, 190, 1), "S_STATE_PREHEAT": (700, 16, 190, 1), "S_STATE_COOKING": (700, 16, 190, 1), "S_STATE_COOLING": (700, 16, 190, 1),
    "S_SET_TAB_SCREEN": (500, 14, 104, 0), "S_SET_TAB_SOUND": (500, 14, 104, 0),
    "S_SET_TAB_THEME": (500, 14, 104, 0), "S_MENU_TIME": (500, 14, 104, 0), "S_MENU_BT": (500, 14, 104, 0),
    "S_MENU_WIFI": (500, 14, 104, 0), "S_SET_TAB_OVEN": (500, 14, 104, 0), "S_SET_TAB_INFO": (500, 14, 104, 0),
    "S_TMR_PRESET_NONE": (700, 16, 98, 0), "S_TMR_PRESET_10": (700, 16, 98, 0), "S_TMR_PRESET_60": (700, 16, 98, 0),
    "S_ST_HOUR": (500, 16, 104, 0), "S_ST_MINUTE": (500, 16, 104, 0),
    "S_BTN_OK": (700, 16, 200, 2), "S_BLE_BTN_SCAN": (500, 12, 104, 1), "S_BLE_BTN_SCANNING": (500, 12, 104, 1),
    "S_BLE_IDLE": (500, 12, 326, 0), "S_INFO_LOG": (500, 12, 410, 2), "S_INFO_ERRORS": (500, 12, 410, 2),
    # rows with - / + buttons (Display, Sound)
    "S_SET_BRIGHTNESS": (500, 16, 172, 0), "S_SET_TOUCH": (500, 16, 172, 0),
    "S_SND_PREHEAT": (500, 16, 170, 0), "S_SND_DONE": (500, 16, 170, 0),
    "S_SND_KEYS": (500, 16, 170, 0), "S_SND_SPLASH": (500, 16, 170, 0),
    "S_WIFI_DISCONNECT": (500, 12, 146, 1), "S_WIFI_REFRESH": (500, 12, 146, 1), "S_WIFI_CONNECT": (500, 12, 120, 1),
    "S_OVEN_CONVECTION": (500, 16, 180, 0), "S_OVEN_BOTTOM": (500, 16, 180, 0),
    "S_OVEN_RELAY_MIN": (500, 14, 180, 0), "S_POWER_UNPLUGGED": (700, 16, 108, 0),
    # theme names, under their colors
    **{f"S_THEME_{t}": (600, 12, 76, 0) for t in ("COPPER", "RUBY", "GLACIER", "EMERALD", "AMETHYST", "GOLD")},
    # header of the Power page: beside the page title and the next page button
    "S_AT_TITLE": (500, 14, 172, 0),
}

# Two texts on one line, one from each side: (first, second, room for both in px, gap included)
SIDE_BY_SIDE = [((500, 16, 1, "S_ALERT_TITLE"), (700, 16, 2, state), 398 - 12)
                for state in ("S_ALERT_BLOCKED", "S_ALERT_RESTORED")]


def load():
    text = (ROOT / "firmware/core/i18n.h").read_text(encoding="utf-8")
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S).replace("\\\n", "\n")
    out = {}
    for m in re.finditer(r"\bX\((S_\w+),", text):
        cols, cur, pos = [], "", m.end()
        while True:
            tok = re.compile(r'\s*("((?:[^"\\]|\\.)*)"|,|\))').match(text, pos)
            if tok is None:
                break
            pos = tok.end()
            if tok[1] in (",", ")"):
                cols.append(cur)
                cur = ""
                if tok[1] == ")":
                    break
            else:
                cur += tok[2]
        out[m[1]] = cols
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fonts", type=pathlib.Path)
    args = ap.parse_args()
    table, bad = load(), []
    for key, cols in table.items():
        if len(cols) != len(LANGS):
            bad.append(f"{key}: {len(cols)} columns")
        specs = [re.findall(r"%[-+0-9.]*[a-z%]", c) for c in cols]
        bad += [f"{key} [{LANGS[i]}]: {s} instead of {specs[0]}" for i, s in enumerate(specs) if s != specs[0]]
    for i, lang in enumerate(LANGS):
        seen = {}
        for key, cols in table.items():
            if key in BY_KEY or i >= len(cols):
                continue
            other = seen.setdefault(cols[i], key)
            if table[other] != cols:
                bad.append(f"{key} = {other} [{lang}]: {cols[i]!r}")
    code = "".join(f.read_text(encoding="utf-8") for f in
                   [ROOT / "four.yaml", ROOT / "instrumentation.yaml", *(ROOT / "firmware").glob("*/*.h")]
                   if f.name != "i18n.h")
    bad += [f"{key}: unused" for key in table if not re.search(rf"\b{key}\b", code)]
    if args.fonts:
        from PIL import ImageFont
        for key, (weight, size, room, space) in ROOM.items():
            font = ImageFont.truetype(str(args.fonts / f"Inter@{weight}@False@v1.ttf"), size)
            for lang, txt in zip(LANGS, table[key]):
                width = font.getlength(txt) + space * len(txt)
                if width > room:
                    bad.append(f"{key} [{lang}]: {width:.0f} px for {room}: {txt!r}")
        for *texts, room in SIDE_BY_SIDE:
            for i, lang in enumerate(LANGS):
                width = 0
                for weight, size, space, key in texts:
                    font = ImageFont.truetype(str(args.fonts / f"Inter@{weight}@False@v1.ttf"), size)
                    width += font.getlength(table[key][i]) + space * len(table[key][i])
                if width > room:
                    bad.append(f"{' + '.join(t[3] for t in texts)} [{lang}]: {width:.0f} px for {room}")
    print("\n".join(bad[:40]) + ("\n" if bad else "") + f"i18n: {len(table)} texts, {len(bad)} problem(s)")
    return bool(bad)


if __name__ == "__main__":
    sys.exit(main())
