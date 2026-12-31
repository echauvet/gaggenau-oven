"""Two exploded views of the appendix (appendix.py) as vector drawings (reportlab), made after photos of the oven, not
to scale. The labels are the positions of the parts list, each one a link to its line."""
from reportlab.lib import colors
from reportlab.lib.units import mm
from reportlab.platypus import Flowable

INK = colors.HexColor("#1C1C1E")
FAINT = colors.HexColor("#A8A39B")
PAPER = colors.white
PLATE = colors.HexColor("#ECEAE6")
DARK = colors.HexColor("#3A3A3D")
BLACK = colors.HexColor("#19191B")          # catalytic plates
ACCENT = colors.HexColor("#D9570F")
# Labels of each view, in the order of the calls to number()
POSITIONS = {"panel": ("30", "A", "B", "15"), "cavity": ("C", "105", "D", "125", "106", "141", "139", "152")}


class Exploded(Flowable):
    """view "panel": control panel; view "cavity": inside of the oven. Units of the drawings: mm."""
    SIZES = {"panel": (170, 60), "cavity": (170, 112)}

    def __init__(self, view: str, shot: str, target):
        """shot: picture shown on the touch screen; target(position): bookmark of the part"""
        super().__init__()
        self.view, self.shot, self.target = view, shot, target

    def wrap(self, *_):
        w, h = self.SIZES[self.view]
        return w * mm, h * mm

    # --- drawing helpers, points already projected -------------------------------------------
    def path(self, pts, fill=None, stroke=INK, width=0.7, close=True, dash=None):
        c = self.canv
        c.setLineWidth(width)
        c.setStrokeColor(stroke)
        c.setDash(*(dash or ([],)))
        c.setLineJoin(1)
        c.setLineCap(1)
        p = c.beginPath()
        p.moveTo(pts[0][0] * mm, pts[0][1] * mm)
        for x, y in pts[1:]:
            p.lineTo(x * mm, y * mm)
        if close:
            p.close()
        if fill is not None:
            c.setFillColor(fill)
        c.drawPath(p, stroke=1, fill=fill is not None)
        c.setDash()

    def line(self, *pts, **kw):
        self.path(list(pts), close=False, **kw)

    def axis(self, a, b):
        self.line(a, b, stroke=FAINT, width=0.5, dash=([2.5, 2],))

    def number(self, n, at, to):
        """Copper label (n-th position of the view) at the end of a thin line pointing to the part"""
        c, pos = self.canv, POSITIONS[self.view][n]
        self.line(at, to, stroke=ACCENT, width=0.6)
        c.setFillColor(ACCENT)
        c.circle(to[0] * mm, to[1] * mm, 0.6 * mm, stroke=0, fill=1)
        box = ((at[0] - 4.5) * mm, (at[1] - 2.5) * mm)
        c.roundRect(*box, 9 * mm, 5 * mm, 2.5 * mm, stroke=0, fill=1)
        c.linkRect("", self.target(pos), (*box, box[0] + 9 * mm, box[1] + 5 * mm), relative=1, thickness=0)
        c.setFillColor(colors.white)
        c.setFont("Body-Bold", 8.5)
        c.drawCentredString(at[0] * mm, at[1] * mm - 3, pos)

    def draw(self):
        getattr(self, self.view)()

    # --- views ---------------------------------------------------------------------------------
    def panel(self):
        c = self.canv
        at = lambda x, y, z=0: (28 + x + 0.5 * z, 11 + y + 0.4 * z)

        def slab(x, y, w, h, z, depth, face, side=PLATE):
            q = lambda i, j, k: at(x + i * w, y + j * h, z + k * depth)
            self.path([q(0, 1, 0), q(0, 1, 1), q(1, 1, 1), q(1, 1, 0)], side)
            self.path([q(1, 0, 0), q(1, 0, 1), q(1, 1, 1), q(1, 1, 0)], side)
            self.path([q(0, 0, 0), q(1, 0, 0), q(1, 1, 0), q(0, 1, 0)], face)
            return q
        # relays, touch screen, glass, knob: from the back to the front
        wx, wy, ww, wh = 9, 3.4, 25.8, 17.2          # window of the timer, filled by the screen (3:2)
        q = slab(46, 2, 26, 12, 72, 3, PLATE)
        for i in (0.14, 0.56):
            r = [q(i, 0.2, 0), q(i + 0.3, 0.2, 0), q(i + 0.3, 0.8, 0), q(i, 0.8, 0)]
            self.path(r, DARK)
        relay = q(1, 0.5, 0)
        for p in ((0, 0), (1, 0), (1, 1), (0, 1)):
            self.axis(at(wx + p[0] * ww, wy + p[1] * wh), at(wx + p[0] * ww, wy + p[1] * wh, 62))
        q = slab(wx, wy, ww, wh, 62, 4, DARK)
        corner = q(0, 0, 0)
        c.drawImage(self.shot, corner[0] * mm, corner[1] * mm, ww * mm, wh * mm)
        self.path([q(0, 0, 0), q(1, 0, 0), q(1, 1, 0), q(0, 1, 0)])
        slab(0, 0, 118, 24, 0, 2.2, PLATE, colors.HexColor("#C9DAD4"))
        clear = ((wx, wy, wx + ww, wy + wh), (60, 11, 66, 15), (71, 11, 77, 15), (98.6, 10.6, 101.4, 15.4))
        c.setFillColor(FAINT)                       # printed dots, none in the window nor under the symbols
        for i in range(1, 78):
            for j in range(1, 16):
                x, y = i * 1.5 + (j % 2) * 0.75, j * 1.5
                if x < 117 and not any(x0 - 0.8 < x < x1 + 0.8 and y0 - 0.8 < y < y1 + 0.8 for x0, y0, x1, y1 in clear):
                    px, py = at(x, y)
                    c.circle(px * mm, py * mm, 0.22 * mm, stroke=0, fill=1)
        self.path([at(wx, wy), at(wx + ww, wy), at(wx + ww, wy + wh), at(wx, wy + wh)], PAPER, width=0.6)
        # symbols of the grill and of the bottom element, heating light
        c.setLineWidth(0.9)
        wave = c.beginPath()
        wave.moveTo(*(v * mm for v in at(60.4, 14.4)))
        wave.lineTo(*(v * mm for v in at(60.4, 12.4)))
        for i in range(4):
            x, y = 60.4 + 1.3 * i, (11.5, 14.5)[i % 2]
            wave.curveTo(*(v * mm for q in (at(x, y), at(x + 1.3, y), at(x + 1.3, 13)) for v in q))
        wave.lineTo(*(v * mm for v in at(65.6, 14.4)))
        c.setStrokeColor(INK)
        c.drawPath(wave)
        self.line(at(73.2, 14), at(71.2, 14), at(74, 12), at(76.8, 14), at(74.8, 14), stroke=ACCENT, width=0.9)
        self.path([at(98.8, 11), at(101.2, 11), at(101.2, 15), at(98.8, 15)], DARK, width=0.4)
        lamp = at(100, 13)
        c.setFillColor(ACCENT)
        c.circle(lamp[0] * mm, lamp[1] * mm, 0.7 * mm, stroke=0, fill=1)
        # knob: a flat lever, its axis at the upper end
        knob = at(110.5, 17.5)
        c.setFillColor(PAPER)
        c.setStrokeColor(INK)
        c.setLineWidth(0.7)
        c.circle(knob[0] * mm, knob[1] * mm, 1.3 * mm, stroke=1, fill=1)
        front = at(110.5, 17.5, -30)
        self.axis(knob, front)
        k = lambda i, j: (front[0] + 0.84 * i + 0.54 * j, front[1] - 0.54 * i + 0.84 * j)
        self.path([k(1.9, -10.5), k(1.9, 1.8), (k(1.9, 1.8)[0] + 1.3, k(1.9, 1.8)[1] + 1), (k(1.9, -10.5)[0] + 1.3, k(1.9, -10.5)[1] + 1)], PLATE)
        self.path([k(-1.9, 1.8), k(1.9, 1.8), (k(1.9, 1.8)[0] + 1.3, k(1.9, 1.8)[1] + 1), (k(-1.9, 1.8)[0] + 1.3, k(-1.9, 1.8)[1] + 1)], PLATE)
        self.path([k(-1.9, -10.5), k(1.9, -10.5), k(1.9, 1.8), k(-1.9, 1.8)], PAPER)
        c.setFillColor(FAINT)
        c.circle(front[0] * mm, front[1] * mm, 0.8 * mm, stroke=0, fill=1)
        # thickness of the glass
        a, b = at(118, 7), at(118, 7, 2.2)
        for x, d in ((a[0], -1), (b[0], 1)):
            self.line((x + d * 4, a[1]), (x, a[1]), width=0.6)
            self.line((x + d * 1.1, a[1] + 0.6), (x, a[1]), (x + d * 1.1, a[1] - 0.6), width=0.6)
        c.setFillColor(INK)
        c.setFont("Body", 8.5)
        c.drawString((b[0] + 5) * mm, (a[1] - 1) * mm, "3 mm")
        self.number(0, (18, 17), at(4, 6))
        self.number(1, (33, 50), at(wx, wy + wh * 0.6, 62))
        self.number(2, (162, 49), relay)
        self.number(3, (160, 4), k(1.9, -8.5))

    def cavity(self):
        W, H, D = 62, 50, 46
        at = lambda x, y, z: (66 + x + 0.44 * z, 48 + y + 0.27 * z)
        # housing: back wall and floor, then the outside
        self.path([at(0, 0, D), at(W, 0, D), at(W, H, D), at(0, H, D)], PLATE)
        self.path([at(0, 0, 0), at(W, 0, 0), at(W, 0, D), at(0, 0, D)], PAPER)
        # filter of the fan, on the back wall: frame and mesh
        f = lambda i, j: at(W * (0.27 + 0.46 * i), H * (0.08 + 0.66 * j), D)
        self.path([f(0, 0), f(1, 0), f(1, 1), f(0, 1)], PAPER)
        inner = [f(0.09, 0.09), f(0.91, 0.09), f(0.91, 0.91), f(0.09, 0.91)]
        self.path(inner, FAINT, width=0.5)
        for i in range(1, 14):
            t = 0.09 + 0.82 * i / 14
            self.line(f(t, 0.09), f(t, 0.91), stroke=PAPER, width=0.35)
            self.line(f(0.09, t), f(0.91, t), stroke=PAPER, width=0.35)
        self.path([at(W, 0, 0), at(W, H, 0), at(W, H, D), at(W, 0, D)], PAPER)
        self.path([at(0, H, 0), at(W, H, 0), at(W, H, D), at(0, H, D)], PAPER)
        self.path([at(0, 0, 0), at(W, 0, 0), at(W, H, 0), at(0, H, 0)], width=1.1)
        # lamp of the ceiling, lowered: glass bowl under its ring
        lamp = at(W / 2, H - 7, 4)
        self.axis((lamp[0], lamp[1] + 1), (lamp[0], 48 + H))
        c = self.canv
        c.setStrokeColor(INK)
        c.setLineWidth(0.7)
        c.setFillColor(colors.HexColor("#FFF3D6"))
        bowl = c.beginPath()
        bowl.moveTo((lamp[0] - 4.2) * mm, lamp[1] * mm)
        bowl.curveTo((lamp[0] - 4.2) * mm, (lamp[1] - 5.6) * mm, (lamp[0] + 4.2) * mm, (lamp[1] - 5.6) * mm, (lamp[0] + 4.2) * mm, lamp[1] * mm)
        bowl.close()
        c.drawPath(bowl, stroke=1, fill=1)
        c.setFillColor(PLATE)
        c.roundRect((lamp[0] - 5) * mm, (lamp[1] - 0.4) * mm, 10 * mm, 1.3 * mm, 0.6 * mm, stroke=1, fill=1)
        # left side, pulled out: catalytic plate, side frame, knurled nut
        plate = lambda y, z: (at(0, y, z)[0] - 26, at(0, y, z)[1])
        frame = lambda y, z: (at(0, y, z)[0] - 48, at(0, y, z)[1])
        for y, z in ((4, 2), (H - 4, 2)):
            self.axis(frame(y, z), at(0, y, z))
        self.path([plate(3, 1), plate(3, D - 1), plate(H - 3, D - 1), plate(H - 3, 1)], BLACK)
        for i in range(1, 11):                 # rough surface
            for j in range(1, 11):
                x, y = plate(3 + (H - 6) * j / 11, 1 + (D - 2) * (i + 0.5 * (j % 2)) / 12)
                self.line((x - 0.3, y), (x + 0.3, y), stroke=FAINT, width=0.6)
        nut_y = H * 0.5
        self.line(frame(4, D - 3), frame(H - 4, D - 3), width=1)
        for v in (0.94, 0.62, 0.30, 0.0):
            for d in (0, 2.6):
                y = 5 + v * (H - 13) + d
                self.line((frame(y, 0)[0], frame(y, 0)[1]), frame(y, D - 3), width=1)
        self.line(frame(H - 4, 0), frame(nut_y + 3, 0), (frame(nut_y, 0)[0] + 1.6, frame(nut_y + 1.4, 0)[1]), width=1.3)
        self.line((frame(nut_y, 0)[0] + 1.6, frame(nut_y - 1.4, 0)[1]), frame(nut_y - 3, 0), frame(4, 0), width=1.3)
        hole = (frame(nut_y, 0)[0] + 1.6, frame(nut_y, 0)[1])
        nut = (hole[0] - 11, hole[1])
        self.axis(nut, (at(0, nut_y, 0)[0], hole[1]))
        self.path([(nut[0] - 2, nut[1] - 2.4), (nut[0] + 1.4, nut[1] - 2.4), (nut[0] + 1.4, nut[1] + 2.4), (nut[0] - 2, nut[1] + 2.4)], PAPER)
        for i in range(-2, 3):
            self.line((nut[0] - 2, nut[1] + i * 0.8), (nut[0] + 1.4, nut[1] + i * 0.8), width=0.4)
        self.line((nut[0] + 1.4, nut[1]), (nut[0] + 4, nut[1]), width=1.6)
        # below: tray, rack, element, in the order of the oven
        for x, z in ((0, 0), (W, 0), (W, D)):
            self.axis(at(x, 0, z), at(x, -46, z))
        tray = lambda x, y, z: at(x, -15 + y, z)
        self.path([tray(1, 0, 1), tray(W - 1, 0, 1), tray(W - 1, 0, D - 1), tray(1, 0, D - 1)], PLATE, width=1.1)
        self.path([tray(5, -1.2, 5), tray(W - 5, -1.2, 5), tray(W - 5, -1.2, D - 5), tray(5, -1.2, D - 5)], colors.HexColor("#D5D2CC"), width=0.5)
        self.path([tray(1, 0, 1), tray(W - 1, 0, 1), tray(W - 2.5, -3, 1), tray(2.5, -3, 1)], PAPER)
        rack = lambda x, z: at(x, -33, z)
        self.path([rack(1, 1), rack(W - 1, 1), rack(W - 1, D - 1), rack(1, D - 1)], PAPER, width=1.2)
        for i in range(1, 16):
            x = 1 + (W - 2) * i / 16
            self.line(rack(x, 1), rack(x, D - 1), width=0.6)
        el = lambda s, u: at(W / 2 + s * W / 2, -47, D * (1 - u))
        self.line(el(-0.93, 0.36), el(0.93, 0.36), stroke=FAINT, width=1.1)
        half = [(0.05, -0.02), (0.05, 0.06), (0.70, 0.06), (0.70, 0.72), (0.48, 0.72), (0.48, 0.12), (0.24, 0.12), (0.24, 0.72)]
        corners = [(-s, u) for s, u in half] + half[::-1]
        pts = [corners[0]]
        for p, q, r in zip(corners, corners[1:], corners[2:]):        # rounded corners
            ends = []
            for o in (p, r):
                k = min(0.5, 0.1 / max(abs(o[0] - q[0]), abs(o[1] - q[1])))
                ends.append((q[0] + (o[0] - q[0]) * k, q[1] + (o[1] - q[1]) * k))
            pts += [tuple((1 - t) ** 2 * ends[0][i] + 2 * t * (1 - t) * q[i] + t * t * ends[1][i] for i in (0, 1))
                    for t in (0, 0.25, 0.5, 0.75, 1)]
        pts = [el(*p) for p in pts + [corners[-1]]]
        self.line(*pts, width=2.6)
        self.line(*pts, stroke=PLATE, width=1.3)
        self.number(0, (5, 60), (nut[0] - 1, nut[1] - 2))
        self.number(1, (18, 108), frame(H - 5, D - 3))
        self.number(2, (50, 108), plate(H - 6, D * 0.55))
        self.number(3, (163, 88), f(0.85, 0.6))
        self.number(4, (163, 42), tray(W - 1, 0, D * 0.7))
        self.number(5, (163, 25), rack(W - 1, D * 0.7))
        self.number(6, (163, 11), el(0.62, 0.08))
        self.number(7, (76, 86), (lamp[0] - 3, lamp[1] - 2.6))
