/*
 * RP2350 USB Driver Integration Header
 *
 * Bridges EdgeTX USB joystick code with TinyUSB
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

// Initialize USB subsystem (TinyUSB)
bool rp2350_usb_init(void);

// USB task - must be called regularly from main loop
void rp2350_usb_task(void);

// Check if USB is connected
bool rp2350_usb_connected(void);

// Send HID report (called by EdgeTX usb_joystick code)
bool rp2350_usb_hid_send_report(uint8_t report_id, const void* report, uint16_t len);

// Get HID report descriptor (called by TinyUSB)
const uint8_t* rp2350_usb_get_hid_descriptor(uint16_t* len);

// CDC serial functions
bool rp2350_usb_cdc_connected(void);
uint32_t rp2350_usb_cdc_available(void);
uint32_t rp2350_usb_cdc_read(void* buffer, uint32_t bufsize);
uint32_t rp2350_usb_cdc_write(const void* buffer, uint32_t bufsize);
void rp2350_usb_cdc_flush(void);

#ifdef __cplusplus
}
#endif
