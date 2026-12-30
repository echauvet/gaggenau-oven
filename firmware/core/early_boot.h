// First thing at power-up: silences the speaker and keeps the screen dark.
//
// Runs as a C++ global constructor, i.e. during ESP-IDF start-up, before
// app_main() and long before ESPHome sets up the I2S speaker (PROCESSOR
// priority) or the backlight (HARDWARE priority).
//  - Active-high relay inputs GPIO11 and GPIO21: driven low before ESPHome
//    configures the GPIO outputs, so they remain inactive after firmware starts.
//  - I2S lines to the NS4168 amp (BCLK GPIO36, LRCLK GPIO35, DOUT GPIO37):
//    floating after reset, the amp amplifies whatever it picks up (hiss,
//    crackles). Driven low, it receives clean silence until the speaker
//    driver takes the pins over.
//  - Backlight GPIO45 (PWM): driven low until the first clean black frame is
//    on the panel (on_boot priority 370 in four.yaml); the display RAM holds
//    random pixels at power-up.
// Firmware cannot control the pins during reset or the bootloader before this
// constructor runs; hardware pull-downs are needed to guarantee the safe level
// during that interval.
#pragma once
#include "driver/gpio.h"
#include "esp_rom_gpio.h"
#include "esp_mac.h"   // for four.yaml (captive portal AP name), unrelated to this file

namespace early_boot {

static inline int quiet_pins() {
  static const gpio_num_t PINS[] = {GPIO_NUM_11, GPIO_NUM_21, GPIO_NUM_35, GPIO_NUM_36, GPIO_NUM_37, GPIO_NUM_45};
  for (gpio_num_t p : PINS) {
    esp_rom_gpio_pad_select_gpio(p);   // plain GPIO function on the pad
    gpio_set_level(p, 0);   // level latched first: no glitch when the output turns on
    gpio_set_direction(p, GPIO_MODE_OUTPUT);
    gpio_set_level(p, 0);
  }
  return 0;
}

// Global constructor: evaluated during start-up, before app_main() (the
// value itself is never read)
static const int done_ = quiet_pins();

}  // namespace early_boot

// Build time only: ESPHome generates one setup() of ~28,000 lines, compiled on
// a single core. Instruction scheduling took a third of it, for code that runs
// once at boot: switched off for setup() alone (main.cpp: 28 -> 19 s)
void setup() __attribute__((optimize("no-schedule-insns", "no-schedule-insns2")));
