# User guide

**[Gaggenau_Oven_User_Guide.pdf](Gaggenau_Oven_User_Guide.pdf)** — printable A4 guide, nine languages
in one file (clickable contents with a picture per language, PDF bookmarks, each language starting on a right-hand page for double-sided printing). Safety, first power-up,
cooking step by step, every screen, troubleshooting: six pages per language, and every reference to another chapter is a link.

| File | Role |
|---|---|
| `guide_text.py` | Texts of every language. `{KEY}` = screen label `S_KEY` read from `firmware/core/i18n.h` |
| `gen_user_guide.py` | Builds the PDF (reportlab, then a full qpdf rewrite with pikepdf) |
| `screenshots/` | Screen captures `<lang>_<page>.png`, from `tests/screenshots.py` |

Rebuild (needs `pip install reportlab pikepdf tzdata`):

```bash
python docs/user-guide/gen_user_guide.py docs/user-guide/screenshots
```

The guide says that COOLING is shown until the oven is below 50 °C: this is `hot_c` in `four.yaml`.
Change both together (one sentence per language in `guide_text.py`).

New captures (instrumented build flashed on the oven):

```bash
python -I tests/screenshots.py docs/user-guide/screenshots
```

Captive portal on a phone (`portal_<fr|en>_*.png`, no oven needed; see the top of the script):

```bash
python tests/portal_shots.py
```
