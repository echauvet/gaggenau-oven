// Diagnostic instrumentation: ONE switch for all of it.
//
// The switch is the "instrumentation" line of the packages: section at the
// top of four.yaml. With it, instrumentation.yaml adds the Home Assistant
// diagnostic entities AND the build flag -DFW_INSTRUMENTED=1. Comment that
// line out and everything below disappears from the firmware:
//  - HA sensors "Free internal RAM", "Largest internal RAM block",
//    "Free PSRAM" and "CPU per task" (instrumentation.yaml);
//  - CPU per task: FreeRTOS counters, LVGL refresh timing, redrawn areas
//    (task_stats in sysinfo.h) and its table on the Info page (hidden, the
//    widgets below move up);
//  - the "contains instrumentation" notice of the OTA confirmation screen
//    (ota_view.h, read back from the firmware being installed).
// Kept either way (features, not diagnostics): the on-screen CPU / RAM
// monitor (Info switch, perf_overlay.h) and the CPU / RAM lines of Info.
#pragma once

#ifndef FW_INSTRUMENTED
#define FW_INSTRUMENTED 0
#endif
