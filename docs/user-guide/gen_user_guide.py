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
from reportlab.platypus import (BaseDocTemplate, Flowable, Frame, HRFlowable, Image, KeepTogether,
                                NextPageTemplate, PageBreak, PageTemplate, Paragraph, Spacer, Table,
                                TableStyle)

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
import appendix  # noqa: E402
from guide_text import CHART, I18N_ORDER, LABELS, ORDER, PUBLISHER, SECTIONS, SIGNALS, T, UNITS  # noqa: E402

TITLE = "Gaggenau EB 838 – User Guide"
AUTHOR = "ENENSYS Technologies"
SUBJECT = "User guide of the Gaggenau EB 838 oven touch-screen controller, in nine languages, with exploded views and parts list"
KEYWORDS = ("Gaggenau, EB 838, oven, touch screen, ESPHome, user guide, exploded views, parts list, Bluetooth probe, Home Assistant, "
            "MCP, AI assistant, "
            "English, Elsässisch, Français, Deutsch, Español, Português, Italiano, Hrvatski, Українська")
ACCENT = colors.HexColor("#D9570F")       # copper of the screen, darker to be read on white
LINK = 'color="#1C1C1E" underline="1" ucolor="#B9B5AE" uwidth="0.5"'   # links in the text: discreet, a thin grey line
COPPER = colors.HexColor("#FF8A2B")       # the same on black
BLACK = colors.HexColor("#0B0B0C")
INK = colors.HexColor("#1C1C1E")
GREY = colors.HexColor("#77736D")         # warm grey, like brushed steel
SILVER = colors.HexColor("#B9B5AE")       # secondary text on black
HAIRLINE = colors.HexColor("#D8D4CD")
SIGNAL_COLOR = "#5B6670"   # one calm slate for every signal word (white text readable on it): the word tells the level
BAND_H = 66 * mm                          # black band at the top of the first page of a language
NOTICE = "Independent project, not affiliated with or endorsed by Gaggenau."
PAGE_W, PAGE_H = A4
MARGIN = 20 * mm
# Numbered marks on the main screen, in screen pixels (480x320), in the order of the "main" legend
MARKS = [(20, 22), (13, 181), (222, 44), (458, 156), (30, 287), (312, 20)]
# How each page is opened: the screen before it and the point touched there, in screen pixels (None: opens by itself)
MENU_TILES = {"settings": (66, 120), "sound": (180, 120), "theme": (298, 120), "settime": (407, 120),
              "probe": (66, 245), "wifi": (180, 245), "power": (298, 245), "info": (407, 245)}
TOUCHED = {"setpoint": ("main", (97, 137)), "timer": ("main", (333, 190)), "menu": ("main", (361, 21)),
           "alarm": ("probe", (91, 203)), "autotune": ("power", (295, 26)),
           **{shot: ("menu", point) for shot, point in MENU_TILES.items()}}
BEFORE_W = 26 * mm                         # that small screen
SHOT_W = (PAGE_W - 2 * MARGIN - 8 * mm) / 2 - 3  # 3 = bezel; two screenshots side by side
# Everything that names another chapter opens it: screen labels...
LABEL_LINKS = {
    "BTN_START": "cook", "BTN_STOP": "main", "MODE_FAN": "main", "MODE_CONVECTION": "elements",
    "MODE_BOTTOM": "elements", "OVEN_GRILL": "elements", "STATE_COOLING": "main", "SET_TITLE": "menu",
    "SET_TAB_SCREEN": "menu", "SET_TOUCH": "menu", "SET_TAB_SOUND": "sound", "SET_TAB_THEME": "sound",
    "SET_TAB_OVEN": "elements", "SET_TAB_INFO": "info", "AT_TITLE": "info", "REBOOT": "info", "RESET_ALL": "info",
    "MENU_WIFI": "wifi", "WIFI_DISCONNECT": "wifi", "BLE_BTN_SCAN": "probe", "ALARM_LO": "alarm", "ALARM_HI": "alarm",
    "ALERT_BLOCKED": "alert", "ORDER_TITLE": "remote", "SETTIME_LATER": "time"}
# ... and the titles of the steps, marks and troubleshooting lines, in their order (None: no chapter)
TITLE_LINKS = {
    "first": [None, "menu", "wifi", "time"],
    "cook": ["alert", "elements", "setpoint", "setpoint", "main"],
    "main": ["setpoint", "probe", "elements", "setpoint", "cook", "menu"],
    "trouble": ["alert", "info", "elements", "wifi", "probe", "menu", "wifi", "info"]}
ONE_SHOT_W = SHOT_W * 0.84                 # a screenshot alone, beside its text
PHONE_W = 31 * mm                          # captive portal on a phone (390x900), two of them beside the Wi-Fi text
PORTAL_FR = ("fr", "als")                  # the portal is in French or English: English for the other languages

FONTS = Path("C:/Windows/Fonts")
for name, file in (("Body", "segoeui.ttf"), ("Body-Bold", "seguisb.ttf"), ("Body-Italic", "segoeuii.ttf"),
                   ("Body-Light", "segoeuil.ttf"), ("Signs", "seguisym.ttf")):
    pdfmetrics.registerFont(TTFont(name, str(FONTS / file)))
pdfmetrics.registerFontFamily("Body", normal="Body", bold="Body-Bold", italic="Body-Italic",
                              boldItalic="Body-Bold")

ST = {
    "body": ParagraphStyle("body", fontName="Body", fontSize=9.3, leading=14, textColor=INK, spaceAfter=4),
    "step": ParagraphStyle("step", fontName="Body", fontSize=9.3, leading=14, textColor=INK, spaceAfter=4,
                           leftIndent=8 * mm, bulletIndent=0, bulletFontName="Body-Light", bulletFontSize=14,
                           bulletColor=ACCENT),
    "bullet": ParagraphStyle("bullet", fontName="Body", fontSize=9.3, leading=14, textColor=INK, spaceAfter=4,
                             leftIndent=8 * mm, bulletIndent=1 * mm, bulletFontName="Body-Bold", bulletFontSize=9.3,
                             bulletColor=ACCENT),
    "warning": ParagraphStyle("warning", fontName="Body", fontSize=8.8, leading=12.2, textColor=INK, spaceAfter=2.5,
                              leftIndent=6 * mm, bulletIndent=1 * mm, bulletFontName="Body-Bold", bulletFontSize=8.8,
                              bulletColor=ACCENT),
    "legend": ParagraphStyle("legend", fontName="Body", fontSize=8.8, leading=12.4, textColor=INK, spaceAfter=3.5,
                             leftIndent=6 * mm, bulletIndent=0, bulletFontName="Body-Bold", bulletFontSize=9.5,
                             bulletColor=ACCENT),
    "cell": ParagraphStyle("cell", fontName="Body", fontSize=8.8, leading=12, textColor=INK),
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


def fill(text: str, labels: dict, lang: str, section: str) -> str:
    """Escapes for the Paragraph markup, then quotes the screen labels in bold; those explained in
    another chapter are links, and so are the web addresses.
    No line break before « : ; ! ? » after a space, inside quotes, nor between a number and its unit."""
    text = re.sub(r" (?=[:;!?»])|(?<=«) ", "\u00a0", text)
    text = re.sub(r"(?<=\d) (?=[\w°×])|(?<=×) ", "\u00a0", text)
    text = re.sub(r" (?=[>–—] )", "\u00a0", text)

    def label(m):
        quoted = f"<b>{escape(labels[m.group(1)])}</b>"
        return link(quoted, lang, LABEL_LINKS.get(m.group(1)), section)
    text = re.sub(r"\{(\w+)\}", label, escape(text))
    text = text.replace("▶", '<font name="Signs">▶</font>')   # not in Segoe UI
    return re.sub(r"http://[\d.]+\d", lambda m: f'<a href="{m.group(0)}" {LINK}>{m.group(0)}</a>', text)


def link(markup: str, lang: str, target, section: str) -> str:
    """Markup that opens the chapter target, unchanged if there is none or if it is the current one."""
    if target in (None, section):
        return markup
    return f'<a href="#{lang}_{target}" {LINK}>{markup}</a>'


def titled(n: int, title: str, body: str, labels: dict, lang: str, section: str) -> str:
    """« Title — text » of a step or of a mark; the title opens its chapter."""
    return f"{title_link(n, title, labels, lang, section)} — {fill(body, labels, lang, section)}"


def title_link(n: int, title: str, labels: dict, lang: str, section: str) -> str:
    """Bold title number n; its labels are plain text here, the title is one link."""
    plain = re.sub(r"\{(\w+)\}", lambda m: escape(labels[m.group(1)]), escape(title))
    return link(f"<b>{plain}</b>", lang, TITLE_LINKS[section][n - 1], section)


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

    ROW_H, HEAD_H, APPENDIX_H = 3.02 * mm, 7.6 * mm, 13 * mm

    def wrap(self, avail_w, _avail_h):
        self.col_w = (avail_w - (self.COLS - 1) * self.GAP) / self.COLS
        self.block_h = self.HEAD_H + len(SECTIONS) * self.ROW_H
        rows = -(-len(ORDER) // self.COLS)
        self.width, self.height = avail_w, rows * self.block_h + (rows - 1) * self.GAP + self.APPENDIX_H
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
        c.linkRect(text, key, (x, y - 1 * mm, x + self.col_w, y + self.ROW_H - 1 * mm), relative=1, thickness=0)

    def draw(self):
        c = self.canv
        for i, lang in enumerate(ORDER):
            x = (i % self.COLS) * (self.col_w + self.GAP)
            y = self.height - (i // self.COLS) * (self.block_h + self.GAP) - 4.5 * mm
            self.line(x, y, T[lang]["lang"], f"lang_{lang}", "Body-Light", 14, colors.white)
            c.setStrokeColor(colors.HexColor("#3A3A3D"))
            c.setLineWidth(0.5)
            c.line(x, y - 2 * mm, x + self.col_w, y - 2 * mm)
            for n, (key, _kind, _shots) in enumerate(SECTIONS):
                self.line(x, y - self.HEAD_H + 1.2 * mm - n * self.ROW_H, T[lang][key][0], f"{lang}_{key}", "Body", 7.4, SILVER)
        for i, lang in enumerate(appendix.ORDER):    # exploded views and parts
            t, x = appendix.TEXT[lang], i * (self.col_w + self.GAP)
            self.line(x, 4 * mm, t["name"], f"lang_appendix_{lang}", "Body-Light", 14, colors.white)
            c.setFillColor(SILVER)
            c.setFont("Body", 7.4)
            c.drawString(x, 0.5 * mm, f"{t['title']} ({t['lang']})")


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
        canv.drawString(MARGIN, top, "GAGGENAU EB 838", charSpace=1.6)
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
                self.contents = T[flowable.key.split("_")[-1]]["contents"]   # lang_fr, lang_appendix_fr


def screenshot(path: Path, width: float, ratio: float = 320 / 480) -> Table:
    """Screenshot with a thin black bezel, like the glass of the real screen."""
    img = Image(str(path), width=width, height=width * ratio)
    t = Table([[img]], colWidths=[width + 3], rowHeights=[width * ratio + 3])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), colors.black), ("LEFTPADDING", (0, 0), (-1, -1), 1.5),
                           ("RIGHTPADDING", (0, 0), (-1, -1), 1.5), ("TOPPADDING", (0, 0), (-1, -1), 1.5),
                           ("BOTTOMPADDING", (0, 0), (-1, -1), 1.5)]))
    return t


class Before(Flowable):
    """Small copy of the previous screen, a ring on the point touched, an arrow to the picture below."""

    ARROW_H = 4.5 * mm

    def __init__(self, path: Path, point: tuple):
        super().__init__()
        self.shot, self.point = screenshot(path, BEFORE_W), point

    def wrap(self, avail_w, avail_h):
        self.width, self.height = self.shot.wrap(avail_w, avail_h)
        self.height += self.ARROW_H
        return self.width, self.height

    def draw(self):
        c, k = self.canv, BEFORE_W / 480
        self.shot.drawOn(c, 0, self.ARROW_H)
        x, y = 1.5 + self.point[0] * k, self.height - 1.5 - self.point[1] * k
        c.saveState()
        c.setLineWidth(2.2)
        c.setStrokeColor(colors.white)
        c.circle(x, y, 2 * mm, stroke=1, fill=0)
        c.setLineWidth(1.2)
        c.setStrokeColor(ACCENT)
        c.setFillColor(ACCENT, alpha=0.45)
        c.circle(x, y, 2 * mm, stroke=1, fill=1)
        c.restoreState()
        c.setFillColor(ACCENT)
        mid, top = self.width / 2, self.ARROW_H - 1.2 * mm
        p = c.beginPath()
        p.moveTo(mid - 1.8 * mm, top)
        p.lineTo(mid + 1.8 * mm, top)
        p.lineTo(mid, top - 2 * mm)
        p.close()
        c.drawPath(p, stroke=0, fill=1)


def with_before(shot: str, width: float, lang: str, shot_dir: Path) -> list:
    """A screenshot, under the small screen that shows how it was opened."""
    picture = screenshot(shot_dir / f"{lang}_{shot}.png", width)
    picture.hAlign = "LEFT"
    if shot == "settime_first":   # after the choice of the language, tiles in the order of the guide
        n = ORDER.index(lang)
        before, point = "lang", (90 + 149 * (n % 3), 111 + 74 * (n // 3))
    elif shot in TOUCHED:
        before, point = TOUCHED[shot]
        if shot == "menu" and lang == "en":   # AM / PM moves the gear
            point = (334, 21)
    else:
        return [picture]
    return [Before(shot_dir / f"{lang}_{before}.png", point), picture]


class MarkedShot(Flowable):
    """Main screen with the numbers of its legend."""

    def __init__(self, path: Path, width: float, lang: str):
        super().__init__()
        self.shot = screenshot(path, width)
        self.shot_w, self.lang = width, lang

    def wrap(self, avail_w, avail_h):
        self.width, self.height = self.shot.wrap(avail_w, avail_h)
        return self.width, self.height

    def draw(self):
        c = self.canv
        self.shot.drawOn(c, 0, 0)
        k = self.shot_w / 480
        for n, (x, y) in enumerate(MARKS, 1):
            cx, cy = 1.5 + x * k, self.height - 1.5 - y * k
            c.setFillColor(colors.white)
            c.setStrokeColor(ACCENT)
            c.setLineWidth(1.2)
            c.circle(cx, cy, 2.3 * mm, stroke=1, fill=1)
            c.setFillColor(ACCENT)
            c.setFont("Body-Bold", 9)
            c.drawCentredString(cx, cy - 3.1, str(n))
            r = 3.5 * mm
            c.linkRect("", f"{self.lang}_{TITLE_LINKS['main'][n - 1]}", (cx - r, cy - r, cx + r, cy + r),
                       relative=1, thickness=0)


def side_by_side(left, right, right_w=SHOT_W + 3) -> Table:
    pair = Table([[left, right]], colWidths=[PAGE_W - 2 * MARGIN - right_w - 3 * mm, right_w + 3 * mm], hAlign="LEFT")
    pair.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (0, 0), 5 * mm),
                              ("RIGHTPADDING", (1, 0), (1, 0), 0), ("TOPPADDING", (0, 0), (-1, -1), 0),
                              ("LEFTPADDING", (1, 0), (1, 0), 3 * mm), ("VALIGN", (0, 0), (-1, -1), "TOP")]))
    return pair


def grid(rows: list, widths: tuple, repeat: int = 0) -> Table:
    """Table of markup texts with thin lines between the rows. widths: shares of the page.
    repeat: title rows printed again on the next page."""
    table = Table([[Paragraph(c, ST["cell"]) for c in row] for row in rows],
                  colWidths=[(PAGE_W - 2 * MARGIN) * w for w in widths], repeatRows=repeat)
    table.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 4 * mm),
                               ("TOPPADDING", (0, 0), (-1, -1), 3), ("BOTTOMPADDING", (0, 0), (-1, -1), 5),
                               ("LINEBELOW", (0, 0), (-1, -1), 0.4, HAIRLINE), ("VALIGN", (0, 0), (-1, -1), "TOP")]))
    return table


def section_body(key: str, kind: str, text, shots: list, lang: str, labels: dict, shot_dir: Path) -> list:
    """Text and pictures of one section, by kind (see SECTIONS in guide_text.py)."""
    if kind == "bullets":
        return [Paragraph(fill(b, labels, lang, key), ST["bullet"], bulletText="•") for b in text]
    if kind == "table":
        rows = [[Paragraph(title_link(n, problem, labels, lang, key), ST["cell"]),
                 Paragraph(fill(cure, labels, lang, key), ST["cell"])] for n, (problem, cure) in enumerate(text, 1)]
        table = Table(rows, colWidths=[(PAGE_W - 2 * MARGIN) * w for w in (0.34, 0.66)])
        table.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 5 * mm),
                                   ("TOPPADDING", (0, 0), (-1, -1), 2.5), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
                                   ("LINEABOVE", (0, 0), (-1, -1), 0.4, HAIRLINE), ("VALIGN", (0, 0), (-1, -1), "TOP")]))
        return [table]
    if kind == "warnings":   # signal word on its color, title, then the warnings
        out = [Paragraph(fill(text[0], labels, lang, key), ST["body"])]
        for level, title, items in text[1:]:
            word = SIGNALS[lang][level]
            word_w = pdfmetrics.stringWidth(word, "Body-Bold", 8.5) + 5 * mm
            head = Table([[Paragraph(f'<font name="Body-Bold" size="8.5" color="white">{escape(word)}</font>', ST["cell"]),
                           Paragraph(f"<b>{escape(title)}</b>", ST["cell"])]],
                         colWidths=[word_w, PAGE_W - 2 * MARGIN - word_w], hAlign="LEFT")
            head.setStyle(TableStyle([("BACKGROUND", (0, 0), (0, 0), colors.HexColor(SIGNAL_COLOR)),
                                      ("LINEBELOW", (0, 0), (-1, -1), 0.8, colors.HexColor(SIGNAL_COLOR)),
                                      ("LEFTPADDING", (0, 0), (-1, -1), 2.5 * mm), ("RIGHTPADDING", (0, 0), (-1, -1), 0),
                                      ("TOPPADDING", (0, 0), (-1, -1), 1.5), ("BOTTOMPADDING", (0, 0), (-1, -1), 3.5)]))
            out.append(KeepTogether([Spacer(1, 1.5 * mm), head, Spacer(1, 1.5 * mm),
                                     *(Paragraph(fill(i, labels, lang, key), ST["warning"], bulletText="•") for i in items)]))
        return out
    if kind == "legal":   # publisher (dotted lines when empty), then name and text
        rows = [[f"<b>{escape(name)}</b>", escape(value) or f'<font color="#B9B5AE">{"." * 90}</font>']
                for name, value in zip(T[lang]["contact"], PUBLISHER.values())]
        rows += [[f"<b>{escape(name)}</b>", fill(value, labels, lang, key)] for name, value in text]
        return [grid(rows, (0.27, 0.73))]
    if kind == "specs":   # name, value
        return [grid([[f"<b>{escape(name)}</b>", fill(value, labels, lang, key)] for name, value in text], (0.3, 0.7))]
    if kind == "chart":   # lead, column titles, families of dishes with the values of CHART, closing note
        lead, titles, *families, note = text
        minutes, hours = UNITS.get(lang, ("min", "h"))
        head = lambda t: f'<font color="#D9570F">{escape(t)}</font>'
        cells = [[head(t) for t in titles]]
        family_rows = []
        for (family, *dishes), values in zip(families, CHART, strict=True):
            family_rows.append(len(cells))
            cells.append([f"<b>{head(family)}</b>", "", "", "", "", ""])
            for dish, (mode, level, celsius, time, core) in zip(dishes, values, strict=True):
                time = time.replace("h", hours) if "h" in time else f"{time} {minutes}"
                cells.append([f"<b>{escape(dish)}</b>", fill(mode, labels, lang, key), str(level), f"{celsius} °C", time,
                              f"{core} °C" if core else ""])
        table = grid(cells, (0.335, 0.21, 0.08, 0.145, 0.13, 0.1), repeat=1)
        table.setStyle(TableStyle([("TOPPADDING", (0, 0), (-1, -1), 1.2), ("BOTTOMPADDING", (0, 0), (-1, -1), 2.6),
                                   ("RIGHTPADDING", (2, 0), (-1, -1), 1 * mm),
                                   *(("NOSPLIT", (0, r), (-1, r + 2)) for r in family_rows)]))   # family with its dishes
        return [Paragraph(fill(lead, labels, lang, key), ST["body"]), table,
                Spacer(1, 2 * mm), Paragraph(fill(note, labels, lang, key), ST["body"])]
    if kind == "legend":
        if len(text) != len(MARKS):
            sys.exit(f"[{lang}] legend: {len(text)} texts for {len(MARKS)} marks")
        width = PAGE_W - 2 * MARGIN - 3
        items = [Paragraph(titled(n, title, body, labels, lang, key), ST["legend"], bulletText=str(n))
                 for n, (title, body) in enumerate(text, 1)]
        half = (len(items) + 1) // 2
        return [MarkedShot(shot_dir / f"{lang}_{shots[0]}.png", width * 0.88, lang), Spacer(1, 3 * mm),
                side_by_side(items[:half], items[half:])]
    if kind == "steps":   # lead, then numbered steps (bold title, text)
        return [Paragraph(fill(text[0], labels, lang, key), ST["body"]),
                *(Paragraph(titled(n, title, body, labels, lang, key), ST["step"], bulletText=f"{n}.")
                  for n, (title, body) in enumerate(text[1:], 1)),
                *shots_row(shots, lang, shot_dir)]
    par = Paragraph(fill(text, labels, lang, key), ST["body"])
    if kind == "phone":   # text over its screenshot on the left, the two steps on the phone on the right
        phones = [screenshot(p, PHONE_W, 900 / 390) for p in portal_shots(lang, shot_dir)]
        gap = 3 * mm
        right = Table([phones], colWidths=[PHONE_W + 3 + gap, PHONE_W + 3], hAlign="LEFT")
        right.setStyle(TableStyle([(f"{side}PADDING", (0, 0), (-1, -1), 0) for side in ("LEFT", "RIGHT", "TOP", "BOTTOM")]))
        left = [par, Spacer(1, 2 * mm), *with_before(shots[0], ONE_SHOT_W, lang, shot_dir)]
        return [side_by_side(left, right, 2 * (PHONE_W + 3) + gap), Spacer(1, 2)]
    if len(shots) == 1:   # text on the left, its screenshot on the right
        return [side_by_side(par, with_before(shots[0], ONE_SHOT_W, lang, shot_dir), ONE_SHOT_W + 3), Spacer(1, 2)]
    return [par, *shots_row(shots, lang, shot_dir)]


def portal_shots(lang: str, shot_dir: Path) -> list:
    """Captive portal: list of networks, then password."""
    return [shot_dir / f"portal_{'fr' if lang in PORTAL_FR else 'en'}_{step}.png" for step in ("list", "password")]


def shots_row(shots: list, lang: str, shot_dir: Path) -> list:
    """Two screenshots side by side (none: nothing)."""
    if not shots:
        return []
    cells = [with_before(s, SHOT_W, lang, shot_dir) for s in shots]
    row = Table([cells], colWidths=[SHOT_W + 3 + 8 * mm, SHOT_W + 3], hAlign="LEFT")
    row.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 0),
                             ("VALIGN", (0, 0), (-1, -1), "BOTTOM")]))
    return [Spacer(1, 3), row, Spacer(1, 4)]


def part(name: str, key: str, title: str, subtitle: str, intro: str) -> list:
    """Start of a language or of the appendix, on the black band"""
    return [Anchor(0, name, key),
            Table([[[Paragraph(escape(title), ST["h1"]), Paragraph(escape(subtitle), ST["h1sub"]),
                     Paragraph(escape(intro), ST["intro"])]]], colWidths=[PAGE_W - 2 * MARGIN],
                  rowHeights=[BAND_H - 24 * mm + 6 * mm],   # the frame starts 24 mm under the edge
                  style=[("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 0),
                         ("TOPPADDING", (0, 0), (-1, -1), 0), ("VALIGN", (0, 0), (-1, -1), "TOP")])]


def story(shot_dir: Path, version: str, date: str, pages: dict) -> list:
    labels = i18n_labels()
    missing = [f"{lang}_{shot}.png" for lang in ORDER for *_, shots in SECTIONS for shot in shots
               if not (shot_dir / f"{lang}_{shot}.png").exists()]
    missing += sorted({p.name for lang in ORDER for p in portal_shots(lang, shot_dir) if not p.exists()})
    if missing:
        sys.exit("missing screenshots: " + ", ".join(missing))
    s = [Spacer(1, 4 * mm), Paragraph("Gaggenau EB 838", ST["cover_t"]),
         HRFlowable(width=18 * mm, thickness=1.2, color=COPPER, hAlign="LEFT", spaceBefore=5 * mm, spaceAfter=6 * mm),
         Image(str(HERE / "cover.jpg"), width=PAGE_W, height=PAGE_W * 1640 / 2000),   # edge to edge (gen_cover.py)
         Spacer(1, 6 * mm), Paragraph(" · ".join(escape(T[l]["title"]) for l in ORDER), ST["cover_s"]),
          Spacer(1, 4 * mm), Paragraph(f"WT32-SC01 Plus · Firmware {version} · {date}<br/>"
                                       "Illustration: the actual oven may look different.", ST["cover_v"]),
          PageBreak()]

    title = " · ".join(dict.fromkeys(T[l]["contents"] for l in ORDER))   # each word once
    s += [Anchor(0, title, "contents"), Paragraph(escape(title), ST["contents"]), Spacer(1, 8 * mm),
          LanguageTiles(shot_dir, pages), PageBreak(), ChapterList(pages), NextPageTemplate("body")]

    for lang in ORDER:
        t = T[lang]
        s.append(PageBreak())
        s += part(f"{t['lang']} — {t['title']}", f"lang_{lang}", t["lang"], t["title"], t["intro"])
        for key, kind, shots in SECTIONS:
            heading, text = t[key]
            s.append(KeepTogether([Spacer(1, 3 * mm), Anchor(1, heading, f"{lang}_{key}"),
                                   Paragraph(escape(heading), ST["h2"]),
                                   *section_body(key, kind, text, shots, lang, labels[lang], shot_dir)]))
    for lang in appendix.ORDER:
        t = appendix.TEXT[lang]
        s.append(PageBreak())
        s += part(f"{t['name']} — {t['title']}", f"lang_appendix_{lang}", t["name"], t["title"], t["intro"])
        s += appendix.pages(lang, ST, PAGE_W - 2 * MARGIN,
                            lambda text, key: [Anchor(1, text, key), Paragraph(text, ST["h2"])],
                            str(shot_dir / f"{lang}_main.png"))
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
        # The XMP toolkit name is a library default too
        packet = pdf.Root.Metadata.read_bytes().replace(b'xmptk="pikepdf"', b'xmptk="ENENSYS"')
        pdf.Root.Metadata = pdf.make_stream(packet, Type=pikepdf.Name.Metadata, Subtype=pikepdf.Name.XML)
        pdf.Root.PageMode = pikepdf.Name.UseOutlines
        pdf.save(out, linearize=True, fix_metadata_version=True, deterministic_id=False)
    tmp.unlink()
    print(f"{out}  ({out.stat().st_size // 1024} KB)")


if __name__ == "__main__":
    main()
