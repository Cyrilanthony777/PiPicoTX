/*
 * USB Joystick Integration for RP2350
 *
 * Wraps EdgeTX USB joystick code for use on RP2350
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * Based on EdgeTX - Copyright (C) EdgeTX
 *
 * License: GPLv2
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize USB joystick subsystem
bool usb_joystick_init(void);

// Update USB joystick state (call regularly with channel data)
// channels: array of channel values in EdgeTX format (-1024 to +1024)
// num_channels: number of channels (typically 16)
void usb_joystick_update(int16_t* channels, uint8_t num_channels);

// Check if USB is connected and joystick is active
bool usb_joystick_connected(void);

// Get statistics
uint32_t usb_joystick_get_report_count(void);

#ifdef __cplusplus
}
#endif
