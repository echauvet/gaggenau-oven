"""Draws the oven of the guide's cover: cover.jpg, used by gen_user_guide.py.

    python docs/user-guide/gen_cover.py

An illustration, not the exact look of the EB 838: built-in oven, lit cavity, original knob and
the real main screen (screenshots/en_main.png) in the panel. No brand logo: independent project.
Needs Pillow only. The background is the black of the cover page, so that the picture has no edge.
"""
import math
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

HERE = Path(__file__).resolve().parent
W, H = 2000, 1640            # full width of the page; the oven has the width of the text (margins of 190 px)
K = 2                        # drawn twice as large, then reduced: smooth edges
PAGE = (11, 11, 12)          # BLACK of gen_user_guide.py
OVEN = (190, 40, 1810, 1560)
DOOR_Y = 336                 # panel above, door below
GLASS = (300, 545, 1700, 1440)
BACK = (520, 665, 1480, 1265)   # back wall of the cavity, seen through the glass


def box(b):
    return [v * K for v in b]


def layer(color=(0, 0, 0, 0)):
    return Image.new("RGBA", (W * K, H * K), color)


def mask(shape, b, radius=0, blur=0):
    m = Image.new("L", (W * K, H * K), 0)
    d = ImageDraw.Draw(m)
    if shape == "round":
        d.rounded_rectangle(box(b), radius * K, fill=255)
    elif shape == "ellipse":
        d.ellipse(box(b), fill=255)
    else:
        d.polygon([(x * K, y * K) for x, y in b], fill=255)
    return m.filter(ImageFilter.GaussianBlur(blur * K)) if blur else m


def gradient(b, stops, horizontal=False):
    """Full-size picture with a gradient over the box: stops = [(0..1, (r, g, b)), ...]"""
    x0, y0, x1, y1 = box(b)
    n = (x1 - x0) if horizontal else (y1 - y0)
    line = Image.new("RGB", (n, 1))
    for i in range(n):
        t = i / (n - 1)
        for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
            if t <= t1:
                f = (t - t0) / (t1 - t0)
                line.putpixel((i, 0), tuple(round(a + (z - a) * f) for a, z in zip(c0, c1)))
                break
    out = Image.new("RGB", (W * K, H * K))
    strip = line if horizontal else line.transpose(Image.Transpose.ROTATE_270)
    # + 1: the shapes of Pillow include their last pixel
    out.paste(strip.resize((x1 - x0 + 1, y1 - y0 + 1)), (x0, y0))
    return out


def brushed(img, amount=0.16):
    """Horizontal brushing of the steel"""
    noise = Image.effect_noise((W // 40, H * K), 45).resize((W * K, H * K), Image.Resampling.BICUBIC).convert("RGB")
    return Image.blend(img, ImageChops.overlay(img, noise), amount)


def light(img, m, color, strength):
    """Adds light (screen blending) through a mask"""
    glow = Image.composite(Image.new("RGB", img.size, color), Image.new("RGB", img.size), m)
    return Image.blend(img, ImageChops.screen(img, glow), strength)


def shade(img, m, strength, color=(0, 0, 0)):
    return Image.composite(Image.blend(img, Image.new("RGB", img.size, color), strength), img, m)


def lines(img, segments, color, width, blur=0):
    lay = layer()
    d = ImageDraw.Draw(lay)
    for seg in segments:
        d.line([(x * K, y * K) for x, y in seg], fill=color, width=round(width * K), joint="curve")
    if blur:
        lay = lay.filter(ImageFilter.GaussianBlur(blur * K))
    img.paste(lay, (0, 0), lay)
    return img


def cavity(img):
    """Inside of the oven: walls in perspective, fan, racks, loaf, warm light from the top"""
    gx0, gy0, gx1, gy1 = GLASS
    bx0, by0, bx1, by1 = BACK
    walls = [([(gx0, gy0), (gx1, gy0), (bx1, by0), (bx0, by0)], (118, 58, 20)),
             ([(gx0, gy1), (gx1, gy1), (bx1, by1), (bx0, by1)], (74, 32, 11)),
             ([(gx0, gy0), (bx0, by0), (bx0, by1), (gx0, gy1)], (60, 27, 11)),
             ([(gx1, gy0), (bx1, by0), (bx1, by1), (gx1, gy1)], (60, 27, 11))]
    for poly, color in walls:
        img.paste(color, (0, 0), mask("poly", poly))
    img.paste(gradient(BACK, [(0, (150, 78, 28)), (0.55, (98, 45, 16)), (1, (62, 27, 10))]), (0, 0),
              mask("round", BACK, 6))
    # rack guides on both sides
    for t in (0.2, 0.4, 0.6, 0.8):
        yb, yg = by0 + (by1 - by0) * t, gy0 + (gy1 - gy0) * t
        for gx, bx in ((gx0, bx0), (gx1, bx1)):
            img = lines(img, [[(gx, yg), (bx, yb)]], (190, 110, 52, 120), 4)
    # fan cover
    cx, cy, r = 1000, 905, 170
    img = shade(img, mask("ellipse", (cx - r - 12, cy - r - 6, cx + r + 12, cy + r + 18), blur=8), 0.45)
    img.paste(gradient((cx - r, cy - r, cx + r, cy + r), [(0, (158, 86, 36)), (1, (84, 39, 15))]), (0, 0),
              mask("ellipse", (cx - r, cy - r, cx + r, cy + r)))
    d = ImageDraw.Draw(img)
    for ring, count in ((40, 8), (75, 14), (110, 20), (143, 26)):
        for i in range(count):
            a = 2 * math.pi * i / count + ring
            x, y = cx + ring * math.cos(a), cy + ring * math.sin(a)
            d.ellipse(box((x - 8, y - 8, x + 8, y + 8)), fill=(38, 16, 6))
    # light of the lamp and of the heat
    img = light(img, mask("ellipse", (560, 420, 1440, 1000), blur=110), (255, 160, 70), 0.55)
    img = light(img, mask("ellipse", (700, 560, 1300, 760), blur=60), (255, 214, 150), 0.45)
    # rack
    y0, y1 = 1165, 1262            # back and front edges
    xb, xf = 470, 372
    img = shade(img, mask("poly", [(xb, y0 + 60), (2000 - xb, y0 + 60), (2000 - xf, y1 + 80), (xf, y1 + 80)], blur=22), 0.4)
    bars = [[(xb + (2000 - 2 * xb) * i / 22, y0), (xf + (2000 - 2 * xf) * i / 22, y1)] for i in range(23)]
    img = lines(img, bars, (178, 140, 110, 255), 4)
    img = lines(img, [[(xb, y0), (2000 - xb, y0)]], (196, 158, 126, 255), 5)
    # loaf
    lx0, ly0, lx1, ly1 = 690, 985, 1310, 1235
    img = shade(img, mask("ellipse", (lx0 - 20, ly1 - 62, lx1 + 20, ly1 + 26), blur=12), 0.65)
    loaf = ImageChops.multiply(mask("ellipse", (lx0, ly0, lx1, ly1 + 70)), mask("round", (lx0, ly0 - 20, lx1, ly1), 60))
    body = gradient((lx0, ly0, lx1, ly1), [(0, (226, 150, 74)), (0.35, (190, 108, 44)), (0.75, (128, 62, 22)), (1, (66, 29, 10))])
    body = light(body, mask("ellipse", (800, 985, 1200, 1085), blur=34), (255, 214, 150), 0.55)
    for i, top in enumerate((1040, 1018, 1018, 1040)):   # scores of the baker's blade, open and pale
        x = 782 + i * 112
        cut = [(x, 1128), (x + 14, 1088), (x + 46, top + 22), (x + 88, top), (x + 72, top + 34), (x + 42, 1092), (x + 10, 1126)]
        body = shade(body, mask("poly", [(px + 5, py + 7) for px, py in cut], blur=5), 0.45, (60, 24, 6))
        body.paste((240, 194, 128), (0, 0), mask("poly", cut, blur=4))
    img.paste(body, (0, 0), loaf)
    img = lines(img, [[(xf, y1), (2000 - xf, y1)]], (224, 186, 150, 255), 8)
    # edges of the cavity fall into the dark
    edge = ImageChops.invert(mask("round", (gx0 + 60, gy0 + 50, gx1 - 60, gy1 - 60), 90, blur=55))
    return shade(img, edge, 0.72, (10, 5, 3))


def draw():
    img = Image.new("RGB", (W * K, H * K), PAGE)
    ox0, oy0, ox1, oy1 = OVEN
    # steel front
    steel = brushed(gradient(OVEN, [(0, (196, 197, 199)), (0.1, (158, 160, 163)), (0.19, (132, 134, 137)),
                                    (0.2, (178, 180, 182)), (0.32, (148, 150, 153)), (1, (92, 94, 97))]))
    img.paste(steel, (0, 0), mask("round", OVEN, 10))
    # sides darker than the middle: soft light from the front
    img = shade(img, ImageChops.multiply(mask("round", OVEN, 10),
                                         ImageChops.invert(mask("ellipse", (260, -500, 1740, 2000), blur=190))), 0.5)
    # gap between the panel and the door
    ImageDraw.Draw(img).rectangle(box((ox0, DOOR_Y - 5, ox1, DOOR_Y + 5)), fill=(16, 16, 17))
    img = lines(img, [[(ox0, DOOR_Y + 7), (ox1, DOOR_Y + 7)], [(ox0 + 8, oy0 + 1), (ox1 - 8, oy0 + 1)]], (236, 237, 239, 150), 2)
    # door glass: black border, then the cavity
    gx0, gy0, gx1, gy1 = GLASS
    img.paste((9, 9, 10), (0, 0), mask("round", (gx0 - 44, gy0 - 44, gx1 + 44, gy1 + 44), 16))
    img.paste(cavity(img.copy()), (0, 0), mask("round", GLASS, 14))
    # one slanted reflection on the glass
    shine = mask("poly", [(gx0 + 150, gy0 - 44), (gx0 + 470, gy0 - 44), (gx0 + 60, gy1 + 44), (gx0 - 260, gy1 + 44)], blur=10)
    img = light(img, ImageChops.multiply(shine, mask("round", (gx0 - 44, gy0 - 44, gx1 + 44, gy1 + 44), 16)), (255, 240, 225), 0.07)
    # handle: shadow, two mounts, bar
    img = shade(img, mask("round", (292, 432, 1708, 486), 27, blur=12), 0.55)
    for x in (400, 1560):
        img.paste(gradient((x, 392, x + 40, 452), [(0, (120, 121, 124)), (1, (52, 53, 55))]), (0, 0), mask("round", (x, 392, x + 40, 452), 5))
    bar = (282, 400, 1718, 446)
    img.paste(gradient(bar, [(0, (120, 122, 125)), (0.25, (244, 245, 247)), (0.5, (170, 172, 175)), (1, (58, 59, 62))]),
              (0, 0), mask("round", bar, 23))
    # touch screen, flush in the panel
    sx0, sy0, sx1, sy1 = 826, 72, 1174, 304
    img = shade(img, mask("round", (sx0 - 22, sy0 - 18, sx1 + 22, sy1 + 22), 22, blur=5), 0.45)
    img.paste((4, 4, 5), (0, 0), mask("round", (sx0 - 18, sy0 - 18, sx1 + 18, sy1 + 18), 18))
    shot = Image.open(HERE / "screenshots" / "en_main.png").convert("RGB")
    img.paste(shot.resize(((sx1 - sx0) * K, (sy1 - sy0) * K), Image.Resampling.LANCZOS), (sx0 * K, sy0 * K))
    # original knob of the oven, turned to its maximum
    cx, cy, r = 1500, 188, 82
    img = shade(img, mask("ellipse", (cx - r - 6, cy - r + 10, cx + r + 10, cy + r + 24), blur=11), 0.6)
    img.paste(gradient((cx - r, cy - r, cx + r, cy + r), [(0, (238, 239, 241)), (0.5, (150, 152, 155)), (1, (70, 71, 74))]),
              (0, 0), mask("ellipse", (cx - r, cy - r, cx + r, cy + r)))
    f = r - 11
    img.paste(gradient((cx - f, cy - f, cx + f, cy + f), [(0, (150, 152, 155)), (1, (206, 208, 210))]), (0, 0),
              mask("ellipse", (cx - f, cy - f, cx + f, cy + f)))
    a = math.radians(40)
    img = lines(img, [[(cx + 34 * math.cos(a), cy + 34 * math.sin(a)), (cx + 66 * math.cos(a), cy + 66 * math.sin(a))]], (217, 87, 15, 255), 8)
    # warm light on the floor, below the oven
    spill = Image.new("L", (W * K, H * K), 0)
    ImageDraw.Draw(spill).ellipse(box((420, 1575, 1580, 1608)), fill=255)
    img = light(img, spill.filter(ImageFilter.GaussianBlur(14 * K)), (255, 138, 43), 0.22)
    return img.resize((W, H), Image.Resampling.LANCZOS)


if __name__ == "__main__":
    draw().save(HERE / "cover.jpg", quality=90, subsampling=0, optimize=True)
