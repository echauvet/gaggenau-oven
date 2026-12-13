// First thing at power-up: silences the speaker and keeps the screen dark.
//
// Runs as a C++ global constructor, i.e. during ESP-IDF start-up, before
// app_main() and long before ESPHome sets up the I2S speaker (PROCESSOR
// priority) or the backlight (HARDWARE priority).
//  - I2S lines to the NS4168 amp (BCLK GPIO36, LRCLK GPIO35, DOUT GPIO37):
//    floating after reset, the amp amplifies whatever it picks up (hiss,
//    crackles). Driven low, it receives clean silence until the speaker
//    driver takes the pins over.
//  - Backlight GPIO45 (PWM): driven low until the first clean black frame is
//    on the panel (on_boot priority 370 in four.yaml); the display RAM holds
//    random pixels at power-up.
// Only the bootloader's ~0.3 s before this point can't be covered by
// firmware (would need a pull-down resistor on the board).
#pragma once
#include "driver/gpio.h"
#include "esp_rom_gpio.h"
#include "esp_mac.h"   // esp_read_mac(): captive portal access point name (four.yaml on_boot)

namespace early_boot {

static inline int quiet_pins() {
  static const gpio_num_t PINS[] = {GPIO_NUM_35, GPIO_NUM_36, GPIO_NUM_37, GPIO_NUM_45};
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
