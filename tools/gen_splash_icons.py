# Stencils of the boot splash step icons (splash.h), like the logo's
# (gen_logo.py): BLACK everywhere, TRANSPARENT where the icon is, so that the
# steel plate and its moving shine show through, exactly like the letters.
#   icons/wifi_stencil.png   dot + 3 arcs (225..315 degrees, width 5, round caps)
#   icons/clock_stencil.png  ring only (outer radius 22, width 3); the hands
#                            and the center dot are LVGL objects (splash.h)
# Geometry shared with splash.h (ICON_W, ICON_H, RADIUS[], arc width): to be
# changed together. Run: python tools/gen_splash_icons.py
import math
import os

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))   # project root
W, H = 76, 56          # splash.h ICON_W, ICON_H
SS = 8                 # supersampling (smooth edges)


def stencil(draw_shape, name):
    m = Image.new("L", (W * SS, H * SS), 0)   # icon mask, 255 = icon
    d = ImageDraw.Draw(m)
    draw_shape(d)
    m = m.resize((W, H), Image.LANCZOS)
    img = Image.new("RGBA", (W, H), (0, 0, 0, 255))
    alpha = m.point(lambda v: 255 - v)       # icon: transparent
    img.putalpha(alpha)
    img.save(os.path.join(HERE, "icons", name))
    print("icons/" + name)


def s(v):
    return v * SS


def wifi(d):
    cx, cy = W / 2, H - 6                     # splash.h: cx, cy
    r = 4                                     # dot, diameter 8
    d.ellipse([s(cx - r), s(cy - r), s(cx + r), s(cy + r)], fill=255)
    width = 5
    for rad in (16, 29, 42):                  # splash.h RADIUS[]
        box = [s(cx - rad), s(cy - rad), s(cx + rad), s(cy + rad)]
        d.arc(box, 225, 315, fill=255, width=s(width))
        rm = rad - width / 2                  # round caps at both ends
        for a in (225, 315):
            px = cx + rm * math.cos(math.radians(a))
            py = cy + rm * math.sin(math.radians(a))
            e = width / 2
            d.ellipse([s(px - e), s(py - e), s(px + e), s(py + e)], fill=255)


def clock(d):
    cx, cy = W / 2, H / 2
    ro, w = 22, 3
    d.ellipse([s(cx - ro), s(cy - ro), s(cx + ro), s(cy + ro)], fill=255)
    ri = ro - w
    d.ellipse([s(cx - ri), s(cy - ri), s(cx + ri), s(cy + ri)], fill=0)


if __name__ == "__main__":
    stencil(wifi, "wifi_stencil.png")
    stencil(clock, "clock_stencil.png")
