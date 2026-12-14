"""Generates icons/clock_menu.png: clock icon of the settings menu ("Date and
time" tile), white on transparent, recolored with the accent color on screen
(like the Montserrat symbols of the other tiles). Usage: python tools/gen_menu_icons.py
"""
import os
from PIL import Image, ImageDraw

S = 4                      # drawn 4x larger, then reduced (smooth edges)
W = 30
img = Image.new("LA", (W * S, W * S), (255, 0))
d = ImageDraw.Draw(img)
c = W * S / 2
r = W * S / 2 - 1.5 * S
d.ellipse((c - r, c - r, c + r, c + r), outline=(255, 255), width=int(3 * S))
d.line((c, c, c, c - r * 0.62), fill=(255, 255), width=int(3 * S))          # hour hand: 12
d.line((c, c, c + r * 0.48, c + r * 0.2), fill=(255, 255), width=int(3 * S))  # minute hand
d.ellipse((c - 2 * S, c - 2 * S, c + 2 * S, c + 2 * S), fill=(255, 255))
img = img.resize((W, W), Image.LANCZOS)
out = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "icons", "clock_menu.png")
img.save(out)
print("->", out)
