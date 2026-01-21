/*
 * Channel Processing Module
 *
 * Processes raw inputs into channel outputs
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * License: GPLv2
 */

#include "channels.h"
#include "inputs.h"
#include "../bridge/edgetx_bridge.h"
#include <stdio.h>

void channels_init(void) {
    // Initialize all channel outputs to center
    for (int i = 0; i < MAX_OUTPUT_CHANNELS; i++) {
        channelOutputs[i] = 0;  // Center is 0 in EdgeTX coordinates
    }
}

void channels_process(void) {
    // Read raw inputs
    int16_t raw_inputs[MAX_INPUTS];
    inputs_read(raw_inputs, MAX_INPUTS);

    // For now, simple direct mapping (no mixing)
    // Convert from 0-4095 ADC to -1024 to +1024 range
    for (int i = 0; i < min(MAX_INPUTS, MAX_OUTPUT_CHANNELS); i++) {
        // Center at 2048, scale to ±1024
        int32_t centered = raw_inputs[i] - 2048;
        centered = (centered * 1024) / 2048;

        // Apply expo (30% for demo)
        int16_t expo_value = expo((int)centered, 30);

        // Clamp to valid range
        channelOutputs[i] = limit((int16_t)-1024, (int16_t)expo_value, (int16_t)1024);
    }
}

void channels_get_ppm_values(uint16_t* ppm_values, uint8_t num_channels) {
    if (!ppm_values) {
        return;
    }

    // Convert EdgeTX format (-1024 to +1024) to PPM (1000-2000µs)
    for (uint8_t i = 0; i < min((uint8_t)num_channels, (uint8_t)MAX_OUTPUT_CHANNELS); i++) {
        // Map -1024..+1024 to 1000..2000µs
        int32_t ppm = 1500 + (channelOutputs[i] * 500) / 1024;
        ppm_values[i] = (uint16_t)limit(1000, (int)ppm, 2000);
    }
}

void channels_get_sbus_packet(uint8_t* packet) {
    // SBUS packet generation is handled by EdgeTX sbus.cpp
    // This is a placeholder - actual implementation uses setupPulsesSbus
    (void)packet;
}

void channels_print_debug(void) {
    printf("Channels: ");
    for (int i = 0; i < 4; i++) {
        printf("CH%d:%d ", i+1, channelOutputs[i]);
    }
    printf("\n");
}
