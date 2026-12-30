"""Builds the printable user guide (A4, all languages, one PDF) from screenshots.

    python docs/user-guide/gen_user_guide.py SHOTS_DIR [OUT.pdf]

SHOTS_DIR comes from tests/screenshots.py (<lang>_<page>.png, instrumented build).
Texts: guide_text.py (same folder); {KEY} placeholders are replaced by the
screen label S_KEY of firmware/core/i18n.h, so the guide quotes the screen exactly.
Needs reportlab, pikepdf (qpdf) and tzdata on Windows. Each language starts on a right-hand page
(double-sided printing); the PDF is fully rewritten with qpdf at the end, with
consistent document info and XMP metadata.
Look: in the spirit of the oven, black cover, thin spaced type, much white and
the copper of the screen as the only color. No brand logo: independent project.
"""
import re
import sys
from datetime import datetime
from pathlib import Path
from xml.sax.saxutils import escape
from zoneinfo import ZoneInfo

import pikepdf
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (BaseDocTemplate, DocIf, Flowable, Frame, HRFlowable, Image, KeepTogether,
                                NextPageTemplate, PageBreak, PageTemplate, Paragraph, Spacer, Table,
                                TableStyle)

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
from guide_text import I18N_ORDER, LABELS, ORDER, SECTIONS, T  # noqa: E402

TITLE = "Gaggenau Oven – User Guide"
AUTHOR = "ENENSYS Technologies"
SUBJECT = "User guide of the Gaggenau EB 838 oven touch-screen controller, in nine languages"
KEYWORDS = ("Gaggenau, EB 838, oven, touch screen, ESPHome, user guide, Bluetooth probe, Home Assistant, "
            "English, Elsässisch, Français, Deutsch, Español, Português, Italiano, Hrvatski, Українська")
ACCENT = colors.HexColor("#D9570F")       # copper of the screen, darker to be read on white
COPPER = colors.HexColor("#FF8A2B")       # the same on black
BLACK = colors.HexColor("#0B0B0C")
INK = colors.HexColor("#1C1C1E")
GREY = colors.HexColor("#77736D")         # warm grey, like brushed steel
SILVER = colors.HexColor("#B9B5AE")       # secondary text on black
HAIRLINE = colors.HexColor("#D8D4CD")
BAND_H = 78 * mm                          # black band at the top of the first page of a language
NOTICE = "Independent project, not affiliated with or endorsed by Gaggenau."
PAGE_W, PAGE_H = A4
MARGIN = 20 * mm
SHOT_W = (PAGE_W - 2 * MARGIN - 8 * mm) / 2 - 3  # 3 = bezel; two screenshots side by side

FONTS = Path("C:/Windows/Fonts")
for name, file in (("Body", "segoeui.ttf"), ("Body-Bold", "seguisb.ttf"), ("Body-Italic", "segoeuii.ttf"),
                   ("Body-Light", "segoeuil.ttf")):
    pdfmetrics.registerFont(TTFont(name, str(FONTS / file)))
pdfmetrics.registerFontFamily("Body", normal="Body", bold="Body-Bold", italic="Body-Italic",
                              boldItalic="Body-Bold")

ST = {
    "body": ParagraphStyle("body", fontName="Body", fontSize=9.3, leading=14, textColor=INK, spaceAfter=4),
    "step": ParagraphStyle("step", fontName="Body", fontSize=9.3, leading=14, textColor=INK, spaceAfter=4,
                           leftIndent=8 * mm, bulletIndent=0, bulletFontName="Body-Light", bulletFontSize=14,
                           bulletColor=ACCENT),
    "intro": ParagraphStyle("intro", fontName="Body", fontSize=9.5, leading=14, textColor=SILVER),
    "h1": ParagraphStyle("h1", fontName="Body-Light", fontSize=38, leading=46, textColor=colors.white),
    "h1sub": ParagraphStyle("h1sub", fontName="Body", fontSize=12, leading=16, textColor=COPPER, spaceAfter=10),
    "h2": ParagraphStyle("h2", fontName="Body-Light", fontSize=17, leading=22, textColor=INK, spaceBefore=4,
                         spaceAfter=4),
    "contents": ParagraphStyle("contents", fontName="Body-Light", fontSize=16, leading=22, textColor=colors.white),
    "cover_t": ParagraphStyle("cover_t", fontName="Body-Light", fontSize=46, leading=54, textColor=colors.white),
    "cover_s": ParagraphStyle("cover_s", fontName="Body", fontSize=10, leading=17, textColor=SILVER),
    "cover_v": ParagraphStyle("cover_v", fontName="Body", fontSize=8.5, leading=13, textColor=SILVER),
}


def i18n_labels() -> dict:
    """{lang: {KEY: screen text}} for the LABELS keys, read from firmware/core/i18n.h."""
    src = (ROOT / "firmware" / "core" / "i18n.h").read_text(encoding="utf-8")
    out = {lang: {} for lang in ORDER}
    for key in LABELS:
        m = re.search(r"X\(S_%s,(.*?)\)\s*\\?\n" % key, src, re.S)
        if not m:
            sys.exit(f"S_{key} not found in i18n.h")
        texts = [s.replace('\\"', '"') for s in re.findall(r'"((?:[^"\\]|\\.)*)"', m.group(1))]
        if len(texts) != len(I18N_ORDER):
            sys.exit(f"S_{key}: {len(texts)} texts, expected {len(I18N_ORDER)}")
        for lang, text in zip(I18N_ORDER, texts):
            out[lang][key] = text
    return out


def fill(text: str, labels: dict) -> str:
    """Escapes for the Paragraph markup, then quotes the screen labels in bold."""
    return re.sub(r"\{(\w+)\}", lambda m: f"<b>{escape(labels[m.group(1)])}</b>", escape(text))


class Anchor(Flowable):
    """Zero-size marker: contents entry and PDF bookmark at the place it is drawn."""

    def __init__(self, level: int, text: str, key: str):
        super().__init__()
        self.level, self.text, self.key = level, text, key

    def wrap(self, *_):
        return 0, 0

    def draw(self):
        if self.level == 0 and self.key != "contents":   # first page of a language: black band, edge to edge
            c = self.canv
            x, y = c.absolutePosition(0, 0)
            c.saveState()
            c.setFillColor(BLACK)
            c.rect(-x, PAGE_H - BAND_H - y, PAGE_W, BAND_H, stroke=0, fill=1)
            c.setFillColor(COPPER)
            c.rect(MARGIN - x, PAGE_H - BAND_H - y, 18 * mm, 1.2, stroke=0, fill=1)
            c.restoreState()
        self.canv.bookmarkPage(self.key)
        self.canv.addOutlineEntry(self.text, self.key, level=self.level, closed=self.level == 0)


class Contents(Flowable):
    """Base of the two contents pages. Their page numbers come from the previous
    pass: the document is built again until they no longer change."""

    COLS, GAP = 3, 7 * mm

    def __init__(self, pages: dict):
        super().__init__()
        self.pages = pages          # {anchor key: page}, filled by Guide.afterFlowable()
        self.before = None

    def isIndexing(self):
        return 1

    def beforeBuild(self):
        self.before = dict(self.pages)

    def afterBuild(self):
        pass

    def notify(self, _kind, _stuff):
        pass

    def isSatisfied(self):
        return self.before == self.pages


class ChapterList(Contents):
    """Every chapter of every language on one page, each line opens its chapter."""

    ROW_H, HEAD_H = 4.35 * mm, 8 * mm

    def wrap(self, avail_w, _avail_h):
        self.col_w = (avail_w - (self.COLS - 1) * self.GAP) / self.COLS
        self.block_h = self.HEAD_H + len(SECTIONS) * self.ROW_H
        rows = -(-len(ORDER) // self.COLS)
        self.width, self.height = avail_w, rows * self.block_h + (rows - 1) * self.GAP
        return self.width, self.height

    def line(self, x, y, text, key, font, size, color):
        """One clickable line: chapter on the left (smaller if too long), page on the right."""
        c = self.canv
        room = self.col_w - 7 * mm
        size = min(size, size * room / c.stringWidth(text, font, size))
        c.setFont(font, size)
        c.setFillColor(color)
        c.drawString(x, y, text)
        c.setFillColor(COPPER)
        c.drawRightString(x + self.col_w, y, str(self.pages.get(key, "")))
        c.linkRect(text, key, (x, y - 1.2 * mm, x + self.col_w, y + self.ROW_H - 1.2 * mm), relative=1, thickness=0)

    def draw(self):
        c = self.canv
        for i, lang in enumerate(ORDER):
            x = (i % self.COLS) * (self.col_w + self.GAP)
            y = self.height - (i // self.COLS) * (self.block_h + self.GAP) - 4.5 * mm
            self.line(x, y, T[lang]["lang"], f"lang_{lang}", "Body-Light", 14, colors.white)
            c.setStrokeColor(colors.HexColor("#3A3A3D"))
            c.setLineWidth(0.5)
            c.line(x, y - 2 * mm, x + self.col_w, y - 2 * mm)
            for n, (key, _shots) in enumerate(SECTIONS):
                self.line(x, y - self.HEAD_H + 1.2 * mm - n * self.ROW_H, T[lang][key][0], f"{lang}_{key}", "Body", 8, SILVER)


class LanguageTiles(Contents):
    """General contents: one picture per language (its main screen) with its page, a click opens its part."""

    TEXT_H = 17 * mm

    def __init__(self, shot_dir: Path, pages: dict):
        super().__init__(pages)
        self.shot_dir = shot_dir

    def wrap(self, avail_w, _avail_h):
        self.tile_w = (avail_w - (self.COLS - 1) * self.GAP) / self.COLS
        self.shot_h = self.tile_w * 320 / 480
        self.tile_h = self.shot_h + self.TEXT_H
        rows = -(-len(ORDER) // self.COLS)
        self.width, self.height = avail_w, rows * self.tile_h + (rows - 1) * self.GAP
        return self.width, self.height

    def draw(self):
        c = self.canv
        for i, lang in enumerate(ORDER):
            x = (i % self.COLS) * (self.tile_w + self.GAP)
            y = self.height - (i // self.COLS) * (self.tile_h + self.GAP) - self.tile_h
            key = f"lang_{lang}"
            c.drawImage(str(self.shot_dir / f"{lang}_main.png"), x, y + self.TEXT_H, self.tile_w, self.shot_h)
            c.setStrokeColor(colors.HexColor("#3A3A3D"))
            c.setLineWidth(0.6)
            c.rect(x, y + self.TEXT_H, self.tile_w, self.shot_h)
            c.setFillColor(colors.white)
            c.setFont("Body-Light", 14)
            c.drawString(x, y + self.TEXT_H - 6 * mm, T[lang]["lang"])
            c.setFillColor(COPPER)
            c.drawRightString(x + self.tile_w, y + self.TEXT_H - 6 * mm, str(self.pages.get(key, "")))
            c.setFillColor(SILVER)
            c.setFont("Body", 8.5)
            c.drawString(x, y + self.TEXT_H - 11 * mm, T[lang]["title"])
            c.linkRect(T[lang]["lang"], key, (x, y + self.TEXT_H - 13 * mm, x + self.tile_w, y + self.tile_h),
                       relative=1, thickness=0)


class Guide(BaseDocTemplate):
    def __init__(self, path: str, version: str):
        super().__init__(path, pagesize=A4, leftMargin=MARGIN, rightMargin=MARGIN, topMargin=24 * mm,
                         bottomMargin=20 * mm, title=TITLE, author=AUTHOR, subject=SUBJECT,
                         keywords=KEYWORDS, creator="ENENSYS", producer="ENENSYS")
        self.version = version
        self.header = ""            # language part shown in the page header
        self.contents = ""          # word "Contents" in the language of the page
        self.pages = {}             # {anchor key: page}, for LanguageTiles
        frame = Frame(self.leftMargin, self.bottomMargin, self.width, self.height, id="f",
                      leftPadding=0, rightPadding=0, topPadding=0, bottomPadding=0)
        self.addPageTemplates([PageTemplate("cover", [frame], onPage=self.black_page),
                               PageTemplate("body", [frame], onPageEnd=self.body_page)])

    def handle_documentBegin(self):
        self.header = self.contents = ""   # multiBuild: every pass starts without a language
        super().handle_documentBegin()

    def black_page(self, canv, _doc):
        """Cover and general contents."""
        canv.saveState()
        canv.setFillColor(BLACK)
        canv.rect(0, 0, PAGE_W, PAGE_H, stroke=0, fill=1)
        canv.setFillColor(SILVER)
        canv.setFont("Body", 7.5)
        canv.drawString(MARGIN, 11 * mm, NOTICE)
        canv.restoreState()

    def body_page(self, canv, doc):
        """Drawn at the end of the page: the header names the language the page holds."""
        first = doc.page in (p for k, p in self.pages.items() if k.startswith("lang_"))   # on the black band
        canv.saveState()
        canv.setFont("Body", 7.5)
        canv.setFillColor(SILVER if first else GREY)
        top = PAGE_H - 14 * mm
        canv.drawString(MARGIN, top, "GAGGENAU OVEN", charSpace=1.6)
        if self.header and not first:
            canv.drawRightString(PAGE_W - MARGIN, top, self.header)
        if not first:
            canv.setStrokeColor(HAIRLINE)
            canv.setLineWidth(0.4)
            canv.line(MARGIN, top - 2.5 * mm, PAGE_W - MARGIN, top - 2.5 * mm)
        if self.contents:   # bottom of the page: back to the general contents
            canv.setFillColor(ACCENT)
            canv.drawCentredString(PAGE_W / 2, 11 * mm, self.contents)
            half = canv.stringWidth(self.contents, "Body", 7.5) / 2 + 4 * mm
            canv.linkRect(self.contents, "contents", (PAGE_W / 2 - half, 8 * mm, PAGE_W / 2 + half, 16 * mm),
                          thickness=0)
        canv.setFillColor(GREY)
        num = str(doc.page)
        if doc.page % 2:   # page number on the outer edge
            canv.drawRightString(PAGE_W - MARGIN, 11 * mm, num)
        else:
            canv.drawString(MARGIN, 11 * mm, num)
        canv.restoreState()

    def afterFlowable(self, flowable):
        if isinstance(flowable, Anchor):
            self.pages[flowable.key] = self.page
            if flowable.key.startswith("lang_"):
                self.header = flowable.text
                self.contents = T[flowable.key.removeprefix("lang_")]["contents"]


def screenshot(path: Path, width: float) -> Table:
    """Screenshot with a thin black bezel, like the glass of the real screen."""
    img = Image(str(path), width=width, height=width * 320 / 480)
    t = Table([[img]], colWidths=[width + 3], rowHeights=[width * 320 / 480 + 3])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), colors.black), ("LEFTPADDING", (0, 0), (-1, -1), 1.5),
                           ("RIGHTPADDING", (0, 0), (-1, -1), 1.5), ("TOPPADDING", (0, 0), (-1, -1), 1.5),
                           ("BOTTOMPADDING", (0, 0), (-1, -1), 1.5)]))
    return t


def shots_row(shots: list, lang: str, shot_dir: Path) -> list:
    paths = [shot_dir / f"{lang}_{s}.png" for s in shots]
    missing = [str(p) for p in paths if not p.exists()]
    if missing:
        sys.exit("missing screenshots: " + ", ".join(missing))
    if not paths:
        return []
    cells = [screenshot(p, SHOT_W) for p in paths]
    if len(cells) == 1:
        return [Spacer(1, 3), cells[0], Spacer(1, 4)]
    row = Table([cells], colWidths=[SHOT_W + 3 + 8 * mm, SHOT_W + 3], hAlign="LEFT")
    row.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 0),
                             ("VALIGN", (0, 0), (-1, -1), "TOP")]))
    return [Spacer(1, 3), row, Spacer(1, 4)]


def recto():
    """Page break, plus a blank page if needed so the next part starts on a right-hand (odd) page."""
    return [PageBreak(), DocIf("doc.page % 2 == 0", [PageBreak()])]


def story(shot_dir: Path, version: str, date: str, pages: dict) -> list:
    labels = i18n_labels()
    s = [Spacer(1, 22 * mm), Paragraph("Gaggenau Oven", ST["cover_t"]),
         HRFlowable(width=18 * mm, thickness=1.2, color=COPPER, hAlign="LEFT", spaceBefore=6 * mm, spaceAfter=14 * mm)]
    cover = shot_dir / f"{ORDER[0]}_main.png"
    if cover.exists():
        s.append(Image(str(cover), width=PAGE_W - 2 * MARGIN, height=(PAGE_W - 2 * MARGIN) * 320 / 480))
    s += [Spacer(1, 14 * mm), Paragraph(" · ".join(escape(T[l]["title"]) for l in ORDER), ST["cover_s"]),
          Spacer(1, 8 * mm), Paragraph(f"EB 838 · WT32-SC01 Plus · Firmware {version} · {date}", ST["cover_v"]),
          PageBreak()]

    title = " · ".join(dict.fromkeys(T[l]["contents"] for l in ORDER))   # each word once
    s += [Anchor(0, title, "contents"), Paragraph(escape(title), ST["contents"]), Spacer(1, 8 * mm),
          LanguageTiles(shot_dir, pages), PageBreak(), ChapterList(pages), NextPageTemplate("body")]

    for lang in ORDER:
        t = T[lang]
        s += recto()
        s += [Anchor(0, f"{t['lang']} — {t['title']}", f"lang_{lang}"),
              Table([[[Paragraph(escape(t["lang"]), ST["h1"]), Paragraph(escape(t["title"]), ST["h1sub"]),
                       Paragraph(escape(t["intro"]), ST["intro"])]]], colWidths=[PAGE_W - 2 * MARGIN],
                    rowHeights=[BAND_H - 24 * mm + 6 * mm],   # the frame starts 24 mm under the edge
                    style=[("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 0),
                           ("TOPPADDING", (0, 0), (-1, -1), 0), ("VALIGN", (0, 0), (-1, -1), "TOP")])]
        for key, shots in SECTIONS:
            heading, text = t[key]
            block = [Spacer(1, 3 * mm), Anchor(1, heading, f"{lang}_{key}"), Paragraph(escape(heading), ST["h2"])]
            if isinstance(text, str) and len(shots) == 1:   # text on the left, its screenshot on the right
                pair = Table([[Paragraph(fill(text, labels[lang]), ST["body"]), shots_row(shots, lang, shot_dir)[1]]],
                             colWidths=[SHOT_W + 5 * mm, SHOT_W + 3 * mm + 3], hAlign="LEFT")
                pair.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (0, 0), 5 * mm),
                                          ("RIGHTPADDING", (1, 0), (1, 0), 0), ("TOPPADDING", (0, 0), (-1, -1), 0),
                                          ("LEFTPADDING", (1, 0), (1, 0), 3 * mm), ("VALIGN", (0, 0), (-1, -1), "TOP")]))
                s.append(KeepTogether([*block, pair, Spacer(1, 4)]))
                continue
            if isinstance(text, str):
                block.append(Paragraph(fill(text, labels[lang]), ST["body"]))
            else:   # lead, then numbered steps (bold title, text)
                block.append(Paragraph(fill(text[0], labels[lang]), ST["body"]))
                for n, (title, body) in enumerate(text[1:], 1):
                    block.append(Paragraph(f"<b>{escape(title)}</b> — {fill(body, labels[lang])}", ST["step"],
                                           bulletText=f"{n}."))
            block += shots_row(shots, lang, shot_dir)
            s.append(KeepTogether(block))
    return s


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    shot_dir = Path(sys.argv[1])
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else HERE / "Gaggenau_Oven_User_Guide.pdf"
    version = re.search(r'\n  project:\n(?:    .*\n)*?    version: "([\d.]+)"',
                        (ROOT / "four.yaml").read_text(encoding="utf-8")).group(1)
    now = datetime.now(ZoneInfo("Europe/Paris")).replace(microsecond=0)
    tmp = out.with_suffix(".tmp.pdf")
    doc = Guide(str(tmp), version)
    doc.multiBuild(story(shot_dir, version, now.strftime("%Y-%m-%d"), doc.pages))

    # Full rewrite with qpdf: one clean revision, document info and XMP in step
    with pikepdf.open(tmp) as pdf:
        stamp = now.strftime("D:%Y%m%d%H%M%S") + now.strftime("%z")[:3] + "'" + now.strftime("%z")[3:] + "'"
        pdf.docinfo = pdf.make_indirect(pikepdf.Dictionary(Title=TITLE, Author=AUTHOR, Subject=SUBJECT, Keywords=KEYWORDS,
                                         Creator="ENENSYS", Producer="ENENSYS", CreationDate=stamp,
                                         ModDate=stamp))
        with pdf.open_metadata(set_pikepdf_as_editor=False, update_docinfo=False) as xmp:
            iso = now.isoformat()
            xmp["dc:title"] = TITLE
            xmp["dc:creator"] = [AUTHOR]
            xmp["dc:description"] = SUBJECT
            xmp["dc:subject"] = [k.strip() for k in KEYWORDS.split(",")]
            xmp["pdf:Keywords"] = KEYWORDS
            xmp["pdf:Producer"] = "ENENSYS"
            xmp["xmp:CreatorTool"] = "ENENSYS"
            xmp["xmp:CreateDate"] = iso
            xmp["xmp:ModifyDate"] = iso
            xmp["xmp:MetadataDate"] = iso
        pdf.Root.PageMode = pikepdf.Name.UseOutlines
        pdf.save(out, linearize=True, fix_metadata_version=True, deterministic_id=False)
    tmp.unlink()
    print(f"{out}  ({out.stat().st_size // 1024} KB)")


if __name__ == "__main__":
    main()
