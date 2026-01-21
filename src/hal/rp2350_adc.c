/*
 * RP2350 ADC Driver for RC Transmitter
 *
 * Implements analog input reading for gimbals/sticks
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * License: GPLv2
 */

#include "rp2350_adc.h"
#include "hardware/adc.h"
#include "hardware/gpio.h"

#define NUM_ADC_CHANNELS 4  // RP2350 has 4 ADC inputs (GPIO 26-29)

static uint16_t adc_values[NUM_ADC_CHANNELS];
static bool adc_initialized = false;

bool rp2350_adc_init(void) {
    if (adc_initialized) {
        return true;
    }

    adc_init();

    // Initialize ADC GPIO pins (26-29 are ADC0-3)
    for (int i = 0; i < NUM_ADC_CHANNELS; i++) {
        adc_gpio_init(26 + i);
    }

    adc_initialized = true;
    return true;
}

bool rp2350_adc_start_conversion(void) {
    if (!adc_initialized) {
        return false;
    }

    // Read all ADC channels
    for (int i = 0; i < NUM_ADC_CHANNELS; i++) {
        adc_select_input(i);
        adc_values[i] = adc_read();  // 12-bit: 0-4095
    }

    return true;
}

void rp2350_adc_wait_completion(void) {
    // ADC reads are blocking on RP2350, nothing to wait for
}

uint16_t rp2350_adc_get_value(uint8_t channel) {
    if (channel >= NUM_ADC_CHANNELS) {
        return 0;
    }
    return adc_values[channel];
}

uint8_t rp2350_adc_get_num_channels(void) {
    return NUM_ADC_CHANNELS;
}
