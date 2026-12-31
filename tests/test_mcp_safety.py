import asyncio
import base64
import importlib.util
import io
import sys
import unittest
from pathlib import Path


MODULE_PATH = Path(__file__).resolve().parents[1] / "mcp" / "oven_mcp.py"
sys.path.insert(0, str(MODULE_PATH.parent))   # its own modules (oven_image)
SPEC = importlib.util.spec_from_file_location("oven_mcp_under_test", MODULE_PATH)
oven_mcp = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(oven_mcp)


class SwitchInfo:
    def __init__(self, name):
        self.name = name


class FakeOven:
    def __init__(self):
        self.values = {
            "Oven": True,
            "Real mode (physical relays)": True,
            "Bottom heat": False,
            "Grill": False,
            "Bottom heat power": 1200,
        }
        self.entities = {name.lower(): SwitchInfo(name) for name in self.values}

    async def connect(self):
        return None

    def entity(self, name):
        return self.entities[name.lower()]

    def get(self, name):
        return self.values.get(name)

    async def set(self, name, value):
        self.values[name] = value
        if name == "Bottom heat" and value:
            self.values["Grill"] = False
        elif name == "Grill" and value:
            self.values["Bottom heat"] = False
        return value


class McpSafetyTests(unittest.TestCase):
    def setUp(self):
        self.original_oven = oven_mcp.oven
        self.fake_oven = FakeOven()
        oven_mcp.oven = self.fake_oven

    def tearDown(self):
        oven_mcp.oven = self.original_oven

    def test_boolean_parser_rejects_unrecognized_values(self):
        for value in (True, 1, " true ", "ON", "yes"):
            with self.subTest(value=value):
                self.assertIs(oven_mcp._as_bool(value), True)
        for value in (False, 0, " false ", "OFF", "no"):
            with self.subTest(value=value):
                self.assertIs(oven_mcp._as_bool(value), False)
        for value in ("maybe", "", 2, None):
            with self.subTest(value=value):
                with self.assertRaises(ValueError):
                    oven_mcp._as_bool(value)

    def test_element_change_requires_confirmation_during_real_cooking(self):
        result = asyncio.run(oven_mcp.set_elements(bottom=True))
        self.assertFalse(result["done"])
        self.assertFalse(self.fake_oven.values["Bottom heat"])

        result = asyncio.run(oven_mcp.set_elements(bottom=True, confirm=True))
        self.assertEqual(result["bottom heat"], True)

    def test_element_setup_is_allowed_when_oven_is_off(self):
        self.fake_oven.values["Oven"] = False
        result = asyncio.run(oven_mcp.set_elements(bottom=True))
        self.assertEqual(result["bottom heat"], True)

    def test_unknown_relay_state_requires_confirmation(self):
        self.fake_oven.values["Oven"] = None
        result = asyncio.run(oven_mcp.set_elements(bottom=True))
        self.assertFalse(result["done"])

    def test_non_output_entities_do_not_need_relay_state(self):
        self.fake_oven.values["Oven"] = None
        self.assertFalse(oven_mcp._real_output_change_requires_confirmation("Christmas snow", False))

    def test_generic_entity_change_requires_confirmation_during_real_cooking(self):
        result = asyncio.run(oven_mcp.set_entity("Bottom heat", "true"))
        self.assertFalse(result["done"])
        self.assertFalse(self.fake_oven.values["Bottom heat"])

    def test_invalid_boolean_entity_value_is_rejected_without_change(self):
        with self.assertRaises(ValueError):
            asyncio.run(oven_mcp.set_entity("Bottom heat", "maybe"))
        self.assertFalse(self.fake_oven.values["Bottom heat"])

    def test_relay_power_change_requires_confirmation_during_real_cooking(self):
        self.fake_oven.entities["bottom heat power"] = type(
            "NumberInfo", (), {"name": "Bottom heat power"}
        )()
        result = asyncio.run(oven_mcp.set_entity("Bottom heat power", "1000"))
        self.assertFalse(result["done"])
        self.assertEqual(self.fake_oven.values["Bottom heat power"], 1200)

    def test_stale_connection_stop_does_not_clear_current_connection(self):
        old_client = object()
        current_client = object()
        oven_instance = oven_mcp.Oven()
        oven_instance.client = current_client
        asyncio.run(oven_instance._on_stop(old_client, True))
        self.assertIs(oven_instance.client, current_client)

    def test_current_connection_stop_clears_connection(self):
        current_client = object()
        oven_instance = oven_mcp.Oven()
        oven_instance.client = current_client
        asyncio.run(oven_instance._on_stop(current_client, True))
        self.assertIsNone(oven_instance.client)


class SchemaTests(unittest.TestCase):
    """The tools must stay readable by Claude, Gemini and Mistral: plain types
    only, everything described, and hints on what changes the oven."""

    def setUp(self):
        self.tools = {t.name: t for t in asyncio.run(oven_mcp.mcp.list_tools())}

    def test_arguments_are_plain_types_with_a_description(self):
        for tool in self.tools.values():
            self.assertRegex(tool.name, r"^[a-z][a-z_]{0,39}$")
            self.assertTrue(tool.description)
            for name, arg in tool.inputSchema["properties"].items():
                with self.subTest(tool=tool.name, argument=name):
                    self.assertIn(arg.get("type"), ("string", "number", "integer", "boolean"))
                    self.assertTrue(arg.get("description"))
                    self.assertIsNotNone(arg.get("default", ""))

    def test_only_the_reading_tools_are_marked_read_only(self):
        read_only = {n for n, t in self.tools.items() if t.annotations.readOnlyHint}
        self.assertEqual(read_only, {"oven_status", "list_entities"})
        for name in ("start_oven", "set_elements", "set_entity"):
            self.assertTrue(self.tools[name].annotations.destructiveHint)

    def test_a_null_optional_argument_still_means_unchanged(self):
        original, oven_mcp.oven = oven_mcp.oven, FakeOven()
        try:
            asyncio.run(oven_mcp.mcp.call_tool("set_elements", {"bottom": None, "grill": None}))
            self.assertIs(oven_mcp.oven.values["Bottom heat"], False)
            with self.assertRaises(ValueError):
                asyncio.run(oven_mcp.set_elements(bottom=True, grill=True, confirm=True))
        finally:
            oven_mcp.oven = original


class NotifyTests(unittest.TestCase):
    def setUp(self):
        self.calls = []
        self.answer = {"ok": True, "pending": 1}

        async def fake_action(name, data, response=False):
            self.calls.append((name, data))
            return self.answer if response else None

        self.original = oven_mcp._action
        oven_mcp._action = fake_action

    def tearDown(self):
        oven_mcp._action = self.original

    def test_reminder_is_sent_in_seconds_with_spaces_collapsed(self):
        result = asyncio.run(oven_mcp.notify("  Turn the\nchicken  over ", in_minutes=20))
        self.assertEqual(self.calls, [("notify", {"message": "Turn the chicken over", "delay_s": 1200})])
        self.assertEqual(result["scheduled"], "Turn the chicken over")

    def test_reminder_with_picture_uploads_it_then_attaches_it(self):
        from PIL import Image
        frames = [Image.new("RGBA", (200, 100), (i * 40, 0, 0, 255)) for i in range(4)]
        buf = io.BytesIO()
        frames[0].save(buf, "GIF", save_all=True, append_images=frames[1:], duration=100, loop=0)
        uri = "data:image/gif;base64," + base64.b64encode(buf.getvalue()).decode()
        self.answer = {"ok": True, "pending": 1, "received": 0}
        result = asyncio.run(oven_mcp.notify("Turn the chicken over", in_minutes=5, image=uri))
        parts = [d for n, d in self.calls if n == "notify_image"]
        self.assertEqual(self.calls[-1], ("notify_pic", {"message": "Turn the chicken over", "delay_s": 300}))
        self.assertEqual([p["offset"] for p in parts], list(range(0, len(parts) * 3000, 3000)))
        sent = b"".join(base64.b64decode(p["b64"]) for p in parts)
        self.assertEqual(len(sent), parts[0]["w"] * parts[0]["h"] * 3 * parts[0]["frames"])
        self.assertEqual((parts[0]["w"], parts[0]["h"], parts[0]["frames"]), (112, 56, 4))
        self.assertEqual(result["image"], "112x56 px, 4 frame(s)")

    def test_local_files_are_refused_over_http(self):
        oven_mcp.ALLOW_FILES = False
        try:
            with self.assertRaises(ValueError):
                asyncio.run(oven_mcp.notify("Turn the chicken over", image=__file__))
        finally:
            oven_mcp.ALLOW_FILES = True
        self.assertEqual(self.calls, [])

    def test_reminder_refused_by_the_oven_is_reported(self):
        self.answer = {"ok": False, "pending": 4}
        with self.assertRaises(RuntimeError):
            asyncio.run(oven_mcp.notify("Turn the chicken over", in_minutes=5))

    def test_empty_or_out_of_range_reminders_are_refused(self):
        for message, minutes in (("   ", 0), ("x", -1), ("x", 1441), ("x", float("nan"))):
            with self.assertRaises(ValueError):
                asyncio.run(oven_mcp.notify(message, in_minutes=minutes))
        self.assertEqual(self.calls, [])

    def test_cancel_sends_the_cancel_action(self):
        asyncio.run(oven_mcp.cancel_notifications())
        self.assertEqual(self.calls, [("notify_cancel", {})])


if __name__ == "__main__":
    unittest.main()
