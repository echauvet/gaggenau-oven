"""Appendix at the very end of the guide, in English only: exploded views of the whole oven and list of its parts.
The two pictures are renderings of the owner's own 3D model of the oven, drawn after the Gaggenau spare parts
documentation (no page of it is copied here). Positions and numbers are those of that documentation."""
from pathlib import Path

from reportlab.lib import colors
from reportlab.lib.units import mm
from reportlab.lib.utils import ImageReader
from reportlab.platypus import Flowable, PageBreak, Paragraph, Spacer, Table

HERE = Path(__file__).resolve().parent
ACCENT = colors.HexColor("#D9570F")
HAIRLINE = colors.HexColor("#D8D4CD")
TITLE = "Exploded views and parts"
INTRO = ("The whole oven, taken apart. This appendix helps to name a part and to find it; it is not a repair manual. "
         "The numbers are the positions of the Gaggenau spare parts documentation; A and B are the parts of the touch "
         "control. Not to scale; some positions are indicative.")
WARNING = ("<b>Danger of electric shock.</b> Behind the front glass and the casing, parts carry mains voltage. Only a "
           "qualified professional may open the oven, with the power supply disconnected.")
NOTE = ("* Position deduced from the drawing. Part numbers are given for information only: have the supplier confirm them "
        "for your oven (EB 838-120) before ordering.")

# Callouts: (position, name, x, y), x and y from 0 to 1 on the picture, from its top left corner
FRONT = [
    ("1 · 2", "Cover sheets of the casing", 0.53, 0.061), ("160", "Thermal protector", 0.562, 0.165),
    ("101*", "Galvanized cover sheet", 0.45, 0.225), ("133", "Insulation, top", 0.40, 0.305),
    ("B", "Relay and probe boards", 0.629, 0.316), ("163", "Door safety switch", 0.694, 0.338),
    ("172", "Socket of the heating element", 0.431, 0.403), ("19", "Back wall of the casing", 0.199, 0.334),
    ("24", "Side wall of the casing", 0.109, 0.68), ("132", "Insulation, sides", 0.36, 0.60),
    ("13", "Fixing rail", 0.332, 0.808), ("107", "Oven cavity", 0.42, 0.55),
    ("A", "Touch screen, in place of the timer", 0.72, 0.49), ("30", "Control panel", 0.82, 0.44),
    ("15", "Knob", 0.95, 0.43), ("159", "Door gasket", 0.86, 0.543), ("130 · 131", "Glass door", 0.84, 0.72),
    ("138", "Door handle", 0.972, 0.688), ("141", "Rack", 0.56, 0.632),
    ("139", "Removable heating element, here at the bottom", 0.545, 0.70), ("165", "Door hinge, lower", 0.637, 0.944),
    ("145", "Lower door strip", 0.81, 0.917)]
REAR = [
    ("1 · 2", "Cover sheets of the casing", 0.536, 0.055), ("160", "Thermal protector", 0.495, 0.231),
    ("101*", "Galvanized cover sheet", 0.62, 0.22), ("133", "Insulation, top", 0.60, 0.30),
    ("B", "Relay and probe boards", 0.453, 0.175), ("30", "Control panel", 0.273, 0.26),
    ("176", "Door filling sheet, inside of the door", 0.33, 0.40), ("159", "Door gasket", 0.236, 0.40),
    ("14", "Insulating hose of the thermostat", 0.489, 0.40), ("24", "Side wall of the casing", 0.108, 0.697),
    ("132", "Insulation, sides", 0.76, 0.52), ("107", "Oven cavity", 0.56, 0.58),
    ("172", "Sockets of the heating element: top for the grill, bottom for the bottom heat", 0.665, 0.525),
    ("147", "Ring heating element", 0.64, 0.655), ("127", "Hot-air fan", 0.725, 0.688)]

PER_PAGE = 80                               # parts on a page of the list, in two columns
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
]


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
        order = sorted(self.marks, key=lambda m: m[2])
        half = len(order) // 2
        for marks, x, inner in ((order[:half], 0, 1), (order[half:], self.width - self.SIDE, 0)):
            marks = sorted(marks, key=lambda m: m[3])
            for (pos, _name, px, py), y in zip(marks, self.column(marks)):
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


def columns(cells: list, count: int, width: float) -> Table:
    """Cells laid out in columns, read downwards"""
    rows = -(-len(cells) // count)
    cells = cells + [""] * (rows * count - len(cells))
    return Table([[cells[c * rows + r] for c in range(count)] for r in range(rows)], colWidths=[width / count] * count,
                 style=[("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 4 * mm),
                        ("TOPPADDING", (0, 0), (-1, -1), 0.6), ("BOTTOMPADDING", (0, 0), (-1, -1), 0.6),
                        ("VALIGN", (0, 0), (-1, -1), "TOP")])


def key(marks: list, style) -> list:
    number = lambda m: (not m[0][0].isalpha(), int("".join(ch for ch in m[0].split(" ")[0] if ch.isdigit()) or 0), m[0])
    return [Paragraph(f'<font name="Body-Bold" color="#D9570F">{pos}</font>&nbsp;&nbsp;{name}', style)
            for pos, name, *_ in sorted(marks, key=number)]


def pages(st: dict, width: float, heading) -> list:
    """heading(text, key): chapter title with its bookmark"""
    small = st["cell"].clone("part", fontSize=7.8, leading=9.6)
    head = st["cell"].clone("part_h", fontName="Body-Bold", fontSize=7.8, leading=9.6, textColor=ACCENT)
    s = [Spacer(1, 2 * mm), Paragraph(WARNING, st["body"]), *heading("Front", "appendix_front"),
         Callouts("exploded_front.jpg", FRONT, 128 * mm), Spacer(1, 4 * mm), columns(key(FRONT, small), 3, width),
         PageBreak(), *heading("Rear", "appendix_rear"),
         Paragraph("The back wall, its insulation and its galvanized sheet are not shown, so that the hot-air fan and its "
                   "ring heating element can be seen.", st["body"]),
         Callouts("exploded_rear.jpg", REAR, 138 * mm), Spacer(1, 5 * mm), columns(key(REAR, small), 3, width),
         PageBreak(), *heading("Parts list", "appendix_parts"), Paragraph(NOTE, st["body"]), Spacer(1, 1 * mm)]
    rows = [[Paragraph(v, small) for v in row] for row in PARTS_LIST]
    title = [Paragraph(t, head) for t in ("Pos.", "Part", "Gaggenau no.")]
    w = (width - 6 * mm) / 2
    cols = [9 * mm, w - 36 * mm, 27 * mm]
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
