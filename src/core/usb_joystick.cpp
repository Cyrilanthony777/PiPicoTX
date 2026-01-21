/*
 * USB Joystick Integration for RP2350
 *
 * Wraps EdgeTX USB joystick code and integrates with TinyUSB
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * Based on EdgeTX - Copyright (C) EdgeTX
 *
 * License: GPLv2
 */

#include "usb_joystick.h"
#include "../bridge/edgetx_bridge.h"
#include "../hal/rp2350_usb.h"
#include "tusb.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

// EdgeTX USB joystick data structure
struct usbReport_t {
    uint8_t* ptr;
    uint8_t size;
};

// EdgeTX USB joystick functions
extern int setupUSBJoystick();  // C++ linkage
extern struct usbReport_t usbReport();  // C++ linkage - returns struct

extern "C" {
    extern struct usbReport_t usbReportDesc();  // C linkage - returns struct
    extern uint8_t usbReportSize();  // C linkage
}

// Forward declarations of RP2350-specific functions
extern "C" {
    void rp2350_usb_set_hid_descriptor(const uint8_t* descriptor, uint16_t len);
    const uint8_t* rp2350_usb_get_hid_descriptor(uint16_t* len);
}

static bool joystick_initialized = false;
static uint32_t report_count = 0;

bool usb_joystick_init(void) {
    if (joystick_initialized) {
        return true;
    }

    // CRITICAL: Setup EdgeTX USB joystick BEFORE TinyUSB initialization
    // This allocates buffers and generates the HID descriptor
    // NOTE: Don't use printf here - USB CDC isn't initialized yet!
    // NOTE: This must be called BEFORE tusb_init() in main.cpp!
    int descriptor_changed = setupUSBJoystick();

    // Get the generated HID descriptor and register it with TinyUSB
    struct usbReport_t desc = usbReportDesc();
    if (desc.ptr && desc.size > 0) {
        rp2350_usb_set_hid_descriptor(desc.ptr, desc.size);
    } else {
        // ERROR - no descriptor generated
        return false;
    }

    // Mark as initialized
    // NOTE: We do NOT call tusb_init() here - that's done in main.cpp
    // after this function returns
    joystick_initialized = true;
    report_count = 0;

    return true;
}

void usb_joystick_update(int16_t* channels, uint8_t num_channels) {
    if (!joystick_initialized) {
        return;
    }

    // Note: rp2350_usb_task() is now called in main loop for better responsiveness

    // Only send reports if USB is connected
    if (!rp2350_usb_connected()) {
        return;
    }

    // Update global channelOutputs array that EdgeTX code reads from
    // (Already done in main.cpp, but ensure it's current)
    for (uint8_t i = 0; i < num_channels && i < MAX_OUTPUT_CHANNELS; i++) {
        channelOutputs[i] = channels[i];
    }

    // Get HID report from EdgeTX code
    struct usbReport_t report_data = usbReport();

    if (report_data.ptr && report_data.size > 0) {
        // Send HID report via TinyUSB
        // EdgeTX joystick doesn't use report IDs in its descriptor, pass 0
        // TinyUSB will send the report without a Report ID prefix
        if (rp2350_usb_hid_send_report(0, report_data.ptr, report_data.size)) {
            report_count++;
        }
    }
}

bool usb_joystick_connected(void) {
    return rp2350_usb_connected();
}

uint32_t usb_joystick_get_report_count(void) {
    return report_count;
}
