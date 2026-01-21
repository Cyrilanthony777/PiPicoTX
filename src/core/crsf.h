/*
 * CRSF (Crossfire/ExpressLRS) Integration Header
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

// Initialize CRSF UART (420kbps)
bool crsf_init(void);

// Send channel data frame
void crsf_send_channels(int16_t* channels, uint8_t num_channels);

// Send bind command
void crsf_send_bind(void);

// Send ping to discover devices
void crsf_send_ping(void);

// Set model ID
void crsf_send_model_id(uint8_t model_id);

// Get frame counter
uint32_t crsf_get_frame_count(void);

// Print statistics
void crsf_print_stats(void);

#ifdef __cplusplus
}
#endif
