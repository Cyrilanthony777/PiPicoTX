/*
 * RP2350 RC Transmitter - EdgeTX Stub Implementations
 *
 * This file implements the global variables and minimal functions
 * required by EdgeTX code.
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * Based on EdgeTX - Copyright (C) EdgeTX
 *
 * License: GPLv2
 */

#include "edgetx_bridge.h"
#include "hal_interfaces/module_driver.h"

// Global data structures
ModelData g_model = {
    .header = {
        .name = "Model 1",
        .modelId = {1, 0}
    },
    .moduleData = {
        {
            .channelsStart = 0,
            .channelsCount = 8,
            .protocol = PROTOCOL_CHANNELS_PPM,
            .subType = PPM_PROTO_TLM_NONE,
            .ppm_delay = 0,
            .ppm_pulsePol = 0,
            .ppm_frameLength = 0,
            .sbus_pulsePol = 0,
            .sbus_frameRate = 0
        },
        {0} // Internal module (not used)
    },
    .extendedLimits = false,
    .trainerData = {
        .channelsStart = 0,
        .channelsCount = 8
    },
    .usbJoystickExtMode = {
        .mode = 0,           // Classic mode (0 = classic, 1 = advanced)
        .ifMode = 0,         // Joystick
        .circularCut = 0,    // No circular cutout
        .channels = {},
        .buttons = {}
    },
    .usbJoystickIfMode = 0,      // USBJOYS_JOYSTICK (0=Joystick, 1=Gamepad, 2=MultiAxis)
    .usbJoystickCircularCut = 0, // No circular cutout
    .usbJoystickCh = {}          // Will be initialized by init function
};

RadioData g_eeGeneral = {
    .currModel = 0,
    .vBatMin = 90,    // 9.0V minimum battery
    .vBatMax = 120    // 12.0V maximum battery
};

// Global timing and battery variables
uint8_t g_vbat100mV = 110;  // Default to 11.0V
uint32_t g_tmr10ms = 0;     // 10ms timer counter

// Channel data arrays
int16_t channelOutputs[MAX_OUTPUT_CHANNELS] = {0};
int16_t ex_chans[MAX_OUTPUT_CHANNELS] = {0};
int16_t anas[MAX_INPUTS] = {0};
int16_t calibratedAnalogs[MAX_ANALOG_INPUTS] = {0};

// Flight mode
uint8_t mixerCurrentFlightMode = 0;

// CRSF module status
CrossfireModuleStatus crossfireModuleStatus[NUM_MODULES] = {};
ModuleState moduleState[NUM_MODULES] = {};

// Expo function from EdgeTX (simplified version)
int expo(int x, int k) {
    if (k == 0) {
        return x;
    }

    // Simplified expo calculation
    // Full implementation would use lookup tables
    int32_t result = x;
    if (k > 0) {
        // Positive expo - more sensitive at center
        result = (x * x * k) / (RESX * 100) + (x * (100 - k)) / 100;
    } else {
        // Negative expo - less sensitive at center
        k = -k;
        result = RESX - ((RESX - x) * (RESX - x) * k) / (RESX * 100) - ((RESX - x) * (100 - k)) / 100;
    }

    return (int)result;
}

// Initialize USB joystick configuration with default classic mode settings
// This sets up a standard 8-axis + 24-button joystick configuration
void init_usb_joystick_config(void) {
    // Classic mode uses a fixed configuration:
    // - 8 analog axes (channels 1-8)
    // - 24 digital buttons (channels 9-32)
    // This matches the HID_JOYSTICK_ReportDesc in usb_joystick.cpp

    // In classic mode, usbJoystickCh[] is not used by setupUSBJoystick()
    // The classic descriptor is hardcoded in HID_JOYSTICK_ReportDesc[]
    // So we just need to ensure the mode is set to classic (0)

    g_model.usbJoystickExtMode.mode = 0;  // Classic mode
    g_model.usbJoystickIfMode = 0;        // USBJOYS_JOYSTICK
    g_model.usbJoystickCircularCut = 0;   // No circular cutout

    // Zero-initialize all channel configs (they're not used in classic mode)
    memset(g_model.usbJoystickCh, 0, sizeof(g_model.usbJoystickCh));
}
