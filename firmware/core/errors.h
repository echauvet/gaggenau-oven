// Log of the last 10 errors / warnings (Settings > Info page of four.yaml).
// Fed by logger.on_message; callable from any task.
#pragma once
#include "i18n.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "esp_attr.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define ERRORS_MAX 10
#define ERRORS_LEN 96

EXT_RAM_BSS_ATTR static char errors_buf[ERRORS_MAX][ERRORS_LEN];   // in PSRAM
static int errors_n = 0, errors_head = 0;
static portMUX_TYPE errors_mux = portMUX_INITIALIZER_UNLOCKED;

// stamp: "14:32:05" or "+125s"; level: 1 = error, 2 = warning (ESPHome levels)
static inline void errors_add(const char *stamp, uint8_t level, const char *tag, const char *msg) {
  if (msg == nullptr) return;
  // Informational or repetitive messages, not useful here: slow-component
  // notices, and the cooking-resume reports (four.yaml logs them as warnings
  // under the "resume" tag so that they stand out; keep both in step)
  if (strstr(msg, "took a long time") != nullptr) return;
  if (tag != nullptr && strcmp(tag, "resume") == 0) return;

  // Cleanup: ANSI colors (ESC[...m) and "[W][tag:123]: " prefix
  char clean[ERRORS_LEN];
  size_t j = 0;
  for (const char *p = msg; *p != 0 && j < sizeof(clean) - 1; p++) {
    if (*p == '\033') {
      while (*p != 0 && *p != 'm') p++;
      if (*p == 0) break;
      continue;
    }
    if (*p == '\n' || *p == '\r') continue;
    clean[j++] = *p;
  }
  clean[j] = 0;
  const char *body = strstr(clean, "]: ");
  body = body ? body + 3 : clean;

  char line[ERRORS_LEN];
  // Line deliberately truncated to ERRORS_LEN characters
  snprintf(line, sizeof(line), "%.12s %s %.16s: %.60s", stamp, tr(level <= 1 ? S_ERR_TAG_ERROR : S_ERR_TAG_WARN), tag ? tag : "?", body);

  taskENTER_CRITICAL(&errors_mux);
  memcpy(errors_buf[errors_head], line, sizeof(line));
  errors_head = (errors_head + 1) % ERRORS_MAX;
  if (errors_n < ERRORS_MAX) errors_n++;
  taskEXIT_CRITICAL(&errors_mux);
}

// Multi-line text, most recent first (n > 0)
static inline void errors_text(char *out, size_t n) {
  EXT_RAM_BSS_ATTR static char copy[ERRORS_MAX][ERRORS_LEN];   // in PSRAM; loop task only
  int cnt, head;
  taskENTER_CRITICAL(&errors_mux);
  cnt = errors_n;
  head = errors_head;
  memcpy(copy, errors_buf, sizeof(copy));
  taskEXIT_CRITICAL(&errors_mux);
  if (cnt == 0) {
    snprintf(out, n, "%s", tr(S_INFO_NO_ERRORS));
    return;
  }
  size_t len = 0;   // characters written so far (stops once out is full)
  out[0] = 0;
  for (int k = 0; k < cnt && len < n - 1; k++) {
    int i = (head - 1 - k + ERRORS_MAX) % ERRORS_MAX;
    int w = snprintf(out + len, n - len, "%s%s", k ? "\n" : "", copy[i]);
    if (w < 0) break;
    len += (size_t) w;
  }
}
