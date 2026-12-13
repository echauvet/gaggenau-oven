"""Generates oui_table.h: who made a Bluetooth / network device.

Sources:
  - MAC address prefix (OUI, IEEE MA-L registry) -> manufacturer, from
    Wireshark's "manuf" file:
        https://www.wireshark.org/download/automated/data/manuf
  - Bluetooth SIG company identifier (manufacturer data of advertisements:
    tells the maker of a device with a random address) -> manufacturer:
        https://bitbucket.org/bluetooth-SIG/public/raw/main/assigned_numbers/company_identifiers/company_identifiers.yaml
Usage:  python gen_oui.py path/to/manuf path/to/company_identifiers.yaml
        ->  oui_table.h (next to this script)

Shown on the probe page (state line) and in the new-device message, to tell
what a Bluetooth device is (Telink, Apple, Sony...). Names shortened (no legal
suffixes, 22 characters at most, ASCII only: the screen fonts).

Compressed: the keys in ascending order, cut into blocks of BLOCK entries;
each block = its entries as "key - previous key (varint; 0 for the first,
whose key is in FIRST[]) + name + 0", raw deflate. A lookup bisects the
blocks' first keys, then inflates one block (oui.h, ROM inflater of the
ESP32-S3).
"""
import os
import re
import sys
import unicodedata
import zlib

MAX_LEN = 22
BLOCK = 512
# Legal / filler words dropped at the end of a name
TAIL = {"co", "co.", "corp", "corp.", "corporation", "inc", "inc.", "incorporated", "ltd", "ltd.", "limited",
        "llc", "l.l.c.", "gmbh", "ag", "sa", "s.a.", "s.a", "srl", "s.r.l.", "spa", "s.p.a.", "bv", "b.v.", "nv",
        "n.v.", "oy", "ab", "as", "a/s", "kg", "plc", "pte", "pty", "kk", "k.k.", "company", "&", "and", "the",
        "sas", "s.a.s.", "sarl", "gmbh&co", "co.,ltd", "co.,ltd.", "co.ltd", "co.ltd.", "corporate", "group",
        "holdings", "holding", "international", "industrial", "industries"}


def clean(long_name, short_name):
    s = long_name or short_name
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode()
    s = re.sub(r"\(.*?\)", " ", s)          # parentheses: city, former name...
    s = s.split(",")[0]                      # "Foo, Inc." -> "Foo"
    s = re.sub(r"\s+", " ", s).strip(" .-&")
    words = s.split(" ")
    while len(words) > 1 and words[-1].lower().strip(",") in TAIL:
        words.pop()
    # ALL CAPS names in title case (SAMSUNG ELECTRONICS -> Samsung Electronics);
    # short acronyms kept (LG, HTC, IBM)
    if s.isupper():
        words = [w if len(w) <= 3 else w.capitalize() for w in words]
    out = ""
    for w in words:                          # whole words up to MAX_LEN
        t = (out + " " + w).strip()
        if len(t) > MAX_LEN:
            break
        out = t
    if not out:
        out = words[0][:MAX_LEN]
    if not out:   # nothing left in ASCII: the short name, ASCII part
        out = unicodedata.normalize("NFKD", short_name).encode("ascii", "ignore").decode()[:MAX_LEN].strip()
    return out    # may be empty: entry dropped


def varint(x):
    """7 bits per byte, low first, high bit = more bytes follow."""
    out = b""
    while True:
        b, x = x & 0x7F, x >> 7
        if not x:
            return out + bytes([b])
        out += bytes([b | 0x80])


def emit(f, ns, ents, key_fmt):
    """One compressed table (namespace ns) of key -> name."""
    keys = sorted(ents)
    blobs, firsts, raw_max = [], [], 0
    for i in range(0, len(keys), BLOCK):
        raw, prev = b"", keys[i]
        for k in keys[i:i + BLOCK]:
            raw += varint(k - prev) + ents[k].encode("ascii") + b"\0"
            prev = k
        raw_max = max(raw_max, len(raw))
        c = zlib.compressobj(9, zlib.DEFLATED, -15)   # raw deflate
        blobs.append(c.compress(raw) + c.flush())
        firsts.append(keys[i])
    data = b"".join(blobs)
    f.write("\n// %d entries, %d blocks of %d, raw deflate (%d bytes)\n" % (len(keys), len(blobs), BLOCK, len(data)))
    f.write("namespace %s {\n" % ns)
    f.write("static const uint32_t BLOCKS = %d;\n" % len(blobs))
    f.write("static const uint32_t RAW_MAX = %d;   // largest inflated block (bytes)\n" % raw_max)
    f.write("// First key of each block\nstatic const uint32_t FIRST[] = {\n")
    for i in range(0, len(firsts), 8):
        f.write("".join(key_fmt % v + "," for v in firsts[i:i + 8]) + "\n")
    f.write("};\n// Start of each block in DATA (one more: the end)\nstatic const uint32_t AT[] = {\n")
    offs, pos = [], 0
    for b in blobs:
        offs.append(pos)
        pos += len(b)
    offs.append(pos)
    for i in range(0, len(offs), 10):
        f.write("".join("%d," % v for v in offs[i:i + 10]) + "\n")
    f.write("};\nstatic const uint8_t DATA[] = {\n")
    for i in range(0, len(data), 24):
        f.write("".join("%d," % b for b in data[i:i + 24]) + "\n")
    f.write("};\n}  // namespace %s\n" % ns)
    print("%s: %d entries, %d blocks, %d kB compressed (largest block %d bytes inflated)"
          % (ns, len(keys), len(blobs), len(data) // 1024, raw_max))


def main():
    # MAC prefixes (IEEE MA-L)
    ents = {}
    for line in open(sys.argv[1], encoding="utf-8"):
        if line.startswith("#") or not line.strip():
            continue
        p = [x.strip() for x in line.rstrip("\n").split("\t")]
        if len(p) < 2 or "/" in p[0] or len(p[0]) != 8:
            continue                          # MA-L (24-bit prefixes) only
        name = clean(p[2] if len(p) > 2 else "", p[1])
        if name:
            ents[int(p[0].replace(":", ""), 16)] = name
    # Bluetooth SIG company identifiers
    comp, val = {}, None
    for line in open(sys.argv[2], encoding="utf-8"):
        m = re.match(r"\s*- value: (0x[0-9A-Fa-f]+)", line)
        if m:
            val = int(m.group(1), 16)
            continue
        m = re.match(r"\s*name: '(.*)'\s*$", line) or re.match(r'\s*name: "(.*)"\s*$', line)
        if m and val is not None:
            name = clean(m.group(1).replace("''", "'"), "")
            if name:
                comp[val] = name
            val = None
    out = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "firmware", "bt", "oui_table.h")
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("// Generated by gen_oui.py: do not edit.\n")
        f.write("//  oui_data: MAC prefix (IEEE MA-L, from Wireshark's \"manuf\") -> manufacturer\n")
        f.write("//  company_data: Bluetooth SIG company identifier -> manufacturer\n")
        f.write("#pragma once\n#include <cstdint>\n")
        emit(f, "oui_data", ents, "0x%06X")
        emit(f, "company_data", comp, "0x%04X")
    print("->", out)


if __name__ == "__main__":
    main()
