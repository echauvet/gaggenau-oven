"""Builds the printable user guide (A4, all languages, one PDF) from screenshots.

    python docs/user-guide/gen_user_guide.py SHOTS_DIR [OUT.pdf]

SHOTS_DIR comes from tests/screenshots.py (<lang>_<page>.png, instrumented build).
Texts: guide_text.py (same folder); {KEY} placeholders are replaced by the
screen label S_KEY of firmware/core/i18n.h, so the guide quotes the screen exactly.
Needs reportlab, pikepdf (qpdf) and tzdata on Windows. Each language starts on a right-hand page
(double-sided printing); the PDF is fully rewritten with qpdf at the end, with
consistent document info and XMP metadata.
"""
import re
import sys
from datetime import datetime
from pathlib import Path
from xml.sax.saxutils import escape
from zoneinfo import ZoneInfo

import pikepdf
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (BaseDocTemplate, DocIf, Flowable, Frame, Image, KeepTogether,
                                NextPageTemplate, PageBreak, PageTemplate, Paragraph, Spacer, Table,
                                TableStyle)
from reportlab.platypus.tableofcontents import TableOfContents

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
from guide_text import LABELS, ORDER, SECTIONS, T  # noqa: E402

TITLE = "Gaggenau Oven – User Guide"
AUTHOR = "ENENSYS Technologies"
SUBJECT = "User guide of the Gaggenau EB 838 oven touch-screen controller, in nine languages"
KEYWORDS = ("Gaggenau, EB 838, oven, touch screen, ESPHome, user guide, Bluetooth probe, Home Assistant, "
            "English, Français, Deutsch, Elsässisch, Español, Português, Italiano, Hrvatski, Українська")
ACCENT = colors.HexColor("#C8102E")       # Gaggenau-like red, used sparingly
INK = colors.HexColor("#202124")
GREY = colors.HexColor("#6B6F76")
PAGE_W, PAGE_H = A4
MARGIN = 20 * mm
SHOT_W = (PAGE_W - 2 * MARGIN - 8 * mm) / 2  # two screenshots side by side

FONTS = Path("C:/Windows/Fonts")
for name, file in (("Body", "calibri.ttf"), ("Body-Bold", "calibrib.ttf"), ("Body-Italic", "calibrii.ttf"),
                   ("Body-Light", "calibril.ttf")):
    pdfmetrics.registerFont(TTFont(name, str(FONTS / file)))
pdfmetrics.registerFontFamily("Body", normal="Body", bold="Body-Bold", italic="Body-Italic",
                              boldItalic="Body-Bold")

ST = {
    "body": ParagraphStyle("body", fontName="Body", fontSize=10.5, leading=14.5, textColor=INK, spaceAfter=4),
    "step": ParagraphStyle("step", fontName="Body", fontSize=10.5, leading=14.5, textColor=INK, spaceAfter=4,
                           leftIndent=7 * mm, bulletIndent=1.5 * mm, bulletFontName="Body-Bold"),
    "intro": ParagraphStyle("intro", fontName="Body-Italic", fontSize=11, leading=15, textColor=GREY,
                            spaceAfter=10),
    "h1": ParagraphStyle("h1", fontName="Body-Bold", fontSize=24, leading=28, textColor=INK, spaceAfter=4),
    "h1sub": ParagraphStyle("h1sub", fontName="Body-Light", fontSize=13, leading=16, textColor=ACCENT,
                            spaceAfter=14),
    "h2": ParagraphStyle("h2", fontName="Body-Bold", fontSize=13.5, leading=17, textColor=INK, spaceBefore=10,
                         spaceAfter=4),
    "toch": ParagraphStyle("toch", fontName="Body-Bold", fontSize=14, leading=19, textColor=INK, spaceAfter=10),
    "toc0": ParagraphStyle("toc0", fontName="Body-Bold", fontSize=11.5, leading=15, spaceBefore=7),
    "toc1": ParagraphStyle("toc1", fontName="Body", fontSize=9.5, leading=12, leftIndent=10 * mm,
                           textColor=GREY),
    "cover_t": ParagraphStyle("cover_t", fontName="Body-Bold", fontSize=34, leading=40, alignment=TA_CENTER,
                              textColor=INK),
    "cover_s": ParagraphStyle("cover_s", fontName="Body-Light", fontSize=12.5, leading=19, alignment=TA_CENTER,
                              textColor=GREY),
    "cover_v": ParagraphStyle("cover_v", fontName="Body", fontSize=10, leading=14, alignment=TA_CENTER,
                              textColor=GREY),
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
        if len(texts) != len(ORDER):
            sys.exit(f"S_{key}: {len(texts)} texts, expected {len(ORDER)}")
        for lang, text in zip(ORDER, texts):
            out[lang][key] = text
    return out


def fill(text: str, labels: dict) -> str:
    """Escapes for the Paragraph markup, then quotes the screen labels in bold."""
    return re.sub(r"\{(\w+)\}", lambda m: f"<b>{escape(labels[m.group(1)])}</b>", escape(text))


class Anchor(Flowable):
    """Zero-size marker: TOC entry and PDF bookmark at the place it is drawn."""

    def __init__(self, level: int, text: str, key: str):
        super().__init__()
        self.level, self.text, self.key = level, text, key

    def wrap(self, *_):
        return 0, 0

    def draw(self):
        self.canv.bookmarkPage(self.key)
        self.canv.addOutlineEntry(self.text, self.key, level=self.level, closed=self.level == 0)


class Guide(BaseDocTemplate):
    def __init__(self, path: str, version: str):
        super().__init__(path, pagesize=A4, leftMargin=MARGIN, rightMargin=MARGIN, topMargin=24 * mm,
                         bottomMargin=20 * mm, title=TITLE, author=AUTHOR, subject=SUBJECT,
                         keywords=KEYWORDS, creator="ENENSYS", producer="ENENSYS")
        self.version = version
        self.header = ""            # language part shown in the page header
        frame = Frame(self.leftMargin, self.bottomMargin, self.width, self.height, id="f",
                      leftPadding=0, rightPadding=0, topPadding=0, bottomPadding=0)
        self.addPageTemplates([PageTemplate("cover", [frame], onPage=self.cover_page),
                               PageTemplate("body", [frame], onPageEnd=self.body_page)])

    def handle_documentBegin(self):
        self.header = ""            # multiBuild: every pass starts without a language
        super().handle_documentBegin()

    def cover_page(self, canv, _doc):
        canv.saveState()
        canv.setFillColor(ACCENT)
        canv.rect(0, PAGE_H - 9 * mm, PAGE_W, 9 * mm, stroke=0, fill=1)
        canv.restoreState()

    def body_page(self, canv, doc):
        """Drawn at the end of the page: the header names the language the page holds."""
        canv.saveState()
        canv.setFont("Body", 8.5)
        canv.setFillColor(GREY)
        top = PAGE_H - 14 * mm
        canv.drawString(MARGIN, top, "Gaggenau Oven")
        if self.header:
            canv.drawRightString(PAGE_W - MARGIN, top, self.header)
        canv.setStrokeColor(colors.HexColor("#D9DBDF"))
        canv.setLineWidth(0.4)
        canv.line(MARGIN, top - 2.5 * mm, PAGE_W - MARGIN, top - 2.5 * mm)
        num = str(doc.page)
        if doc.page % 2:   # page number on the outer edge
            canv.drawRightString(PAGE_W - MARGIN, 11 * mm, num)
        else:
            canv.drawString(MARGIN, 11 * mm, num)
        canv.restoreState()

    def afterFlowable(self, flowable):
        if isinstance(flowable, Anchor):
            self.notify("TOCEntry", (flowable.level, flowable.text, self.page, flowable.key))
            if flowable.level == 0:
                self.header = flowable.text


def screenshot(path: Path, width: float) -> Table:
    """Screenshot with a thin dark bezel, like the real screen."""
    img = Image(str(path), width=width, height=width * 320 / 480)
    t = Table([[img]], colWidths=[width + 3], rowHeights=[width * 320 / 480 + 3])
    t.setStyle(TableStyle([("BOX", (0, 0), (-1, -1), 1.5, INK), ("LEFTPADDING", (0, 0), (-1, -1), 1.5),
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
        cells.append("")
    row = Table([cells], colWidths=[SHOT_W + 8 * mm, SHOT_W + 8 * mm], hAlign="LEFT")
    row.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 0), ("VALIGN", (0, 0), (-1, -1), "TOP")]))
    return [Spacer(1, 3), row, Spacer(1, 4)]


def recto():
    """Page break, plus a blank page if needed so the next part starts on a right-hand (odd) page."""
    return [PageBreak(), DocIf("doc.page % 2 == 0", [PageBreak()])]


def story(shot_dir: Path, version: str, date: str) -> list:
    labels = i18n_labels()
    s = [Spacer(1, 38 * mm), Paragraph("Gaggenau Oven", ST["cover_t"]), Spacer(1, 6 * mm),
         Paragraph(" · ".join(escape(T[l]["title"]) for l in ORDER), ST["cover_s"]), Spacer(1, 12 * mm)]
    cover = shot_dir / "fr_main.png"
    if cover.exists():
        t = screenshot(cover, 120 * mm)
        t.hAlign = "CENTER"
        s.append(t)
    s += [Spacer(1, 14 * mm), Paragraph("EB 838 · WT32-SC01 Plus", ST["cover_v"]),
          Paragraph(f"Firmware {version} · {date}", ST["cover_v"]), NextPageTemplate("body"), *recto()]

    toc = TableOfContents(levelStyles=[ST["toc0"], ST["toc1"]], dotsMinLevel=0)
    s += [Paragraph(" · ".join(escape(T[l]["contents"]) for l in ORDER), ST["toch"]), toc]

    for lang in ORDER:
        t = T[lang]
        s += recto()
        s += [Anchor(0, f"{t['lang']} — {t['title']}", f"lang_{lang}"),
              Paragraph(escape(t["lang"]), ST["h1"]), Paragraph(escape(t["title"]), ST["h1sub"]),
              Paragraph(escape(t["intro"]), ST["intro"])]
        for key, shots in SECTIONS:
            heading, text = t[key]
            block = [Anchor(1, heading, f"{lang}_{key}"), Paragraph(escape(heading), ST["h2"])]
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
    doc.multiBuild(story(shot_dir, version, now.strftime("%Y-%m-%d")))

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
