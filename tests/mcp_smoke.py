"""Read-only check of the MCP server (mcp/oven_mcp.py) against the real oven.

Calls the tools that change nothing (oven_status, list_entities) and checks
their answers: no NaN (invalid JSON for MCP clients), expected keys, the
"Display language" select with every language of the firmware.

    OVEN_HOST=four-g.local python tests/mcp_smoke.py

Run with a Python that has mcp/requirements.txt installed. Exit code 0 = OK.
"""
import asyncio
import json
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "mcp"))
import oven_mcp  # noqa: E402

LANGUAGES = 9   # firmware/core/i18n.h, LANG_COUNT


def has_nan(v) -> bool:
    if isinstance(v, float):
        return not math.isfinite(v)
    if isinstance(v, dict):
        return any(has_nan(x) for x in v.values())
    if isinstance(v, list):
        return any(has_nan(x) for x in v)
    return False


async def main() -> int:
    fails = 0

    def check(ok: bool, what: str) -> None:
        nonlocal fails
        print(("PASS " if ok else "FAIL ") + what)
        fails += not ok

    st = await oven_mcp.oven_status()
    check(all(k in st for k in ("State", "Temperature", "Setpoint", "probes")), "oven_status: main keys")
    check(not has_nan(st), "oven_status: no NaN")
    json.dumps(st, allow_nan=False)   # raises on NaN / inf
    ents = (await oven_mcp.list_entities())["entities"]
    check(len(ents) > 50, f"list_entities: {len(ents)} entities")
    check(not has_nan(ents), "list_entities: no NaN")
    lang = next((e for e in ents if e["name"] == "Display language"), None)
    check(lang is not None and len(lang.get("options", [])) == LANGUAGES,
          f"Display language: {LANGUAGES} options")
    print("state:", st["State"], "| temperature:", st["Temperature"], "| probes:", len(st["probes"]))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(asyncio.run(main()))
