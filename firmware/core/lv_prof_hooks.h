// LVGL profiler hooks (diagnostic instrumentation, instrumentation.yaml).
// Included by LVGL itself (LV_PROFILER_INCLUDE build flag): LVGL's
// LV_PROFILER_*_BEGIN / END points (refresh, layout, drawing dispatch) call
// these two functions, implemented in sysinfo.h (lvprof namespace). Only
// the ESPHome loop task is timed: the "swdraw" draw tasks are ignored.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif
void lvprof_begin(const char *tag);
void lvprof_end(const char *tag);
#ifdef __cplusplus
}
#endif

#define LV_PROFILER_BEGIN lvprof_begin(__func__)
#define LV_PROFILER_END lvprof_end(__func__)
#define LV_PROFILER_BEGIN_TAG(tag) lvprof_begin(tag)
#define LV_PROFILER_END_TAG(tag) lvprof_end(tag)
