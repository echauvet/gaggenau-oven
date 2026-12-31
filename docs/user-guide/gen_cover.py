"""Draws the cover picture of the user guide: the oven cooking, its screen in English.

    python docs/user-guide/gen_cover.py

Seen exactly from the front. Metal and printed glass are drawn, the rest comes from photos of the oven (see README.md):
  front.webp   closed oven: symbols, red light, lamp and light on the door
  inside.webp  open oven, same scale, seen here behind the printed glass of the door
  roast.webp   roast bird
The touch screen (screenshots/en_main.png) takes the place of the clock, behind the 3 mm glass of the panel.
"""
import math
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

HERE = Path(__file__).resolve().parent
W, H = 2000, 1640            # full width of the page; the oven has the width of the text (margins of 190 px)
LEFT, TOP = 190, 57          # position of the oven on the page
PAGE = (11, 11, 12)          # BLACK of gen_user_guide.py
SMOOTH = 3                   # masks are drawn larger, then reduced: smooth edges
# In pixels of front.webp
WINDOW = (135, 25, 381, 189)        # clear window of the panel, where the timer was: 3:2, like the screen
GLASS_MM = 8                        # thickness of the front glass (3 mm) at this scale
FLARE = (430, 40)                   # center of the flare on the glass
SYMBOL = (968, 88, 1052, 122)       # bottom heat
INSIDE = (190, 420)                 # position of inside.webp
OPENING = (212, 442, 1378, 1306)    # cavity
CAVITY_ZOOM = 1.14                  # cavity seen through the door: larger than on the photo, closer to the real oven
TRAY_Y = 891                        # front edge of the baking tray
DOOR = (16, 267, 1573, 1509)         # printed glass of the door
HOT = (255, 112, 34)                # orange of everything that heats: element, symbol
PRINT = 208                         # grey level of the white print, panel and door
HOLE = 98                           # and of its holes
WHITE = (1.0, 0.995, 0.98)           # white of the oven, very slightly warm
PITCH = 5.5                         # of the printed pattern, measured on the panel
PLATE = [(222, 540), (480, 632), (480, 1020), (222, 1228)]     # left catalytic plate, once face on
MIDDLE = 795                        # of the cavity
ROAST_SEEN = 0.23                   # how much of the roast shows through the print
SEEN = 0.13                         # and of the cavity
BACK_SHIFT = 45                     # sideways offset of the back wall on inside.webp
LAMP = (725, 446, 863, 507)         # lamp, lit, in front.webp
LAMP_OFF = (722, 478, 914, 588)     # the same one switched off, in inside.webp: hidden
# Bottom heating element, followed on the photo (inside.webp x 1.5, from y 360)
ELEMENT = [(955, 383), (935, 395), (700, 400), (620, 396), (590, 410), (430, 575), (435, 600), (480, 620), (560, 618), (600, 600),
           (690, 440), (715, 420), (780, 415), (835, 418), (855, 432), (850, 460), (785, 585), (790, 610), (820, 624), (940, 628),
           (1060, 622), (1095, 610), (1100, 590), (1090, 500), (1085, 440), (1095, 418), (1160, 415), (1215, 420), (1230, 440),
           (1255, 570), (1280, 600), (1340, 615), (1410, 612), (1445, 600), (1440, 570), (1365, 420), (1340, 398), (1250, 394),
           (1040, 398), (1015, 385)]


def mask(size, shape, points, width=0, radius=0, blur=0):
    big = Image.new("L", (size[0] * SMOOTH, size[1] * SMOOTH), 0)
    d = ImageDraw.Draw(big)
    pts = [(x * SMOOTH, y * SMOOTH) for x, y in points]
    if shape == "round":
        d.rounded_rectangle(pts, radius * SMOOTH, fill=255)
    elif shape == "ellipse":
        d.ellipse(pts, fill=255)
    elif shape == "line":
        d.line(pts, fill=255, width=round(width * SMOOTH), joint="curve")
    else:
        d.polygon(pts, fill=255)
    m = big.resize(size, Image.Resampling.LANCZOS)
    return m.filter(ImageFilter.GaussianBlur(blur)) if blur else m


def corners(b):
    return [(b[0], b[1]), (b[2], b[3])]


def light(img, m, color, strength):
    """Adds light (screen blending) through a mask"""
    glow = Image.composite(Image.new("RGB", img.size, color), Image.new("RGB", img.size), m)
    return Image.blend(img, ImageChops.screen(img, glow), strength)


def shade(img, m, strength, color=(0, 0, 0)):
    return Image.composite(Image.blend(img, Image.new("RGB", img.size, color), strength), img, m)


def face_on(img):
    """The open oven was photographed a little from the left: its back wall is brought back to the middle,
    the front staying in place, and the racks made level"""
    x0, y0, x1, y1 = OPENING
    middle = (x0 + x1) / 2

    def source(x, y):
        sx = x
        for _ in range(4):                 # depth of the point: 0 at the front, 1 on the back wall
            depth = min((sx - x0) / 320, (x1 - sx) / 228, (y - y0) / 130, (y1 - y) / 276, 1)
            sx = x + BACK_SHIFT * max(0, depth)
        return sx, y - (x - middle) * 0.0085 * min(1, max(0, (y - 600) / 350))
    step, mesh = 12, []
    for y in range(0, img.height, step):
        for x in range(0, img.width, step):
            r, b = min(x + step, img.width), min(y + step, img.height)
            mesh.append(((x, y, r, b), sum((source(*q) for q in ((x, y), (x, b), (r, b), (r, y))), ())))
    return img.transform(img.size, Image.Transform.MESH, mesh, Image.Resampling.BICUBIC)


def cavity(front):
    """Inside of the oven while cooking: lamp on, bottom element hot, roast on the tray"""
    size = front.size
    img = Image.new("RGB", size)
    photo = Image.open(HERE / "inside.webp").convert("RGB")
    photo = photo.point([round(255 * (i / 255) ** 0.62) for i in range(256)] * 3)     # lit by its lamp
    img.paste(photo, INSIDE)
    x0, y0, x1, y1 = LAMP_OFF
    ceiling = img.crop((524, y0, 524 + x1 - x0, y1))       # its neighbor, at the same height
    img.paste(ceiling, (x0, y0), mask(ceiling.size, "round", [(8, 8), (ceiling.width - 8, ceiling.height - 8)], radius=8, blur=4))
    path = [(190 + x / 1.5, 780 + y / 1.5) for x, y in ELEMENT]
    for _ in range(3):       # corners rounded by cutting them, again and again
        path = path[:1] + [(a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k) for a, b in zip(path, path[1:]) for k in (0.25, 0.75)] + path[-1:]
    element = face_on(mask(size, "line", path, 6.5))
    x, y = (LAMP[0] + LAMP[2]) / 2, LAMP[3]
    img = light(img, mask(size, "ellipse", [(x - 420, y - 130), (x + 420, y + 420)], blur=110), (255, 252, 244), 0.42)
    img = face_on(img)
    empty = img.copy()
    # roast, behind the front edge of the tray
    bird = Image.open(HERE / "roast.webp").convert("RGBA")
    bird = bird.resize((620, round(bird.height * 620 / bird.width)), Image.Resampling.LANCZOS)
    bx, by = 795 - bird.width // 2, TRAY_Y + 16 - bird.height
    alpha = Image.new("L", size, 0)
    alpha.paste(bird.getchannel("A"), (bx, by))
    img = shade(img, mask(size, "ellipse", [(bx - 10, TRAY_Y - 34), (bx + bird.width + 10, TRAY_Y + 12)], blur=9), 0.75)
    alpha.paste(0, (0, TRAY_Y, size[0], size[1]))
    lit = Image.new("RGB", size)
    lit.paste(bird.convert("RGB"), (bx, by))
    lit = shade(lit, mask(size, "ellipse", [(bx - 60, TRAY_Y - 70), (bx + bird.width + 60, TRAY_Y + 60)], blur=24), 0.45, (30, 12, 4))
    img.paste(lit, (0, 0), alpha)
    return empty, img, alpha, element


def holes(size):
    """Fine staggered holes of the white print, same pitch as on the control panel"""
    n = 4                                            # drawn larger, then reduced
    tile = Image.new("L", (11 * n, 11 * n), 0)       # two pitches wide
    d = ImageDraw.Draw(tile)
    for i in range(-1, 6):
        for j in range(-1, 6):
            if (i + j) % 2 == 0:
                x, y, r = i * PITCH / 2 * n, j * PITCH / 2 * n, 1.25 * n
                d.ellipse((x - r, y - r, x + r, y + r), fill=255)
    tile = tile.resize((11, 11), Image.Resampling.BOX)
    m = Image.new("L", size)
    m.paste(tile, (0, 0))
    done = 11
    while done < size[0]:                            # doubled each time
        m.paste(m.crop((0, 0, done, 11)), (done, 0))
        done *= 2
    done = 11
    while done < size[1]:
        m.paste(m.crop((0, 0, size[0], done)), (0, done))
        done *= 2
    return m


def zoom(img):
    """Around the middle of the cavity"""
    cx, cy, k = (OPENING[0] + OPENING[2]) / 2, (OPENING[1] + OPENING[3]) / 2, 1 / CAVITY_ZOOM
    return img.transform(img.size, Image.Transform.AFFINE, (k, 0, cx * (1 - k), 0, k, cy * (1 - k)), Image.Resampling.BICUBIC)


def door(front):
    """Door while cooking. The light is the one of the photo: the lit cavity glows softly through the white print,
    brighter than the rest of the door and without a sharp edge; only the metal, the roast and the element stand out"""
    size = front.size
    x0, y0, x1, y1 = DOOR
    a, b, c, d = LAMP
    # light on the glass: the photo without its lamp nor any detail
    glass = front.crop(DOOR)
    spare = (a - 260 - x0, b - 30 - y0, c - 200 - x0, d + 30 - y0)
    piece = glass.crop(spare)
    glass.paste(piece, (a - 30 - x0, b - 30 - y0), mask(piece.size, "round", [(8, 8), (piece.width - 8, piece.height - 8)], radius=8, blur=5))
    sheet = front.copy()
    sheet.paste(glass.filter(ImageFilter.GaussianBlur(38)), (x0, y0))
    opening = mask(size, "round", corners(OPENING), radius=80, blur=26)
    plain = sheet.copy()          # around the cavity: the plain print, a little darker towards the bottom
    metal(plain, DOOR, [(0, PRINT - 30), (0.5, PRINT - 26), (1, PRINT - 34)])
    x, y, z, w = OPENING
    sheet = Image.composite(sheet, plain, mask(size, "round", [(x + 40, y + 40), (z - 40, w - 40)], radius=120, blur=60))
    sheet = light(sheet, mask(size, "ellipse", [(330, 560), (1260, 1330)], blur=130), (255, 246, 232), 0.78)
    # details of the cavity: only their contrast goes through the print
    empty, full, roast, element = cavity(front)
    empty = empty.convert("L").convert("RGB")           # the same neutral metal as outside
    # real tones of the cavity: anthracite enamel, shining chrome, and black catalytic plates on both sides
    enamel = empty.point([round(16 + 239 * (i / 255) ** 1.75) for i in range(256)] * 3)
    enamel = light(enamel, mask(size, "ellipse", [(400, 430), (1190, 1000)], blur=130), (255, 253, 248), 0.24)     # lit by the lamp
    black = empty.point([min(255, round(10 + 270 * (i / 255) ** 2.5)) for i in range(256)] * 3)
    plates = Image.new("L", size, 0)
    for quad in (PLATE, [(2 * MIDDLE - x, y) for x, y in PLATE]):
        plates = ImageChops.lighter(plates, mask(size, "poly", quad, blur=1.5))
    tray = mask(size, "poly", [(478, 838), (1112, 838), (1300, 889), (1262, 930), (330, 930), (290, 889)], blur=2)
    bar = mask(size, "poly", [(255, 953), (1335, 953), (1335, 972), (255, 972)], blur=2)
    plates = ImageChops.subtract(plates, ImageChops.lighter(tray, bar))      # they stand in front of the plates
    enamel = Image.composite(black, enamel, plates)
    x, y, z, w = OPENING
    soft = mask(size, "round", [(x + 20, y + 20), (z - 20, w - 20)], radius=60, blur=20)
    plain = sheet                       # the roast hides what is behind it
    sheet = Image.composite(Image.blend(sheet, enamel, SEEN), sheet, soft)
    spark = empty.convert("L").point(lambda v: max(0, min(255, (v - 165) * 4)))
    sheet = light(sheet, ImageChops.multiply(ImageChops.multiply(spark, plates), soft), (255, 252, 244), 0.6)
    # shadow of the roast on the tray
    sheet = shade(sheet, mask(size, "ellipse", [(490, TRAY_Y - 30), (1100, TRAY_Y + 4)], blur=12), 0.2)
    sheet = Image.composite(Image.blend(plain, full, ROAST_SEEN), sheet, roast)
    # what gives light: hot element, lamp
    element = ImageChops.subtract(element, roast)
    sheet = light(sheet, element.filter(ImageFilter.GaussianBlur(26)).point(lambda v: min(255, v * 6)), HOT, 0.4)
    sheet = shade(sheet, element.filter(ImageFilter.GaussianBlur(14)).point(lambda v: min(255, v * 4)), 0.13, HOT)
    sheet = Image.composite(Image.blend(sheet, Image.new("RGB", size, HOT), 0.2), sheet, element.filter(ImageFilter.GaussianBlur(1.2)))
    core = element.filter(ImageFilter.GaussianBlur(1.6)).point(lambda v: max(0, v - 150) * 2)
    sheet = Image.composite(Image.blend(sheet, Image.new("RGB", size, (255, 206, 150)), 0.12), sheet, core)      # brighter in the middle
    lamp = [(a, b + 1), (c, b + 1), (c - 3, b + 34), (c - 12, b + 50), (c - 32, d - 1), (a + 32, d - 1), (a + 12, b + 50), (a + 3, b + 34)]
    sheet = light(sheet, mask(size, "ellipse", [(a - 50, b - 25), (c + 50, d + 50)], blur=28), (255, 253, 248), 0.4)
    bulb = front.filter(ImageFilter.GaussianBlur(2.2)).point([min(255, max(0, round(250 + (i - 236) * 1.9))) for i in range(256)] * 3)
    sheet = Image.composite(bulb, sheet, mask(size, "poly", lamp, blur=1))
    sheet, opening = zoom(sheet), zoom(opening)
    # holes of the print, dark where nothing is lit behind
    dark = Image.composite(ImageChops.multiply(sheet, Image.new("RGB", size, (178, 176, 174))), Image.new("RGB", size, (HOLE, HOLE, HOLE)), opening)
    sheet = Image.composite(Image.blend(sheet, dark, 0.5), sheet, holes(size))
    # shadow of the panel, which stands out above the door
    sheet = shade(sheet, mask(size, "poly", [(0, 240), (size[0], 240), (size[0], 276), (0, 276)], blur=10), 0.35)
    return Image.composite(sheet, front, mask(size, "round", corners(DOOR), radius=2, blur=0.8))


def metal(img, b, stops, horizontal=False):
    """Brushed metal strip: gradient across it, stops (position, grey)"""
    x0, y0, x1, y1 = b
    n = x1 - x0 if horizontal else y1 - y0
    line = Image.new("L", (n, 1))
    for i in range(n):
        u = i / max(1, n - 1)
        for (p, a), (q, c) in zip(stops, stops[1:]):
            if p <= u <= q:
                line.putpixel((i, 0), round(a + (c - a) * (u - p) / (q - p)))
                break
    strip = line if horizontal else line.transpose(Image.Transpose.ROTATE_270)
    strip = strip.resize((x1 - x0, y1 - y0))
    img.paste(Image.merge("RGB", [strip.point([min(255, round(i * k)) for i in range(256)]) for k in WHITE]), (x0, y0))


def harmonize(front):
    """Front of the oven, seen exactly from the front: one white, one metal, everything square. The symbols,
    the red light and the light on the door are those of the photo, the rest is drawn in the same place"""
    size = front.size
    grey = front.convert("L")
    right = size[0] - 4
    img = Image.new("RGB", size, PAGE)
    img.paste(front.crop(DOOR).convert("L").convert("RGB"), DOOR[:2])
    # panel: metal edge, printed glass
    metal(img, (4, 3, right, 204), [(0, 236), (0.03, 196), (1, 206)])
    glass = Image.new("RGB", size)
    metal(glass, (8, 8, right - 4, 203), [(0, PRINT + 5), (0.5, PRINT), (1, PRINT - 6)])
    # knob, flat: a slanted bar and its short shadow
    ux, uy = math.sin(math.radians(33)), -math.cos(math.radians(33))
    def bar(cx, cy, length, width):
        a, b = length / 2, width / 2
        return [(cx + s * a * ux + q * b * uy, cy + s * a * uy - q * b * ux) for s, q in ((1, 1), (1, -1), (-1, -1), (-1, 1))]
    cx, cy = 1485, 106
    glass = shade(glass, mask(size, "poly", bar(cx + 5, cy + 8, 150, 46), blur=8), 0.5)
    glass = Image.composite(Image.blend(glass, Image.new("RGB", size, (HOLE, HOLE, HOLE)), 0.5), glass, holes(size))
    ink = Image.new("L", size, 0)
    for b in ((815, 86, 905, 126), SYMBOL):
        ink.paste(grey.crop(b).filter(ImageFilter.GaussianBlur(0.8)).point(lambda v: 255 if v < 95 else max(0, (135 - v) * 6)), b)
    glass = Image.composite(Image.new("RGB", size, (38, 38, 40)), glass, ink)
    glass = Image.composite(front, glass, mask(size, "round", [(1351, 85), (1385, 123)], radius=4, blur=0.6))     # red light
    for length, width, level in ((148, 42, 168), (146, 39, 246), (138, 31, 234)):       # edge, chamfer, top
        glass = Image.composite(Image.new("RGB", size, tuple(round(level * k) for k in WHITE)), glass, mask(size, "poly", bar(cx, cy, length, width), blur=0.6))
    hx, hy = cx + 56 * ux, cy + 56 * uy
    glass = Image.composite(Image.new("RGB", size, (122, 120, 116)), glass, mask(size, "ellipse", [(hx - 8, hy - 8), (hx + 8, hy + 8)]))
    img = Image.composite(glass, img, mask(size, "round", [(8, 8), (right - 4, 203)], radius=2, blur=0.6))
    metal(img, (4, 204, right, 232), [(0, 242), (0.12, 226), (0.55, 176), (1, 92)])
    # ventilation slots
    ImageDraw.Draw(img).rectangle((4, 232, right, 254), fill=(12, 12, 13))
    for i in range(1, 17):
        x = 4 + (right - 4) * i // 17
        metal(img, (x - 4, 234, x + 5, 254), [(0, 18), (0.5, 52), (1, 18)], horizontal=True)
    # frame of the door, and its handle on the whole height
    edge = DOOR[2]
    metal(img, (4, 255, edge, 268), [(0, 120), (0.35, 238), (0.7, 214), (1, 150)])
    metal(img, (4, 1508, edge, 1522), [(0, 170), (0.35, 240), (0.7, 190), (1, 84)])
    metal(img, (4, 266, 17, 1510), [(0, 130), (0.4, 232), (0.75, 214), (1, 140)], horizontal=True)
    grip = img.copy()
    metal(grip, (edge - 3, 255, right, 1522), [(0, 150), (0.12, 244), (0.3, 232), (0.8, 214), (1, 146)], horizontal=True)
    return Image.composite(grip, img, mask(size, "round", [(edge - 3, 255), (right, 1522)], radius=6))


def panel(img):
    """Bottom heat symbol lit, touch screen bonded behind the 3 mm glass"""
    size = img.size
    # symbol: its black ink becomes light
    ink = Image.new("L", size, 0)
    ink.paste(img.crop(SYMBOL).convert("L").filter(ImageFilter.GaussianBlur(1)).point(lambda v: 255 if v < 95 else max(0, (135 - v) * 6)), SYMBOL)
    img = light(img, ink.filter(ImageFilter.GaussianBlur(9)), HOT, 0.9)
    img = Image.composite(Image.new("RGB", size, HOT), img, ink)
    # screen, at the back of the glass
    x0, y0, x1, y1 = WINDOW
    shot = Image.open(HERE / "screenshots" / "en_main.png").convert("RGB")
    # the touch screen takes the place of the timer and fits its window exactly, edge to edge
    back = Image.new("RGB", size, (9, 10, 11))
    back.paste(shot.resize((x1 - x0, y1 - y0), Image.Resampling.LANCZOS), (x0, y0))
    # it is 3 mm under the surface of the glass: as on the photo of the timer, the edge of the window throws a
    # clear shadow on it, at the top and on the left
    lit = mask(size, "round", [(x0 + GLASS_MM, y0 + GLASS_MM), (x1 + 20, y1 + 20)], radius=5, blur=1.6)
    back = shade(back, ImageChops.invert(lit), 0.55)
    near = mask(size, "round", [(x0 + 3, y0 + 3), (x1 + 20, y1 + 20)], radius=5, blur=2.5)
    back = shade(back, ImageChops.invert(near), 0.4)
    window = mask(size, "round", corners(WINDOW), radius=6)
    img = Image.composite(back, img, window)
    return img


def flare(img):
    """One soft flare on the surface of the glass, over the panel, the touch screen and the door alike: it ties them
    together and shows that the screen is under the glass"""
    cx, cy = FLARE
    for rx, ry, strength in ((1500, 1250, 0.22), (420, 300, 0.20)):
        halo = ImageChops.invert(Image.radial_gradient("L")).point(lambda v: round(255 * (v / 255) ** 1.7))
        glow = Image.new("L", img.size, 0)
        glow.paste(halo.resize((2 * rx, 2 * ry), Image.Resampling.BICUBIC), (cx - rx, cy - ry))
        glow.paste(0, (0, 232, img.width, 255))         # the air vent is not glass
        img = light(img, glow, (250, 250, 247), strength)
    return img


def draw():
    front = harmonize(Image.open(HERE / "front.webp").convert("RGB"))
    page = Image.new("RGB", (W, H), PAGE)
    page.paste(flare(panel(door(front))), (LEFT, TOP), mask(front.size, "round", [(4, 3), (front.width - 4, 1522)], radius=4))
    return page


if __name__ == "__main__":
    draw().save(HERE / "cover.jpg", quality=84, subsampling=0, optimize=True)
