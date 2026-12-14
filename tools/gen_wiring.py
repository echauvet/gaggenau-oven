"""Draws docs/images/wiring.png: the proposed wiring of the oven controller
(pins of four.yaml). Usage: python tools/gen_wiring.py

Low voltage: WT32-SC01 Plus EXT connector -> 2-channel relay module and
MAX31865 (PT100, 3 wires). Mains: the oven's original thermostat stays in
series, the relays only switch the elements below it.
"""
import os
from PIL import Image, ImageDraw, ImageFont

W, H = 1400, 820
img = Image.new("RGB", (W, H), "white")
d = ImageDraw.Draw(img)
FONT_DIR = "C:/Windows/Fonts/"


def font(size, bold=False):
    for name in (("arialbd.ttf" if bold else "arial.ttf"), "DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(FONT_DIR + name, size)
        except OSError:
            pass
    return ImageFont.load_default()


F_T, F_B, F_S = font(26, True), font(18, True), font(16)
INK, GREY, RED, BLUE, GREEN, ORANGE = "#222", "#888", "#c0392b", "#2c6fbb", "#2e8b57", "#d4820a"


def box(x, y, w, h, title, sub=None, fill="#f4f6f8"):
    d.rounded_rectangle((x, y, x + w, y + h), 14, fill=fill, outline=INK, width=2)
    d.text((x + 14, y + 10), title, font=F_B, fill=INK)
    if sub:
        d.text((x + 14, y + 34), sub, font=F_S, fill=GREY)


def pin(x, y, label, right=True):
    d.ellipse((x - 5, y - 5, x + 5, y + 5), fill=INK)
    if right:
        d.text((x + 10, y - 10), label, font=F_S, fill=INK)
    else:
        tw = d.textlength(label, font=F_S)
        d.text((x - 10 - tw, y - 10), label, font=F_S, fill=INK)


def wire(points, color, width=3):
    d.line(points, fill=color, width=width, joint="curve")


# ---- title
d.text((30, 18), "Gaggenau oven controller - proposed wiring", font=F_T, fill=INK)
d.text((30, 52), "Low voltage on the left, mains on the right. The original thermostat stays in series.",
       font=F_S, fill=GREY)

# ---- WT32-SC01 Plus and its EXT connector
box(30, 100, 300, 470, "WT32-SC01 Plus", "ESP32-S3, EXT connector")
EXT = [("1  +5V", RED), ("2  GND", INK), ("3  IO10", BLUE), ("4  IO11", GREEN),
       ("5  IO12", BLUE), ("6  IO13", BLUE), ("7  IO14", BLUE), ("8  IO21", GREEN)]
ext_y = {}
for i, (lab, col) in enumerate(EXT):
    y = 190 + i * 45
    pin(330, y, lab, right=False)
    ext_y[i + 1] = y

# ---- relay module
RX, RY = 520, 100
box(RX, RY, 300, 250, "2-channel relay module", "5 V coils, logic inputs")
rel = {"VCC": RY + 90, "GND": RY + 130, "IN1": RY + 170, "IN2": RY + 210}
for k, y in rel.items():
    pin(RX, y, k)
# relay contacts (right side)
con = {"CH1 COM": RY + 90, "CH1 NO": RY + 130, "CH2 COM": RY + 170, "CH2 NO": RY + 210}
for k, y in con.items():
    pin(RX + 300, y, k, right=False)

# ---- MAX31865
MX, MY = 520, 410
box(MX, MY, 300, 300, "MAX31865 (Rref 430 ohm)", "PT100, 3-wire jumpers")
mx = {"VIN": MY + 90, "GND": MY + 125, "CS": MY + 160, "CLK": MY + 195, "SDI": MY + 230, "SDO": MY + 265}
for k, y in mx.items():
    pin(MX, y, k)
rtd = {"F+ / RTD+": MY + 130, "RTD-": MY + 185, "F-": MY + 240}
for k, y in rtd.items():
    pin(MX + 300, y, k, right=False)


def route(i, x_mid, y_to, x_to, color):
    y0 = ext_y[i]
    wire([(330, y0), (x_mid, y0), (x_mid, y_to), (x_to, y_to)], color)


# power: +5V and GND to both boards
route(1, 420, rel["VCC"], RX, RED)
route(1, 420, mx["VIN"], MX, RED)
route(2, 440, rel["GND"], RX, INK)
route(2, 440, mx["GND"], MX, INK)
# relay inputs
route(4, 460, rel["IN1"], RX, GREEN)
route(8, 480, rel["IN2"], RX, GREEN)
# SPI
route(3, 380, mx["CS"], MX, BLUE)
route(5, 395, mx["CLK"], MX, BLUE)
route(6, 365, mx["SDI"], MX, BLUE)
route(7, 350, mx["SDO"], MX, BLUE)

# PT100 (3 wires: two on one side, one on the other)
PX, PY = 900, 560
d.rectangle((PX + 120, PY - 10, PX + 200, PY + 120), outline=INK, width=2, fill="#fff7e6")
d.text((PX + 128, PY + 40), "PT100", font=F_B, fill=INK)
d.text((PX + 105, PY + 130), "in the oven", font=F_S, fill=GREY)
wire([(MX + 300, rtd["F+ / RTD+"]), (PX + 60, rtd["F+ / RTD+"]), (PX + 60, PY + 10), (PX + 120, PY + 10)], ORANGE)
wire([(MX + 300, rtd["RTD-"]), (PX + 80, rtd["RTD-"]), (PX + 80, PY + 90), (PX + 120, PY + 90)], ORANGE)
wire([(MX + 300, rtd["F-"]), (PX + 100, rtd["F-"]), (PX + 100, PY + 100), (PX + 120, PY + 100)], ORANGE)

# ---- mains side
SX = 1010
d.rounded_rectangle((SX - 20, 90, W - 30, 520), 14, outline=RED, width=2)
d.text((SX, 100), "MAINS 230 V  (qualified person only)", font=F_B, fill=RED)
L_Y, N_X = 160, W - 60
d.text((SX, L_Y - 30), "L", font=F_B, fill=INK)
d.text((N_X - 6, 130), "N", font=F_B, fill=INK)
wire([(N_X, 150), (N_X, 470)], "#3b6fd1")
# thermostat
d.rounded_rectangle((SX + 40, L_Y - 18, SX + 210, L_Y + 18), 8, fill="#fdecea", outline=INK, width=2)
d.text((SX + 50, L_Y - 10), "Oven thermostat", font=F_S, fill=INK)
wire([(SX, L_Y), (SX + 40, L_Y)], "#7a4a1a")
T_OUT = SX + 210
# from thermostat to both relay COMs
wire([(T_OUT, L_Y), (T_OUT + 20, L_Y), (T_OUT + 20, 215), (RX + 300 + 10, 215), (RX + 300 + 10, con["CH1 COM"]), (RX + 300, con["CH1 COM"])], "#7a4a1a")
wire([(T_OUT + 20, 215), (T_OUT + 20, 300), (RX + 300 + 30, 300), (RX + 300 + 30, con["CH2 COM"]), (RX + 300, con["CH2 COM"])], "#7a4a1a")


def element(y, label):
    d.rectangle((SX + 120, y - 16, SX + 290, y + 16), fill="#fff2e0", outline=INK, width=2)
    d.text((SX + 128, y - 10), label, font=F_S, fill=INK)
    wire([(SX + 290, y), (N_X, y)], "#3b6fd1")


element(370, "Convection 2200 W")
element(450, "Bottom 1200 W / grill")
d.text((SX + 120, 474), "(selector of the oven)", font=F_S, fill=GREY)
wire([(RX + 300, con["CH1 NO"]), (RX + 300 + 50, con["CH1 NO"]), (RX + 300 + 50, 370), (SX + 120, 370)], "#7a4a1a")
wire([(RX + 300, con["CH2 NO"]), (RX + 300 + 70, con["CH2 NO"]), (RX + 300 + 70, 450), (SX + 120, 450)], "#7a4a1a")

# ---- notes
notes = [
    "- IO11 = relay 1 (convection, always on while cooking), IO21 = relay 2 (bottom or grill).",
    "- MAX31865 on SPI: CS IO10, CLK IO12, SDI IO13, SDO IO14; 3-wire PT100: close \"2/3 Wire\",",
    "  cut \"2-4\", bridge \"3-4\" on the board. Without it, a thermal model stands in.",
    "- Relay contacts in series AFTER the oven thermostat: the controller can only switch heating off.",
    "- The oven fan stays on its own circuit (not switched by the controller).",
]
for i, t in enumerate(notes):
    d.text((30, 730 + i * 18 - 0), t, font=font(15), fill=INK)

out = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "docs", "images", "wiring.png")
os.makedirs(os.path.dirname(out), exist_ok=True)
img.save(out, optimize=True)
print("->", out)
