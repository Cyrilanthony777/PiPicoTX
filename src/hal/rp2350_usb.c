/*
 * RP2350 USB Driver Implementation
 *
 * Integrates TinyUSB with EdgeTX USB joystick code
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * Based on EdgeTX - Copyright (C) EdgeTX
 *
 * License: GPLv2
 */

#include "rp2350_usb.h"
#include "tusb.h"
#include <stdio.h>
#include <string.h>

// USB connection state
static bool usb_initialized = false;
static bool usb_mounted = false;

#if CFG_TUD_HID
// Default minimal HID report descriptor (used until EdgeTX sets up the real one)
// This is a minimal 8-axis gamepad descriptor to prevent NULL pointer during enumeration
static const uint8_t default_hid_descriptor[] = {
    0x05, 0x01,        // USAGE_PAGE (Generic Desktop)
    0x09, 0x05,        // USAGE (Game Pad)
    0xa1, 0x01,        // COLLECTION (Application)
    0x09, 0x01,        //   USAGE (Pointer)
    0xa1, 0x00,        //   COLLECTION (Physical)
    0x05, 0x01,        //     USAGE_PAGE (Generic Desktop)
    0x09, 0x30,        //     USAGE (X)
    0x09, 0x31,        //     USAGE (Y)
    0x09, 0x32,        //     USAGE (Z)
    0x09, 0x33,        //     USAGE (Rx)
    0x09, 0x34,        //     USAGE (Ry)
    0x09, 0x35,        //     USAGE (Rz)
    0x09, 0x36,        //     USAGE (Slider)
    0x09, 0x37,        //     USAGE (Dial)
    0x14,              //     LOGICAL_MINIMUM (0)
    0x26, 0x00, 0x08,  //     LOGICAL_MAXIMUM (2048)
    0x75, 0x10,        //     REPORT_SIZE (16)
    0x95, 0x08,        //     REPORT_COUNT (8)
    0x81, 0x02,        //     INPUT (Data,Var,Abs)
    0xc0,              //   END_COLLECTION
    0xc0               // END_COLLECTION
};

// HID report descriptor storage (starts with default, replaced by EdgeTX)
static const uint8_t* hid_report_descriptor = default_hid_descriptor;
static uint16_t hid_report_descriptor_len = sizeof(default_hid_descriptor);
#endif // CFG_TUD_HID

bool rp2350_usb_init(void) {
    if (usb_initialized) {
        return true;
    }

    // Note: tusb_init() is called directly in main.cpp after
    // all descriptors are set up. We don't call it here.
    // This function just marks the USB subsystem as initialized.

    usb_initialized = true;

    return true;
}

void rp2350_usb_task(void) {
    // Always process TinyUSB events, regardless of initialization flag
    // stdio_init_all() already initialized TinyUSB
    tud_task();
}

bool rp2350_usb_connected(void) {
    return usb_mounted && tud_mounted();
}

#if CFG_TUD_HID
bool rp2350_usb_hid_send_report(uint8_t report_id, const void* report, uint16_t len) {
    if (!rp2350_usb_connected()) {
        return false;
    }

    // Check if HID interface is ready
    if (!tud_hid_ready()) {
        return false;
    }

    // Send report via TinyUSB
    return tud_hid_report(report_id, report, len);
}

const uint8_t* rp2350_usb_get_hid_descriptor(uint16_t* len) {
    if (len) {
        *len = hid_report_descriptor_len;
    }
    return hid_report_descriptor;
}

void rp2350_usb_set_hid_descriptor(const uint8_t* descriptor, uint16_t len) {
    if (descriptor && len > 0) {
        hid_report_descriptor = descriptor;
        hid_report_descriptor_len = len;
        // NOTE: Don't use printf here - USB CDC isn't initialized yet!
    }
    // Silently fail if invalid - will use default descriptor
}
#endif // CFG_TUD_HID

// CDC functions
bool rp2350_usb_cdc_connected(void) {
    return tud_cdc_connected();
}

uint32_t rp2350_usb_cdc_available(void) {
    return tud_cdc_available();
}

uint32_t rp2350_usb_cdc_read(void* buffer, uint32_t bufsize) {
    return tud_cdc_read(buffer, bufsize);
}

uint32_t rp2350_usb_cdc_write(const void* buffer, uint32_t bufsize) {
    return tud_cdc_write(buffer, bufsize);
}

void rp2350_usb_cdc_flush(void) {
    tud_cdc_write_flush();
}

//--------------------------------------------------------------------+
// TinyUSB Callbacks
//--------------------------------------------------------------------+

// Invoked when device is mounted
void tud_mount_cb(void) {
    usb_mounted = true;
    // Can't use printf here - CDC may not be ready yet
}

// Invoked when device is unmounted
void tud_umount_cb(void) {
    usb_mounted = false;
}

// Invoked when usb bus is suspended
void tud_suspend_cb(bool remote_wakeup_en) {
    (void) remote_wakeup_en;
    printf("USB suspended\n");
}

// Invoked when usb bus is resumed
void tud_resume_cb(void) {
    printf("USB resumed\n");
}

#if CFG_TUD_HID
//--------------------------------------------------------------------+
// HID Callbacks
//--------------------------------------------------------------------+

// Invoked when received GET_REPORT control request
// Application must fill buffer report's content and return its length.
// Return zero will cause the stack to STALL request
uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id,
                                hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) {
    // TODO: Implement if needed for SET_REPORT
    (void) instance;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) reqlen;

    return 0;
}

// Invoked when received SET_REPORT control request or
// received data on OUT endpoint ( Report ID = 0, Type = 0 )
void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                            hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize) {
    // TODO: Implement if needed
    (void) instance;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) bufsize;
}
#endif // CFG_TUD_HID

//--------------------------------------------------------------------+
// CDC Callbacks
//--------------------------------------------------------------------+

// Invoked when CDC line state changes (DTR/RTS)
void tud_cdc_line_state_cb(uint8_t itf, bool dtr, bool rts) {
    (void) itf;
    (void) dtr;
    (void) rts;

    // Can use this to detect terminal connection
    if (dtr && rts) {
        printf("CDC terminal connected\n");
    }
}

// Invoked when CDC line coding is changed via SET_LINE_CODING
void tud_cdc_line_coding_cb(uint8_t itf, cdc_line_coding_t const* p_line_coding) {
    (void) itf;
    (void) p_line_coding;
}

// Invoked when received new data
void tud_cdc_rx_cb(uint8_t itf) {
    (void) itf;
    // Data available in CDC RX buffer, can be read via tud_cdc_read()
}
