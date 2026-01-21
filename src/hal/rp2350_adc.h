/*
 * RP2350 ADC Driver Header
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * License: GPLv2
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize ADC hardware
bool rp2350_adc_init(void);

// Start ADC conversion for all channels
bool rp2350_adc_start_conversion(void);

// Wait for conversion to complete (blocking on RP2350)
void rp2350_adc_wait_completion(void);

// Get ADC value for a specific channel (0-4095)
uint16_t rp2350_adc_get_value(uint8_t channel);

// Get number of available ADC channels
uint8_t rp2350_adc_get_num_channels(void);

#ifdef __cplusplus
}
#endif
