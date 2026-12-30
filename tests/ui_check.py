"""Static checks of the screens and of their documentation, without the oven.

    python tests/ui_check.py

- every LVGL page is translated by set_language (pages[]);
- every button is at least MIN_TOUCH px high and wide, touch margin included;
- every header of firmware/ is in includes: (and the other way round);
- release notes fit on one line; the guide has the same sections in every
  language, its screen labels exist and its screenshots are there.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MIN_TOUCH = 42      # px (about 6.5 mm)
NOTE_CHARS = 72     # one line of the Info page
NEW_NOTES = 25      # older notes are kept as they were written
UNUSED = {"firmware/audio/chime.h",          # old chime, kept on purpose
          "firmware/core/lv_prof_hooks.h"}   # given by a build flag (instrumentation.yaml)


def main() -> int:
    bad = []
    yaml = (ROOT / "four.yaml").read_text(encoding="utf-8")
    pages = re.findall(r"^    - id: (page_\w+)$", yaml, re.M)
    listed = set(re.findall(r"id\((page_\w+)\)", re.search(r"lv_obj_t \*pages\[\] = \{(.*?)\};", yaml, re.S).group(1)))
    bad += [f"{p}: not translated by set_language" for p in pages if p not in listed]

    buttons = 0
    for m in re.finditer(r"^( +)- button:\n((?:\1 {4,}.*\n|\s*\n)+)", yaml, re.M):
        own = {k: int(v) for k, v in re.findall(rf"^{m.group(1)}    (width|height|ext_click_area): (\d+)\b", m.group(2), re.M)}
        buttons += 1
        for side in ("width", "height"):
            if side in own and own[side] + 2 * own.get("ext_click_area", 0) < MIN_TOUCH:
                line = yaml[:m.start()].count("\n") + 1
                bad.append(f"four.yaml:{line}: button {side} {own[side]} px")

    used = set(re.findall(r"^ +- (firmware/\S+\.h)\b", yaml, re.M))
    there = {p.relative_to(ROOT).as_posix() for p in (ROOT / "firmware").glob("*/*.h")}
    bad += [f"{p}: not in includes:" for p in sorted(there - used - UNUSED)] + [f"{p}: missing file" for p in sorted(used - there)]

    notes = re.findall(r'^    "(- .*)",$', (ROOT / "firmware/core/changelog.h").read_text(encoding="utf-8"), re.M)
    bad += [f"release note too long ({len(n)}): {n}" for n in notes[:NEW_NOTES] if len(n) > NOTE_CHARS]

    sys.dont_write_bytecode = True
    sys.path.insert(0, str(ROOT / "docs/user-guide"))
    from guide_text import LABELS, ORDER, SECTIONS, T
    i18n = (ROOT / "firmware/core/i18n.h").read_text(encoding="utf-8")
    bad += [f"guide label S_{k}: not in i18n.h" for k in LABELS if f"X(S_{k}," not in i18n]
    for lang in ORDER:
        bad += [f"guide [{lang}]: section {k} missing" for k, *_ in SECTIONS if k not in T[lang]]
        used_labels = set(re.findall(r"\{([A-Z_0-9]+)\}", str(T[lang])))
        bad += [f"guide [{lang}]: {k} not in LABELS" for k in sorted(used_labels - set(LABELS))]
        shots = [f"{lang}_{s}.png" for *_, names in SECTIONS for s in names]
        bad += [f"guide: {s} missing" for s in shots if not (ROOT / "docs/user-guide/screenshots" / s).exists()]

    print("\n".join(bad[:40]) + ("\n" if bad else "") + f"ui: {len(pages)} pages, {buttons} buttons, {len(bad)} problem(s)")
    return bool(bad)


if __name__ == "__main__":
    sys.exit(main())
