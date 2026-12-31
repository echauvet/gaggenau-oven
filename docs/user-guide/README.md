# User guide

**[Gaggenau_Oven_User_Guide.pdf](Gaggenau_Oven_User_Guide.pdf)** — printable A4 guide, nine languages
in one file (clickable contents with a picture per language, PDF bookmarks, each language starting on a right-hand page for double-sided printing). Specifications, safety
warnings, first use, cooking step by step, cooking chart, every screen, Home Assistant and AI assistants (MCP), care, troubleshooting and
legal information: about fourteen pages per language, and every reference to another chapter is a link. Above a picture, a small screen shows
what was touched to open it.

| File | Role |
|---|---|
| `guide_text.py` | Texts of every language. `{KEY}` = screen label `S_KEY` read from `firmware/core/i18n.h` |
| `gen_user_guide.py` | Builds the PDF (reportlab, then a full qpdf rewrite with pikepdf) |
| `gen_cover.py` | Assembles the oven of the cover, `cover.jpg`, from the photos below and `screenshots/en_main.png` |
| `front.webp`, `inside.webp` | The author's own photos of the oven, closed and open, straightened to a front view, without clock, logo, reflections of the room or metadata |
| `appendix.py` | Appendix in English, French and German at the very end (`ORDER`): exploded views in dismantling order, fasteners and small parts, parts list. `VIEWS` = pages, `MARKS` = labels, `TILES` = fasteners, `PARTS_LIST` = names in the three languages; `exploded_*.jpg` are renderings of the owner's 3D model |
| `exploded.py` | Two views of the appendix drawn as vectors (touch control, inside of the oven) |
| `roast.webp` | Roast of the cover, cut out from [Puika za Denqt na blagodarnostta.JPG](https://commons.wikimedia.org/wiki/File:Puika_za_Denqt_na_blagodarnostta.JPG), released into the public domain by its author (Ванка5) |
| `screenshots/` | Screen captures `<lang>_<page>.png`, from `tests/screenshots.py` |

Rebuild (needs `pip install reportlab pikepdf tzdata`):

```bash
python docs/user-guide/gen_user_guide.py docs/user-guide/screenshots
```

Cooking chart: values in `CHART`, once for all languages; names of the dishes in each language, in the same order
(a different count stops the build).

Tone: calm and courteous. Keep the mandatory safety instructions, and add no other disclaimer.

Publisher's contact details: `PUBLISHER` in `guide_text.py`, once for all languages; an empty field prints a dotted
line to fill in by hand. This repository is public: whatever is written there is published.

Touched points of the small screens: `TOUCHED` and `MENU_TILES` in `gen_user_guide.py` (screen coordinates), to be
changed when a button moves. Screens that open by themselves have none.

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
