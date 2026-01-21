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
    // Initialize ADC for analog inputs (sticks/gimbals)
    rp2350_adc_init();

    // Initialize GPIO for switches (if any)
    // Example: GPIO 2-5 as input switches with pullups
    for (uint8_t pin = 2; pin <= 5; pin++) {
        rp2350_gpio_init_input(pin, true);
    }
}

void inputs_read(int16_t* values, uint8_t num_channels) {
    if (!values) {
        return;
    }

    // Start ADC conversion
    rp2350_adc_start_conversion();
    rp2350_adc_wait_completion();

    // Read ADC values (0-4095 for 12-bit ADC)
    uint8_t num_adc = rp2350_adc_get_num_channels();
    for (uint8_t i = 0; i < num_channels && i < num_adc; i++) {
        values[i] = rp2350_adc_get_value(i);
    }

    // Read digital switches if needed
    // values[4] = rp2350_gpio_read(2) ? 4095 : 0;
    // values[5] = rp2350_gpio_read(3) ? 4095 : 0;
}

bool inputs_get_switch(uint8_t switch_id) {
    // Read GPIO switch state
    // Assuming switches on GPIO 2-5
    if (switch_id >= 2 && switch_id <= 5) {
        return rp2350_gpio_read(switch_id);
    }
    return false;
}
