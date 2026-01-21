/*
 * Input Reading Module
 *
 * Reads ADC and GPIO inputs
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * License: GPLv2
 */

#include "inputs.h"
#include "../hal/rp2350_adc.h"
#include "../hal/rp2350_gpio.h"

void inputs_init(void) {
  // Initialize ADC for analog inputs
  rp2350_adc_init();

#if RP2350_BOARD_A
  // RP2350A / Pico 2 (30-pin):
  // - 4 ADC channels (0-3) for sticks
  // - 4 Digital GPIOs for aux channels (e.g. GPIO 2-5)
  for (uint8_t pin = 2; pin <= 5; pin++) {
    rp2350_gpio_init_input(pin, true);
  }
#elif RP2350_BOARD_B
  // RP2350B (80-pin):
  // - 7 ADC channels (0-6) for sticks/sliders
  // - 1 Digital GPIO for aux channel (e.g. GPIO 7)
  // - ADC 7 reserved for battery voltage
  rp2350_gpio_init_input(7, true);
#endif
}

void inputs_read(int16_t *values, uint8_t num_channels) {
  if (!values) {
    return;
  }

  // Start ADC conversion
  rp2350_adc_start_conversion();
  rp2350_adc_wait_completion();

  // Read ADC values (0-4095 for 12-bit ADC)
  uint8_t num_adc = rp2350_adc_get_num_channels();

  // Clear values first
  for (uint8_t i = 0; i < num_channels; i++)
    values[i] = 1500; // Center default

#if RP2350_BOARD_A
  // --- RP2350A MAPPING ---
  // Ch 1-4: ADC 0-3
  for (uint8_t i = 0; i < 4 && i < num_channels; i++) {
    values[i] = rp2350_adc_get_value(i);
  }

  // Ch 5-8: GPIO 2-5
  for (uint8_t i = 4; i < 8 && i < num_channels; i++) {
    // Map switch to 1000/2000
    // GPIO pin index = 2 + (i - 4) => 2, 3, 4, 5
    bool state = rp2350_gpio_read(2 + (i - 4));
    values[i] = state ? 2000 : 1000;
  }

#elif RP2350_BOARD_B
  // --- RP2350B MAPPING ---
  // Ch 1-7: ADC 0-6
  for (uint8_t i = 0; i < 7 && i < num_channels; i++) {
    values[i] = rp2350_adc_get_value(i);
  }

  // Ch 8: GPIO 7
  if (num_channels >= 8) {
    bool state = rp2350_gpio_read(7);
    values[7] = state ? 2000 : 1000;
  }

  // Monitor Battery Voltage (ADC 7) - reserved, not mapped to channel output
  // uint16_t vbat_adc = rp2350_adc_get_value(7);
#endif
}

bool inputs_get_switch(uint8_t switch_id) {
  // Read GPIO switch state
  // This helper depends on how switches are defined above
#if RP2350_BOARD_A
  if (switch_id >= 2 && switch_id <= 5) {
    return rp2350_gpio_read(switch_id);
  }
#elif RP2350_BOARD_B
  if (switch_id == 7) {
    return rp2350_gpio_read(switch_id);
  }
#endif
  return false;
}
