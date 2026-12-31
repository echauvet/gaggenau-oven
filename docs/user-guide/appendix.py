"""Appendix at the very end of the guide, in English only: exploded views of the whole oven and list of its parts.
The pictures are renderings of the owner's own 3D model of the oven, drawn after the Gaggenau spare parts
documentation (no page of it is copied here). Positions and numbers are those of that documentation."""
from pathlib import Path

from reportlab.lib import colors
from reportlab.lib.units import mm
from reportlab.lib.utils import ImageReader
from reportlab.platypus import Flowable, PageBreak, Paragraph, Spacer, Table

from exploded import POSITIONS, Exploded

HERE = Path(__file__).resolve().parent
ACCENT = colors.HexColor("#D9570F")
HAIRLINE = colors.HexColor("#D8D4CD")
TITLE = "Exploded views and parts"
INTRO = ("The whole oven, taken apart, to name a part and to find it; this is not a repair manual. The numbers are the "
         "positions of the Gaggenau spare parts documentation, the letters are ours. Touch a label to reach its line in the "
         "parts list; touch a number of the list to come back. Not to scale: small parts are enlarged, some places are indicative.")
WARNING = ("<b>Danger of electric shock.</b> Behind the front glass and the casing, parts carry mains voltage. Only a "
           "qualified professional may open the oven, with the power supply disconnected.")
NOTE = ("* Position deduced from the drawing. Part numbers are given for information only: have the supplier confirm them "
        "for your oven (EB 838-120) before ordering.")

# Callouts of each picture: position, x and y from 0 to 1 from its top left corner
MARKS = {
    "front": [
        ("1 · 2", 0.53, 0.061), ("160", 0.562, 0.165), ("101*", 0.45, 0.225), ("133", 0.4, 0.305),
        ("B", 0.629, 0.316), ("163", 0.694, 0.338), ("172", 0.431, 0.403), ("19", 0.199, 0.334),
        ("24", 0.109, 0.68), ("132", 0.36, 0.6), ("13", 0.332, 0.808), ("107", 0.42, 0.55), ("A", 0.72, 0.49),
        ("30", 0.82, 0.44), ("15", 0.95, 0.43), ("159", 0.86, 0.543), ("130 · 131", 0.84, 0.72),
        ("138", 0.972, 0.688), ("141", 0.56, 0.632), ("139", 0.545, 0.7), ("165", 0.637, 0.944),
        ("145", 0.81, 0.917)],
    "rear": [
        ("1 · 2", 0.536, 0.055), ("160", 0.495, 0.231), ("101*", 0.62, 0.22), ("133", 0.6, 0.3),
        ("B", 0.453, 0.175), ("30", 0.273, 0.26), ("176", 0.33, 0.4), ("159", 0.236, 0.4), ("14", 0.489, 0.4),
        ("24", 0.108, 0.697), ("132", 0.76, 0.52), ("107", 0.56, 0.58), ("172", 0.665, 0.525),
        ("147", 0.64, 0.655), ("127", 0.725, 0.688)],
    "casing": [
        ("1 · 2", 0.494, 0.062), ("24", 0.111, 0.575), ("19", 0.275, 0.319), ("13", 0.42, 0.743),
        ("12", 0.966, 0.57), ("160", 0.539, 0.207), ("3", 0.484, 0.492), ("4 · 5", 0.131, 0.296),
        ("170", 0.439, 0.648), ("175", 0.608, 0.375), ("177", 0.688, 0.91), ("180", 0.559, 0.23),
        ("181", 0.569, 0.43), ("182", 0.743, 0.285), ("183", 0.25, 0.285), ("102", 0.479, 0.308),
        ("110", 0.519, 0.704), ("103", 0.554, 0.542), ("150", 0.385, 0.324), ("184", 0.459, 0.525)],
    "insulation": [
        ("133", 0.48, 0.238), ("132*", 0.537, 0.788), ("132", 0.668, 0.543), ("135 · 136", 0.255, 0.668),
        ("101*", 0.485, 0.096), ("107", 0.506, 0.488), ("116 · 117", 0.725, 0.27)],
    "heating": [
        ("172", 0.313, 0.179), ("172", 0.327, 0.681), ("152", 0.731, 0.158), ("125", 0.313, 0.495),
        ("105", 0.609, 0.577), ("106", 0.652, 0.435), ("140", 0.652, 0.621), ("141", 0.688, 0.561),
        ("139", 0.645, 0.773), ("139", 0.659, 0.354), ("147", 0.176, 0.457), ("127", 0.053, 0.435),
        ("18", 0.587, 0.212), ("14", 0.594, 0.049), ("124", 0.645, 0.877)],
    "hotair": [
        ("172", 0.509, 0.086), ("172", 0.504, 0.933), ("147", 0.498, 0.653), ("127", 0.093, 0.833),
        ("161", 0.701, 0.466), ("109", 0.42, 0.725), ("115", 0.301, 0.588), ("149", 0.864, 0.122),
        ("111", 0.605, 0.438), ("112", 0.465, 0.38), ("113", 0.599, 0.667), ("114", 0.465, 0.603),
        ("123", 0.442, 0.236), ("148", 0.734, 0.129), ("174", 0.301, 0.667), ("178", 0.369, 0.035)],
    "door": [
        ("159", 0.156, 0.222), ("138", 0.953, 0.339), ("145", 0.534, 0.869), ("164", 0.068, 0.092),
        ("165", 0.104, 0.881), ("130 · 131", 0.513, 0.404), ("155", 0.29, 0.551), ("156", 0.606, 0.822)],
    "inside": [
        ("163", 0.278, 0.084), ("159", 0.617, 0.431), ("144", 0.684, 0.909), ("179", 0.029, 0.368),
        ("128", 0.176, 0.352), ("164", 0.882, 0.173), ("162658", 0.922, 0.846), ("165", 0.831, 0.898),
        ("176", 0.72, 0.45), ("143*", 0.701, 0.215), ("129", 0.458, 0.756), ("157", 0.944, 0.131),
        ("166", 0.876, 0.074), ("167", 0.826, 0.951), ("168", 0.181, 0.441), ("169", 0.922, 0.972),
        ("171", 0.882, 0.011)],
    "panel": [
        ("163", 0.424, 0.072), ("30", 0.399, 0.495), ("15", 0.956, 0.593), ("B", 0.239, 0.111),
        ("6", 0.021, 0.662), ("6", 0.797, 0.308), ("26 · 27", 0.441, 0.278), ("26 · 27", 0.436, 0.809),
        ("16", 0.713, 0.455), ("17", 0.554, 0.052), ("25", 0.751, 0.426), ("23", 0.814, 0.475),
        ("29", 0.855, 0.514), ("10", 0.566, 0.74), ("11", 0.47, 0.848), ("120", 0.084, 0.269),
        ("121", 0.051, 0.416), ("A", 0.24, 0.6)],
}
# Pages of views: title, picture (None = drawing of exploded.py), width in mm, note. "+" = same page as the one before
VIEWS = [
    ("Whole oven, front", "front", 128, ""),
    ("Whole oven, rear", "rear", 138, "The back wall, its insulation and its galvanized sheet are not shown, so that the "
     "hot-air fan and its ring heating element can be seen."),
    ("Casing", "casing", 136, "Outer sheets, rails, brackets and mains connection, without the cavity nor its insulation."),
    ("Insulation", "insulation", 132, "Seen from the rear: rock wool mats around the cavity, then galvanized sheets."),
    ("Heating elements and accessories", "heating", 128, "The cavity is not shown. The removable heating element is drawn in "
     "its two places; the oven has only one. Bottom heat or grill, it is the same part."),
    ("Hot air, rear of the cavity", "hotair", 136, "Seen from the rear: back wall of the cavity, ring heating element, fan, "
     "and the small parts around them."),
    ("Door, outside", "door", 132, ""),
    ("Door, inside", "inside", 132, "Seen from the cavity: hinges, gasket, catch, and the small parts of their fixings."),
    ("Control panel", "panel", 136, ""),
    ("+Touch control, behind the front glass", None, "panel", "Simplified drawing. The touch screen fills the window of the "
     "original timer and is bonded behind the 3 mm glass."),
    ("Inside of the oven", None, "cavity", "Simplified drawing: what can be taken out by hand, once the oven is cold."),
]
# Names in the legends, where that of the list does not say enough
NAMES = {
    "A": "Touch screen, in place of the timer", "B": "Relay and probe boards", "1 · 2": "Cover sheets of the casing",
    "4 · 5": "Distance pieces", "6": "End pieces", "18": "Thermostat: its bulb in the cavity", "26 · 27": "Decorative strips",
    "30": "Control panel, with its 3 mm glass", "101*": "Galvanized cover sheet", "107": "Oven cavity", "116 · 117": "Sealing strips",
    "130 · 131": "Glass door", "132": "Insulation, sides", "132*": "Insulation, bottom", "133": "Insulation, top",
    "135 · 136": "Insulation, rear", "143*": "Hinge reinforcement plate, upper", "139": "Removable heating element, 2500 W: above = grill, below = bottom heat",
    "152": "Oven lamp", "160": "Thermal protector", "172": "Sockets of the heating element: top = grill, bottom = bottom heat",
    "176": "Door filling sheet", "138": "Door handle", "141": "Rack", "159": "Door gasket"}

PER_PAGE = 76                               # parts on a page of the list, in two columns
# Position, name, Gaggenau number
PARTS_LIST = [
    ("1", "Cover sheet", "292267"),
    ("2", "Cover sheet", "292260"),
    ("3", "Connecting panel", "291984"),
    ("4", "Distance piece", "321158"),
    ("5", "Distance piece", "156554"),
    ("6", "End piece (black / white)", "156824 / 097993"),
    ("7", "Spring", "320849"),
    ("9", "Fixing sheet", "320962"),
    ("10", "Retaining spring", "156756"),
    ("11", "Holder", "156959"),
    ("12", "Fixing rail, right (black / white)", "292221 / 290947"),
    ("13", "Fixing rail, left (black / white)", "292222 / 290948"),
    ("14", "Insulating hose of the thermostat capillary", "323739"),
    ("15", "Knob (black / white)", "157252 / 157253"),
    ("16", "Signal light", "156532"),
    ("17", "Signal light", "156506"),
    ("18", "Thermostat", "097798"),
    ("19", "Back wall of the casing", "211338"),
    ("20", "Switch", "156615"),
    ("21", "Switch holder", "292282"),
    ("22", "Timer, replaced by the touch screen (A)", "097905"),
    ("22a", "Timer knobs, white (×2), removed with the timer", "322588"),
    ("23", "Washer", "156781"),
    ("24", "Side wall of the casing", "291922"),
    ("25", "Graduated dial", "156898"),
    ("26", "Decorative strip", "290811"),
    ("27", "Decorative strip", "290809"),
    ("29", "Knob gasket (-110)", "320119"),
    ("30", "Control panel, complete", "290879"),
    ("101", "Cover sheet", "291874"),
    ("102", "Cover sheet", "097766"),
    ("103", "Connecting terminal", "210669"),
    ("105", "Side frame (rack guides)", "291911"),
    ("106", "Baking tray", "291035"),
    ("107", "Oven cavity (muffle)", "233258"),
    ("108", "Ventilation grid", "290799"),
    ("109", "Blind plug (unused socket)", "155739"),
    ("110", "Bottom sheet", "211477"),
    ("111", "Bolt", "321241"),
    ("112", "Bolt", "320714"),
    ("113", "Bolt", "320814"),
    ("114", "Bolt", "321243"),
    ("115", "Jumper", "321194"),
    ("116", "Sealing strip", "156560"),
    ("117", "Sealing strip", "155807"),
    ("118", "Gasket of the sockets 172", "321231"),
    ("119", "Gasket of the heating element 147", "155791"),
    ("120", "Diode", "155684"),
    ("121", "Diode holder", "320681"),
    ("123", "Spring", "155751"),
    ("124", "Grease tray", "210853"),
    ("125", "Grease filter", "291304 (now 00097237)"),
    ("126", "Flange of the sockets 172", "156828"),
    ("127", "Hot-air fan with motor", "098431"),
    ("128", "Door catch pin", "321197"),
    ("129", "Set screw", "320813"),
    ("130", "Door glass", "211431"),
    ("131", "Door glass, inner", "211411"),
    ("132", "Rock wool mat", "292734"),
    ("133", "Rock wool mat", "292737"),
    ("135", "Rock wool mat", "292872"),
    ("136", "Rock wool mat", "292873"),
    ("138", "Door handle, white", "291236"),
    ("139", "Removable heating element, 2500 W", "291957"),
    ("140", "Grill pan", "291071"),
    ("141", "Rack, 430 × 328 mm", "292352"),
    ("142", "Fixing sheet", "320847"),
    ("143", "Hinge reinforcement plate, upper *", "098194"),
    ("144", "Hinge reinforcement plate, lower", "098195"),
    ("145", "Lower door strip", "291147"),
    ("146", "Fixing rail (black / white)", "291149 / 291150"),
    ("147", "Ring heating element, 2200 W", "097860"),
    ("148", "Cap", "321201"),
    ("149", "Terminal connector, 2 poles", "156318"),
    ("150", "Grommet", "156455"),
    ("151", "Bulb of the oven lamp", "156502"),
    ("152", "Oven lamp, complete (glass, socket, bulb)", "156947 (BSH 00650242)"),
    ("153", "Lamp socket", "157451"),
    ("154", "Lamp glass", "157440"),
    ("155", "Strip", "292484"),
    ("156", "Strip", "292486"),
    ("157", "Nut", "155787"),
    ("158", "Gasket", "097812"),
    ("159", "Door gasket (side / all around)", "211371 / 097817"),
    ("160", "Thermal protector (100 °C green / 65 °C)", "156408 / 322686"),
    ("161", "Back wall of the cavity, complete", "210966"),
    ("162", "Rear panel", "211336"),
    ("163", "Door safety switch", "157185"),
    ("164", "Door hinge, upper", "097154"),
    ("165", "Door hinge, lower", "155553"),
    ("166", "Washer", "321239"),
    ("167", "Washer", "321271"),
    ("168", "Snap-in nut", "321169"),
    ("169", "Screw", "155398"),
    ("170", "Side panel", "290806"),
    ("171", "Securing ring", "321195"),
    ("172", "Socket of the removable heating element", "156830"),
    ("173", "Plug", "321269"),
    ("174", "Stopper", "321152"),
    ("175", "Dividing sheet", "291969"),
    ("176", "Door filling sheet (gasket 159 side / all around)", "210755 / 210756"),
    ("177", "Base", "518270"),
    ("178", "Connector", "155770"),
    ("179", "Door catch", "155633"),
    ("180", "Bracket", "156364"),
    ("181", "Bracket", "320689"),
    ("182", "Bracket", "321680"),
    ("183", "Bracket", "323216"),
    ("184", "Cable strain relief", "156380"),
    ("—", "Door, complete", "210629"),
    ("—", "Insulation, complete", "291548"),
    ("162658", "Hinge spacer, brass", "00162658"),
    ("A", "Touch screen of the control, in place of the timer 22", "not Gaggenau"),
    ("B", "Relay and probe boards of the control", "not Gaggenau"),
    ("C", "Knurled nut of the side frame (×2)", "—"),
    ("D", "Catalytic side panel (×2)", "—"),
]


def part_key(pos: str) -> str:
    """Bookmark of the line of a part in the list, from a label such as "130 · 131" or "101*" (the first one)"""
    return "part_" + pos.split(" ")[0].rstrip("*")


class Callouts(Flowable):
    """Picture with its positions on both sides, each joined to its part by a thin line."""

    SIDE, ROW = 17 * mm, 6.4 * mm

    def __init__(self, picture: str, marks: list, pic_w: float):
        super().__init__()
        self.picture, self.marks, self.pic_w = str(HERE / picture), marks, pic_w
        w, h = ImageReader(self.picture).getSize()
        self.pic_h = pic_w * h / w

    def wrap(self, avail_w, _avail_h):
        self.width = avail_w
        return avail_w, self.pic_h

    def column(self, marks: list) -> list:
        """Heights of the labels of one side: as close as possible to their parts, never one over another"""
        ys = []
        for *_, y in marks:
            ys.append(min(self.pic_h * (1 - y), ys[-1] - self.ROW if ys else self.pic_h - self.ROW / 2))
        low = self.ROW / 2
        for i in range(len(ys) - 1, -1, -1):
            ys[i] = max(ys[i], low)
            low = ys[i] + self.ROW
        return ys

    def draw(self):
        c = self.canv
        left = (self.width - self.pic_w) / 2
        c.drawImage(self.picture, left, 0, self.pic_w, self.pic_h)
        order = sorted(self.marks, key=lambda m: m[1])
        half = len(order) // 2
        for marks, x, inner in ((order[:half], 0, 1), (order[half:], self.width - self.SIDE, 0)):
            marks = sorted(marks, key=lambda m: m[2])
            for (pos, px, py), y in zip(marks, self.column(marks)):
                w = max(9 * mm, c.stringWidth(pos, "Body-Bold", 8.5) + 3.4 * mm)
                bx = x if inner else self.width - w
                to = (left + px * self.pic_w, self.pic_h * (1 - py))
                c.setStrokeColor(ACCENT)
                c.setLineWidth(0.6)
                c.line(bx + w if inner else bx, y, *to)
                c.setFillColor(colors.white)
                c.circle(*to, 1 * mm, stroke=0, fill=1)
                c.setFillColor(ACCENT)
                c.circle(*to, 0.7 * mm, stroke=0, fill=1)
                c.roundRect(bx, y - 2.5 * mm, w, 5 * mm, 2.5 * mm, stroke=0, fill=1)
                c.setFillColor(colors.white)
                c.setFont("Body-Bold", 8.5)
                c.drawCentredString(bx + w / 2, y - 3, pos)
                c.linkRect("", part_key(pos), (bx, y - 3 * mm, bx + w, y + 3 * mm), relative=1, thickness=0)


def columns(cells: list, count: int, width: float) -> Table:
    """Cells laid out in columns, read downwards"""
    rows = -(-len(cells) // count)
    cells = cells + [""] * (rows * count - len(cells))
    return Table([[cells[c * rows + r] for c in range(count)] for r in range(rows)], colWidths=[width / count] * count,
                 style=[("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 4 * mm),
                        ("TOPPADDING", (0, 0), (-1, -1), 0.6), ("BOTTOMPADDING", (0, 0), (-1, -1), 0.6),
                        ("VALIGN", (0, 0), (-1, -1), "TOP")])


def key(positions, style) -> list:
    """Legend of a view, each line linked to the parts list"""
    names = {pos: name for pos, name, _ in PARTS_LIST} | NAMES
    number = lambda p: (not p[0].isalpha(), int("".join(ch for ch in p.split(" ")[0] if ch.isdigit()) or 0), p)
    return [Paragraph(f'<a href="#{part_key(p)}"><font name="Body-Bold" color="#D9570F">{p}</font>&nbsp;&nbsp;{names.get(p) or names[p.rstrip("*")]}</a>', style)
            for p in sorted(set(positions), key=number)]


def pages(st: dict, width: float, heading, shot: str) -> list:
    """heading(text, key): chapter title with its bookmark; shot: picture on the touch screen of the drawing"""
    small = st["cell"].clone("part", fontSize=7.8, leading=9.6)
    head = st["cell"].clone("part_h", fontName="Body-Bold", fontSize=7.8, leading=9.6, textColor=ACCENT)
    s = [Spacer(1, 2 * mm), Paragraph(WARNING, st["body"])]
    first_view = {}                                  # part -> first view that shows it
    for n, (title, picture, size, note) in enumerate(VIEWS):
        if n and title[0] != "+":
            s.append(PageBreak())
        s += heading(title.lstrip("+"), f"appendix_{n}")
        if note:
            s.append(Paragraph(note, st["body"]))
        if picture:
            positions = [m[0] for m in MARKS[picture]]
            s.append(Callouts(f"exploded_{picture}.jpg", MARKS[picture], size * mm))
        else:
            positions = POSITIONS[size]
            s.append(Exploded(size, shot, part_key))
        s += [Spacer(1, 4 * mm), columns(key(positions, small), 3, width)]
        for p in positions:
            for one in p.rstrip("*").split(" · "):
                first_view.setdefault(one, f"appendix_{n}")
    s += [PageBreak(), *heading("Parts list", "appendix_parts"), Paragraph(NOTE, st["body"]), Spacer(1, 1 * mm)]

    def position(pos):                               # target of the labels, and way back to the view
        anchor = f'<a name="{part_key(pos)}"/>' if pos != "—" else ""
        view = first_view.get(pos)
        return anchor + (f'<a href="#{view}"><font name="Body-Bold" color="#D9570F">{pos}</font></a>' if view else pos)
    rows = [[Paragraph(v, small) for v in (position(pos), name, ref)] for pos, name, ref in PARTS_LIST]
    title = [Paragraph(t, head) for t in ("Pos.", "Part", "Gaggenau no.")]
    w = (width - 6 * mm) / 2
    cols = [11 * mm, w - 38 * mm, 27 * mm]
    for first in range(0, len(rows), PER_PAGE):       # one table a page, so that each page reads column by column
        page = rows[first:first + PER_PAGE]
        half = -(-len(page) // 2)
        page += [["", "", ""]] * (2 * half - len(page))
        table = [title + [""] + title] + [page[i] + [""] + page[half + i] for i in range(half)]
        s += [PageBreak()] if first else []
        s.append(Table(table, colWidths=cols + [6 * mm] + cols,
                       style=[("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 2),
                              ("TOPPADDING", (0, 0), (-1, -1), 1.2), ("BOTTOMPADDING", (0, 0), (-1, -1), 1.8),
                              ("VALIGN", (0, 0), (-1, -1), "TOP"), ("LINEBELOW", (0, 0), (2, -1), 0.3, HAIRLINE),
                              ("LINEBELOW", (4, 0), (6, -1), 0.3, HAIRLINE)]))
    return s
