"""Increments the firmware version in four.yaml (esphome > project > version).

Run before each compile:  python tools/bump_version.py   ->  1.1.0 becomes 1.1.1
The version is shown in Home Assistant (device info) and in Settings > Info,
which also tells whether a freshly flashed firmware is really running.
"""
import re
import sys
from pathlib import Path

path = Path(__file__).resolve().parents[1] / "four.yaml"
raw = path.read_bytes()
crlf = b"\r\n" in raw
text = raw.decode("utf-8")

pattern = re.compile(r'(\r?\n  project:\r?\n(?:    [^\r\n]*\r?\n)*?    version: ")(\d+)\.(\d+)\.(\d+)(")')
m = pattern.search(text)
if not m:
    sys.exit("version line not found in four.yaml")
major, minor, build = int(m.group(2)), int(m.group(3)), int(m.group(4)) + 1
new = f"{major}.{minor}.{build}"
text = text[: m.start(2)] + new + text[m.end(4):]
path.write_bytes(text.encode("utf-8"))
print(new)
