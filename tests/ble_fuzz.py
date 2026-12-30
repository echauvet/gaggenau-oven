"""Host fuzz test of the Bluetooth decoders (tests/host/ble_fuzz.cpp), one
process per core, each with its own random seed.

    python tests/ble_fuzz.py [rounds per process, default 2000000]

Needs Linux and a C++ compiler: $CXX (default g++), e.g. CXX="python -m ziglang c++".
"""
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main() -> int:
    rounds = sys.argv[1] if len(sys.argv) > 1 else "2000000"
    header = (ROOT / "firmware" / "bt" / "ble_scan.h").read_text(encoding="utf-8")
    parts = [re.search(rf"^namespace {n} \{{.*?^\}}  // namespace {n}$", header, re.S | re.M) for n in ("ble_adv", "ble_learn")]
    if None in parts:
        sys.exit("ble_adv / ble_learn not found in ble_scan.h")
    with tempfile.TemporaryDirectory() as tmp:
        Path(tmp, "ble_extract.h").write_text("\n".join(p.group(0) for p in parts), encoding="utf-8")
        exe = str(Path(tmp, "ble_fuzz"))
        subprocess.run([*os.environ.get("CXX", "g++").split(), "-std=c++17", "-O1", "-g", "-fsanitize=undefined",
                        "-fno-sanitize-recover=all", "-I", tmp, str(ROOT / "tests" / "host" / "ble_fuzz.cpp"), "-o", exe], check=True)
        n = os.cpu_count() or 1
        runs = [subprocess.Popen([exe, str(seed), rounds], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                for seed in range(1, n + 1)]
        bad = 0
        for seed, p in enumerate(runs, 1):
            out = p.communicate()[0]
            if p.returncode:
                bad += 1
                print(f"seed {seed}: exit {p.returncode}\n{out[:1500]}")
    print(f"ble_fuzz: {n} x {int(rounds):,} frames, {bad} failure(s)")
    return bool(bad)


if __name__ == "__main__":
    sys.exit(main())
