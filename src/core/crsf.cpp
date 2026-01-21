/*
 * CRSF (Crossfire/ExpressLRS) Integration
 *
 * Implements CRSF protocol using EdgeTX code
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * Based on EdgeTX - Copyright (C) EdgeTX
 *
 * License: GPLv2
 */

#include "crsf.h"
#include "../bridge/edgetx_bridge.h"
#include "../hal/rp2350_uart.h"
#include <stdio.h>

// EdgeTX CRSF functions (from crossfire.cpp) - C++ linkage
extern uint8_t createCrossfireChannelsFrame(uint8_t moduleIdx,
                                            uint8_t* frame,
                                            int16_t* pulses);
extern uint8_t createCrossfireBindFrame(uint8_t moduleIdx, uint8_t* frame);
extern uint8_t createCrossfirePingFrame(uint8_t moduleIdx, uint8_t* frame);
extern uint8_t createCrossfireModelIDFrame(uint8_t moduleIdx, uint8_t* frame);

#define CRSF_BAUDRATE 420000

static bool crsf_initialized = false;
static uint32_t frame_counter = 0;

bool crsf_init(void) {
    if (crsf_initialized) {
        return true;
    }

    // Initialize UART for CRSF (420kbps, 8N1, non-inverted)
    if (!rp2350_uart_init(CRSF_BAUDRATE)) {
        return false;
    }

    crsf_initialized = true;
    frame_counter = 0;

    printf("CRSF initialized: 420kbps, 8N1\n");
    return true;
}

void crsf_send_channels(int16_t* channels, uint8_t num_channels) {
    if (!crsf_initialized) {
        return;
    }

    uint8_t frame[64];

    // Create CRSF channels frame using EdgeTX code
    // EdgeTX expects channels in -1024 to +1024 format (our channelOutputs format)
    uint8_t frame_len = createCrossfireChannelsFrame(0, frame, channels);

    // Send via UART
    rp2350_uart_send_buffer(frame, frame_len);

    frame_counter++;
}

void crsf_send_bind(void) {
    if (!crsf_initialized) {
        return;
    }

    uint8_t frame[16];
    uint8_t frame_len = createCrossfireBindFrame(0, frame);

    rp2350_uart_send_buffer(frame, frame_len);

    printf("CRSF: Bind frame sent\n");
}

void crsf_send_ping(void) {
    if (!crsf_initialized) {
        return;
    }

    uint8_t frame[16];
    uint8_t frame_len = createCrossfirePingFrame(0, frame);

    rp2350_uart_send_buffer(frame, frame_len);
}

void crsf_send_model_id(uint8_t model_id) {
    if (!crsf_initialized) {
        return;
    }

    // Set model ID in global structure
    g_model.header.modelId[0] = model_id;

    uint8_t frame[16];
    uint8_t frame_len = createCrossfireModelIDFrame(0, frame);

    rp2350_uart_send_buffer(frame, frame_len);

    printf("CRSF: Model ID set to %d\n", model_id);
}

uint32_t crsf_get_frame_count(void) {
    return frame_counter;
}

void crsf_print_stats(void) {
    printf("CRSF Stats: %lu frames sent\n", (unsigned long)frame_counter);
}
