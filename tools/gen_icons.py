"""Generates the cooking-mode icons (original pictograms, white on transparent).

  icons/fan.png        : convection (fan blades inside a circle)
  icons/grill.png      : oven with a zigzag heating element at the top
  icons/bottom.png     : oven with a heating element at the bottom
  icons/spectrum.png   : rainbow bar for the free-color slider
  icons/*_s.png        : 18 px versions (relay status, top bar)
  icons/bottom_v*.png  : bottom element heating, animated heat waves (top bar)
  icons/grill_v*.png   : grill heating, animated heat waves (top bar)
  icons/fan_r*.png     : rotating fan, 8 positions (top bar)
  icons/flake_*.png    : snowflakes (soft and crystal, + 12 rotation frames) for the Christmas theme
  icons/autotune_s.png : PID autotune, sparkles (top bar, 18 px)

Drawn at 8x then downscaled (antialiasing). LVGL recolors them
(image_recolor) to follow the theme.
Usage (ESPHome Builder Python, which includes Pillow):
  python -I gen_icons.py
"""
import math
import os

from PIL import Image, ImageDraw

SIZE = 40        # final size (px)
X = 8            # supersampling factor
T = SIZE * X
STROKE = 17      # stroke width at 8x scale (~2 px final)
FOLDER = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "icons")


def new_canvas():
    img = Image.new("LA", (T, T), (255, 0))
    return img, ImageDraw.Draw(img)


def save(img, name, small=False):
    if small:  # 18 px version for the top bar (relay status)
        img.resize((18, 18), Image.LANCZOS).save(os.path.join(FOLDER, name.replace(".png", "_s.png")))
    img = img.resize((SIZE, SIZE), Image.LANCZOS)
    img.save(os.path.join(FOLDER, name))


def frame(d):
    m = STROKE // 2 + 6
    d.rounded_rectangle([m, m, T - m, T - m], radius=34, outline=(255, 255), width=STROKE)


def fan(offset=0.0):
    img, d = new_canvas()
    c = T / 2
    r = T / 2 - STROKE / 2 - 4
    d.ellipse([c - r, c - r, c + r, c + r], outline=(255, 255), width=STROKE)
    # Three blades: ellipses rotated around the center
    for angle in (0, 120, 240):
        blade = Image.new("LA", (T, T), (255, 0))
        db = ImageDraw.Draw(blade)
        db.ellipse([c - 26, c - 82, c + 26, c - 10], fill=(255, 255))
        blade = blade.rotate(angle + 25 + offset, resample=Image.BICUBIC, center=(c, c))
        img.alpha_composite(blade)
    d.ellipse([c - 15, c - 15, c + 15, c + 15], fill=(255, 255))
    return img


def fan_icons():
    save(fan(), "fan.png", small=True)
    # Rotating fan (top bar, 18 px): 8 blade positions over 120 deg
    # (3 blades -> the pattern repeats every 120 deg), drawn large then
    # downscaled: smooth rotation with a perfectly still circle (no LVGL
    # image rotation, which makes such a small icon jitter)
    for k in range(8):
        fan(-k * 15.0).resize((18, 18), Image.LANCZOS).save(
            os.path.join(FOLDER, f"fan_r{k}.png"))


def grill():
    img, d = new_canvas()
    frame(d)
    # Zigzag element under the oven top: symmetric and full-width (starts and
    # ends at the same height, centered) to show heat spread over the whole
    # surface.
    y_top, y_bot = 60, 92
    x0, x1, n = 48, T - 48, 8                 # 8 segments -> 9 points
    pts = [(x0 + (x1 - x0) * i / n, y_top if i % 2 == 0 else y_bot) for i in range(n + 1)]
    d.line(pts, fill=(255, 255), width=STROKE, joint="curve")
    save(img, "grill.png", small=True)


def bottom():
    img, d = new_canvas()
    frame(d)
    # Straight element at the bottom of the oven
    y = T - 70
    d.line([(64, y), (T - 64, y)], fill=(255, 255), width=STROKE + 2)
    save(img, "bottom.png", small=True)


def spectrum(w=404, h=14):
    """Rainbow bar (hue 0..360) with rounded ends: background of the
    free-color slider (Theme page)."""
    import colorsys
    X2 = 4
    W, H = w * X2, h * X2
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    px = img.load()
    for x in range(W):
        r, g, b = colorsys.hsv_to_rgb(x / (W - 1), 0.85, 1.0)
        for y in range(H):
            px[x, y] = (int(r * 255), int(g * 255), int(b * 255), 255)
    mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, W - 1, H - 1], radius=H // 2, fill=255)
    img.putalpha(mask)
    img.resize((w, h), Image.LANCZOS).save(os.path.join(FOLDER, "spectrum.png"))


def flakes():
    """Snowflakes: soft (blurred, distant) and 6-branch crystals (close)."""
    from PIL import ImageFilter
    # Soft flakes: blurred disk (distant)
    for size in (5, 8):
        X3 = 8
        W = size * X3
        img = Image.new("LA", (W, W), (255, 0))
        d = ImageDraw.Draw(img)
        m = W * 0.22
        d.ellipse([m, m, W - m, W - m], fill=(255, 255))
        img = img.filter(ImageFilter.GaussianBlur(W * 0.12))
        img.resize((size, size), Image.LANCZOS).save(os.path.join(FOLDER, f"flake_soft_{size}.png"))
    # Crystals: 6 branches with small side branches (close)
    for size in (12, 17):
        X3 = 10
        W = size * X3
        img = Image.new("LA", (W, W), (255, 0))
        d = ImageDraw.Draw(img)
        c = W / 2
        r = W * 0.46
        th = max(2, int(W * 0.07))
        for k in range(6):
            a = math.radians(90 + 60 * k)
            ux, uy = math.cos(a), -math.sin(a)
            d.line([(c, c), (c + ux * r, c + uy * r)], fill=(255, 255), width=th)
            for f, ln in ((0.5, 0.28), (0.75, 0.2)):   # V-shaped side branches
                bx, by = c + ux * r * f, c + uy * r * f
                for s in (-1, 1):
                    b = a + s * math.radians(45)
                    d.line([(bx, by), (bx + math.cos(b) * r * ln, by - math.sin(b) * r * ln)],
                           fill=(255, 255), width=max(1, th - 2))
        d.ellipse([c - th, c - th, c + th, c + th], fill=(255, 255))
        img.resize((size, size), Image.LANCZOS).save(os.path.join(FOLDER, f"flake_crystal_{size}.png"))
        # Rotation frames: 12 positions over 60 deg (6-fold symmetry), rotated
        # before downscaling. The snow (snow.h) swaps images instead of
        # asking LVGL to rotate them at every frame (costly transform).
        for k in range(12):
            r = img.rotate(-5 * k, resample=Image.BICUBIC, center=(c, c))
            r.resize((size, size), Image.LANCZOS).save(os.path.join(FOLDER, f"flake_crystal_{size}_r{k}.png"))


def bottom_waves(n_frames=3):
    """Bottom element heating (top bar, 18 px): heat waves rising above the
    element. n_frames shifted frames, played in a loop."""
    y_elem = T - 70
    for k in range(n_frames):
        img, d = new_canvas()
        frame(d)
        d.line([(64, y_elem), (T - 64, y_elem)], fill=(255, 255), width=STROKE + 2)
        for col, x0 in enumerate((T * 0.32, T * 0.5, T * 0.68)):
            # position of the wave in its rising cycle (0 = bottom, 1 = top)
            phase = (k / n_frames + col / 3.0) % 1.0
            low = y_elem - 22 - phase * 70
            high = low - 70
            if high < 46:            # stay below the oven top
                continue
            pts = []
            for i in range(13):
                y = low - (low - high) * i / 12
                pts.append((x0 + math.sin(i / 12 * 2 * math.pi) * 14, y))
            alpha = int(255 * (1.0 - phase * 0.6))   # fades out as it rises
            d.line(pts, fill=(255, alpha), width=STROKE - 3, joint="curve")
        img.resize((18, 18), Image.LANCZOS).save(os.path.join(FOLDER, f"bottom_v{k}.png"))


def grill_waves(n_frames=3):
    """Grill heating (18 px): heat waves descending below the element."""
    y_top, y_bot = 60, 92
    for k in range(n_frames):
        img, d = new_canvas()
        frame(d)
        x0, x1, n = 48, T - 48, 8
        d.line([(x0 + (x1 - x0) * i / n, y_top if i % 2 == 0 else y_bot) for i in range(n + 1)],
               fill=(255, 255), width=STROKE, joint="curve")
        for col, xc in enumerate((T * 0.32, T * 0.5, T * 0.68)):
            phase = (k / n_frames + col / 3.0) % 1.0
            high = y_bot + 22 + phase * 70
            low = high + 70
            if low > T - 46:
                continue
            pts = [(xc + math.sin(i / 12 * 2 * math.pi) * 14, high + (low - high) * i / 12) for i in range(13)]
            d.line(pts, fill=(255, int(255 * (1.0 - phase * 0.6))), width=STROKE - 3, joint="curve")
        img.resize((18, 18), Image.LANCZOS).save(os.path.join(FOLDER, f"grill_v{k}.png"))


def autotune():
    """PID autotune (18 px): sparkles (large 4-point star + small one), the
    usual symbol for smart / automatic features."""
    img, d = new_canvas()

    def sparkle(cx, cy, r):
        # curved-edge points (astroid): x = r*cos^3, y = r*sin^3
        pts = [(cx + r * math.cos(a) ** 3, cy + r * math.sin(a) ** 3)
               for a in (k * 2 * math.pi / 160 for k in range(160))]
        d.polygon(pts, fill=(255, 255))

    sparkle(T * 0.42, T * 0.58, T * 0.40)
    sparkle(T * 0.78, T * 0.22, T * 0.19)
    img.resize((18, 18), Image.LANCZOS).save(os.path.join(FOLDER, "autotune_s.png"))


if __name__ == "__main__":
    os.makedirs(FOLDER, exist_ok=True)
    autotune()
    grill_waves()
    bottom_waves()
    flakes()
    fan_icons()
    grill()
    bottom()
    spectrum()
    print("icons generated in", FOLDER)
