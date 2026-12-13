// Diagnostic instrumentation: ONE switch for all of it.
//
// The switch is the "instrumentation" line of the packages: section at the
// top of four.yaml. With it, instrumentation.yaml adds the test API actions,
// the LVGL profiler, the "Simulate power loss" button AND the build flag
// -DFW_INSTRUMENTED=1. Comment that line out and everything below
// disappears from the firmware:
//  - API actions diag_stats / diag_ui (measurements and screen control for
//    validate.py) and the "test running" pill (diag_pill.h);
//  - LVGL profile (lv_prof_hooks.h) and drawing time per object (sysinfo.h);
//  - CPU per task: FreeRTOS counters, LVGL refresh timing, redrawn areas
//    (task_stats in sysinfo.h) and its table on the Info page (hidden, the
//    widgets below move up);
//  - capture of one device's BLE advertisements (diag_ui "adv", ble_scan.h);
//  - Home Assistant diagnostic button "Simulate power loss" (resume.h test);
//  - the "contains instrumentation" notice of the OTA confirmation screen
//    (ota_view.h, read back from the firmware being installed).
// Kept either way (features, not diagnostics): the on-screen CPU / RAM
// monitor (Info switch, perf_overlay.h) and the CPU / RAM lines of Info.
#pragma once

#ifndef FW_INSTRUMENTED
#define FW_INSTRUMENTED 0
#endif
