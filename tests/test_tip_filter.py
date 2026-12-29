import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "firmware" / "bt" / "tip_filter.h"


def _header_constants():
    text = HEADER.read_text(encoding="utf-8")
    constants = {}
    patterns = {
        "window_ms": r"WINDOW_MS\s*=\s*(\d+)",
        "hold_ms": r"HOLD_MS\s*=\s*(\d+)",
        "rise_c": r"RISE_C\s*=\s*([0-9.]+)f",
    }
    for name, pattern in patterns.items():
        match = re.search(pattern, text)
        if not match:
            raise AssertionError("missing TipFilter constant: " + name)
        constants[name] = float(match.group(1))
    return constants


class TipFilterModel:
    def __init__(self, window_ms, hold_ms, rise_c):
        self.window_ms = int(window_ms)
        self.hold_ms = int(hold_ms)
        self.rise_c = rise_c
        self.last = None
        self.last_ms = 0
        self.hold_until = 0

    def reset(self):
        self.last = None
        self.last_ms = 0
        self.hold_until = 0

    def ignored(self, now):
        return self.hold_until != 0 and (now - self.hold_until) & 0x80000000

    def accept(self, tip, now):
        if self.hold_until != 0:
            if self.ignored(now):
                return False
            self.reset()
        if tip is None:
            return False
        if self.last is None or self.last_ms == 0 or now - self.last_ms > self.window_ms:
            self.last = tip
            self.last_ms = now
            return True

        rise = tip - self.last
        if now - self.last_ms <= self.window_ms and rise >= self.rise_c:
            self.hold_until = now + self.hold_ms
            if self.hold_until == 0:
                self.hold_until = 1
            return False

        self.last = tip
        self.last_ms = now
        return True


class TipFilterTests(unittest.TestCase):
    def setUp(self):
        c = _header_constants()
        self.c = c
        self.filter = TipFilterModel(c["window_ms"], c["hold_ms"], c["rise_c"])

    def test_threshold_values_are_documented(self):
        self.assertEqual(self.c["window_ms"], 60000)
        self.assertEqual(self.c["hold_ms"], 240000)
        self.assertEqual(self.c["rise_c"], 4.0)

    def test_first_tip_is_always_accepted(self):
        self.assertTrue(self.filter.accept(68.0, 1000))

    def test_normal_heating_remains_accepted(self):
        self.assertTrue(self.filter.accept(68.0, 1000))
        self.assertTrue(self.filter.accept(69.5, 11000))
        self.assertTrue(self.filter.accept(71.0, 21000))

    def test_jump_over_threshold_starts_four_minute_hold(self):
        self.assertTrue(self.filter.accept(68.0, 1000))
        self.assertFalse(self.filter.accept(72.5, 61000))
        self.assertTrue(self.filter.ignored(61000))
        self.assertFalse(self.filter.accept(73.0, 120000))

    def test_filter_recovers_after_hold(self):
        self.assertTrue(self.filter.accept(68.0, 1000))
        self.assertFalse(self.filter.accept(72.5, 61000))
        self.assertTrue(self.filter.accept(80.0, 301000))

    def test_gap_over_window_restarts_baseline(self):
        self.assertTrue(self.filter.accept(68.0, 1000))
        self.assertTrue(self.filter.accept(75.0, 61001))

    def test_nan_is_not_accepted(self):
        self.assertFalse(self.filter.accept(None, 1000))


if __name__ == "__main__":
    unittest.main()
