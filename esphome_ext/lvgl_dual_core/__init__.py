"""LVGL drawing on both ESP32-S3 cores.

ESPHome builds LVGL without an OS layer and with ONE software draw unit:
every pixel is computed by the ESPHome loop task, on core 1, while core 0
only runs Wi-Fi / Bluetooth (a few %). With LV_USE_OS = FreeRTOS and
LV_DRAW_SW_DRAW_UNIT_CNT = 2, LVGL starts two "swdraw" tasks (not pinned:
FreeRTOS runs them on whichever core is free) and splits each frame's
drawing tasks between them; the loop task waits meanwhile (idle).

ESPHome hard-codes LV_DRAW_SW_DRAW_UNIT_CNT = 1 in the lv_conf.h it writes
(a -D build flag would be overridden by it), so this component wraps the
LVGL component's add_define() when it is imported, i.e. before code
generation: the value 1 becomes 2, and LV_USE_OS is added next to it.

Cost: 2 draw task stacks (LV_DRAW_THREAD_STACK_SIZE, 8 kB each) in internal
RAM. To go back to one core: remove "lvgl_dual_core:" from four.yaml.
"""
import esphome.config_validation as cv
from esphome.components.lvgl import defines as lv_defines

DEPENDENCIES = ["lvgl"]
CODEOWNERS = []

DRAW_UNITS = "2"

_add_define = lv_defines.add_define


def _add_define_dual(macro: str, value="1"):
    if macro == "LV_DRAW_SW_DRAW_UNIT_CNT":
        value = DRAW_UNITS
        _add_define("LV_USE_OS", "LV_OS_FREERTOS")
    return _add_define(macro, value)


lv_defines.add_define = _add_define_dual

CONFIG_SCHEMA = cv.Schema({})


async def to_code(config):
    pass
