"""Generates the Gaggenau wordmark stencil for the boot animation (splash.h).

  icons/logo_stencil.png : BLACK everywhere, TRANSPARENT inside the letters.

Why a stencil (inverted logo) rather than the logo itself: in the animation
the letters are a brushed-steel plate seen *through* the stencil. A light band
slides on the plate behind the stencil, so the shine only lights the letters,
like a reflection running over a stainless steel badge. LVGL can't mask an
object by an image cheaply; stacking plate + band + stencil does the same.

The outline is the Gaggenau wordmark from Wikimedia Commons
("Gaggenau Hausgeräte logo.svg"), absolute M / L / C / z commands only.
The two G counters, the A counters and the overlapping GG are separate
sub-paths: filled with the even-odd rule (XOR of each sub-path).
Drawn at 8x then downscaled (antialiasing).
Usage (ESPHome Builder Python, which includes Pillow):
  python -I gen_logo.py
"""
import os
import re

from PIL import Image, ImageChops, ImageDraw

WIDTH = 400      # final logo width (px); height follows the aspect ratio
MARGIN = 2       # black border around the letters (px)
X = 8            # supersampling factor
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "icons", "logo_stencil.png")

PATH = (
    "M 869.59813,1075.725 C 863.58651,1075.725 858.72313,1080.5885 858.72313,1086.6 C 858.72313,1092.6114 "
    "863.58651,1097.475 869.59813,1097.475 C 875.60938,1097.475 880.50438,1092.6114 880.50438,1086.6 C "
    "880.50438,1086.1502 880.49488,1085.6917 880.44188,1085.2562 L 880.41063,1084.5375 L 868.34813,1084.5375 "
    "L 868.34813,1088.975 L 874.81688,1088.975 C 874.36688,1090.259 873.82938,1091.0177 872.84813,1091.6312 C "
    "872.09167,1092.3476 870.88375,1092.5471 869.75438,1092.5375 C 866.30051,1092.5375 863.80738,1089.7056 "
    "863.84813,1086.475 C 863.88963,1083.2111 866.29538,1080.838 869.56688,1080.7562 C 871.32963,1080.7122 "
    "872.64863,1081.2072 873.78563,1082.3812 L 879.75438,1082.3812 C 878.09863,1078.4821 874.10126,1075.725 "
    "869.59813,1075.725 z M 907.31688,1075.725 C 901.30526,1075.725 896.44188,1080.5885 896.44188,1086.6 C "
    "896.44188,1092.6114 901.30526,1097.475 907.31688,1097.475 C 912.11689,1097.475 916.15096,1094.35 "
    "917.59813,1090.0375 C 919.04265,1094.3551 923.10731,1097.475 927.91063,1097.475 C 933.92213,1097.475 "
    "938.81688,1092.6114 938.81688,1086.6 C 938.81688,1086.1502 938.83876,1085.7855 938.78563,1085.35 L "
    "938.72313,1084.5375 L 926.66063,1084.5375 L 926.66063,1088.975 L 933.12938,1088.975 C 932.67963,1090.259 "
    "932.14213,1091.0177 931.16063,1091.6312 C 930.40417,1092.3476 929.19623,1092.5471 928.06688,1092.5375 C "
    "924.61301,1092.5375 922.12,1089.7056 922.16063,1086.475 C 922.20213,1083.2111 924.60763,1080.838 "
    "927.87938,1080.7562 C 929.64188,1080.7122 930.96126,1081.2072 932.09813,1082.3812 L 938.06688,1082.3812 C "
    "936.41113,1078.4821 932.41388,1075.725 927.91063,1075.725 C 922.60604,1075.725 918.18864,1079.5142 "
    "917.22313,1084.5375 L 906.03563,1084.5375 L 906.03563,1088.975 L 912.50438,1088.975 C 912.05426,1090.259 "
    "911.51726,1091.0177 910.53563,1091.6312 C 909.77966,1092.3476 908.57126,1092.5471 907.44188,1092.5375 C "
    "903.988,1092.5375 901.49463,1089.7056 901.53563,1086.475 C 901.577,1083.2111 904.01388,1080.838 "
    "907.28563,1080.7562 C 909.04813,1080.7122 910.33626,1081.2072 911.47313,1082.3812 L 917.44188,1082.3812 C "
    "915.78613,1078.4821 911.82001,1075.725 907.31688,1075.725 z M 990.47313,1075.9437 L 990.47313,1086.85 C "
    "990.48988,1089.8486 991.02613,1092.6726 993.09813,1094.8187 C 996.905,1098.372 1001.7675,1098.0904 "
    "1005.5044,1096.1937 C 1009.0131,1093.9475 1009.862,1090.6654 1009.8481,1086.85 L 1009.8481,1075.9437 L "
    "1004.5044,1075.9437 L 1004.5044,1086.9437 C 1004.3566,1090.1535 1003.4588,1092.1205 1000.1606,1092.475 C "
    "997.89726,1092.3249 995.98151,1091.5336 995.81688,1086.9437 L 995.81688,1075.9437 L 990.47313,1075.9437 z "
    "M 888.66063,1076.0062 L 877.37938,1097.225 L 883.34813,1097.225 L 884.91063,1094.0062 L 892.06688,1094.0062 "
    "L 893.53563,1097.1937 L 899.75438,1097.1937 L 888.66063,1076.0062 z M 952.62938,1076.0062 L "
    "939.56688,1076.0687 L 939.56688,1097.0375 L 952.66063,1097.0062 L 952.66063,1091.85 L 945.22313,1091.85 L "
    "945.22313,1088.6 L 952.22313,1088.6 L 952.22313,1084.3187 L 945.22313,1084.3187 L 945.22313,1081.0375 L "
    "952.62938,1081.0375 L 952.62938,1076.0062 z M 981.78563,1076.0062 L 972.41063,1093.6 L 972.41063,1076.0375 "
    "L 966.81688,1076.0375 L 966.81688,1086.1312 L 953.75438,1076.0687 L 953.75438,1097.0687 L "
    "959.22313,1097.0687 L 959.22313,1087.3812 L 971.25438,1096.3812 L 972.37938,1097.225 L 972.41063,1097.225 "
    "L 976.47313,1097.225 L 978.03563,1094.0062 L 985.19188,1094.0062 L 986.66063,1097.1937 L "
    "992.87938,1097.1937 L 981.78563,1076.0062 z M 888.72313,1085.9437 L 890.47313,1090.225 L "
    "886.66063,1090.225 L 888.72313,1085.9437 z M 981.84813,1085.9437 L 983.59813,1090.225 L 979.78563,1090.225 "
    "L 981.84813,1085.9437 z"
)


def subpaths(d):
    """Sub-paths as lists of points (cubic curves flattened in 24 steps)."""
    tok = re.findall(r"[MLCz]|-?\d+(?:\.\d+)?", d)
    out, cur, i, pos = [], [], 0, (0.0, 0.0)
    while i < len(tok):
        t = tok[i]
        if t == "M":
            cur = [(float(tok[i + 1]), float(tok[i + 2]))]
            pos = cur[0]
            i += 3
        elif t == "L":
            pos = (float(tok[i + 1]), float(tok[i + 2]))
            cur.append(pos)
            i += 3
        elif t == "C":
            p = [float(v) for v in tok[i + 1:i + 7]]
            x0, y0 = pos
            for k in range(1, 25):
                s = k / 24
                a, b, c, e = (1 - s) ** 3, 3 * (1 - s) ** 2 * s, 3 * (1 - s) * s * s, s ** 3
                cur.append((a * x0 + b * p[0] + c * p[2] + e * p[4], a * y0 + b * p[1] + c * p[3] + e * p[5]))
            pos = (p[4], p[5])
            i += 7
        else:  # z
            out.append(cur)
            i += 1
    return out


def main():
    subs = subpaths(PATH)
    xs = [x for s in subs for x, _ in s]
    ys = [y for s in subs for _, y in s]
    x0, y0 = min(xs), min(ys)
    scale = WIDTH / (max(xs) - x0)
    height = round((max(ys) - y0) * scale)
    W, H = WIDTH + 2 * MARGIN, height + 2 * MARGIN
    letters = Image.new("L", (W * X, H * X), 0)
    for s in subs:
        m = Image.new("L", letters.size, 0)
        ImageDraw.Draw(m).polygon([((x - x0) * scale * X + MARGIN * X, (y - y0) * scale * X + MARGIN * X)
                                   for x, y in s], fill=255)
        letters = ImageChops.logical_xor(letters.convert("1"), m.convert("1")).convert("L")
    letters = letters.resize((W, H), Image.LANCZOS)
    # Stencil: black, opaque outside the letters, transparent inside
    alpha = ImageChops.invert(letters)
    img = Image.merge("LA", (Image.new("L", (W, H), 0), alpha))
    img.save(OUT)
    print(f"{OUT}: {W} x {H}")


if __name__ == "__main__":
    main()
