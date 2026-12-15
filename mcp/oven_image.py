"""Pictures for the oven reminders (notify tool, image argument).

A picture is given as an emoji ("🍗"), an image URL (http/https), a data: URI
or a local file (PNG, JPEG, GIF, WebP...). It is turned into what the oven's
screen draws directly: frames of at most 112 x 112 pixels in LVGL RGB565A8
(per frame: RGB565 little-endian plane, then alpha plane). An animated image
keeps up to 16 frames; the side shrinks so that it fits the oven's 192 KB
per picture (firmware/ui/reminders.h).
"""
from __future__ import annotations

import base64
import io
import math
import urllib.request
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageSequence

SIDE = 112                  # largest side shown on the oven
MIN_SIDE = 48               # smallest side kept for an animation (else fewer frames)
MAX_FRAMES = 16
MAX_BYTES = 192 * 1024      # one picture on the oven (3 bytes per pixel per frame)
FETCH_MAX = 8 * 1024 * 1024
EMOJI_FONTS = [r"C:\Windows\Fonts\seguiemj.ttf",
               "/System/Library/Fonts/Apple Color Emoji.ttc",
               "/usr/share/fonts/truetype/noto/NotoColorEmoji.ttf"]


def _is_emoji(spec: str) -> bool:
    return len(spec) <= 16 and not any(c in spec for c in "/\\:.") and any(ord(c) >= 0x2100 for c in spec)


def _emoji(spec: str) -> Image.Image:
    for path in EMOJI_FONTS:
        if Path(path).exists():
            break
    else:
        raise ValueError("no color emoji font on this computer: give an image URL instead")
    font = ImageFont.truetype(path, 109)   # 109: the size color bitmap emoji fonts are drawn at
    im = Image.new("RGBA", (160, 160), (0, 0, 0, 0))
    ImageDraw.Draw(im).text((80, 80), spec, font=font, anchor="mm", embedded_color=True)
    box = im.getchannel("A").getbbox()
    if box is None:
        raise ValueError("this emoji cannot be drawn: give an image URL instead")
    return im.crop(box)


def _open(spec: str, allow_files: bool) -> Image.Image:
    if spec.startswith("data:"):
        try:
            raw = base64.b64decode(spec.split(",", 1)[1], validate=False)
        except (IndexError, ValueError) as e:
            raise ValueError("bad data: URI") from e
    elif spec.startswith(("http://", "https://")):
        req = urllib.request.Request(spec, headers={"User-Agent": "oven-mcp"})
        with urllib.request.urlopen(req, timeout=15) as r:
            raw = r.read(FETCH_MAX + 1)
        if len(raw) > FETCH_MAX:
            raise ValueError("image larger than 8 MB")
    elif allow_files:
        path = Path(spec).expanduser()
        if not path.is_file():
            raise ValueError("image file not found: %s" % spec)
        raw = path.read_bytes()
    else:
        raise ValueError("local files are not allowed in HTTP mode: give an image URL or a data: URI")
    try:
        im = Image.open(io.BytesIO(raw))
        im.load()
    except Exception as e:
        raise ValueError("not an image Pillow can read (PNG, JPEG, GIF, WebP...)") from e
    return im


def _frames(im: Image.Image) -> tuple[list[Image.Image], list[int]]:
    frames, times = [], []
    for f in ImageSequence.Iterator(im):
        frames.append(f.convert("RGBA"))
        times.append(int(f.info.get("duration", 100) or 100))
    return frames, times


def _rgb565a8(im: Image.Image) -> bytes:
    px = im.tobytes()   # RGBA
    n = im.width * im.height
    color = bytearray(2 * n)
    alpha = bytearray(n)
    for i in range(n):
        r, g, b, a = px[4 * i:4 * i + 4]
        v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
        color[2 * i] = v & 0xFF
        color[2 * i + 1] = v >> 8
        alpha[i] = a
    return bytes(color) + bytes(alpha)


def prepare(spec: str, allow_files: bool = True) -> dict:
    """Picture ready for the oven: {w, h, frames, delay_ms, data}."""
    spec = spec.strip()
    if _is_emoji(spec):
        frames, times = [_emoji(spec)], [0]
    else:
        frames, times = _frames(_open(spec, allow_files))
    total_ms = sum(times)
    if len(frames) > MAX_FRAMES:   # evenly spread frames, same total duration
        keep = [round(i * (len(frames) - 1) / (MAX_FRAMES - 1)) for i in range(MAX_FRAMES)]
        frames = [frames[i] for i in keep]
    # side: as large as the oven's memory allows for this number of frames
    while True:
        side = min(SIDE, int(math.sqrt(MAX_BYTES / (3 * len(frames)))))
        if side >= MIN_SIDE or len(frames) <= 2:
            break
        frames = frames[::2]
    first = frames[0].copy()
    first.thumbnail((side, side), Image.LANCZOS)
    size = first.size
    data = b"".join(_rgb565a8(f.resize(size, Image.LANCZOS)) for f in frames)
    delay = max(20, min(5000, total_ms // len(frames))) if len(frames) > 1 else 0
    return {"w": size[0], "h": size[1], "frames": len(frames), "delay_ms": delay, "data": data}
