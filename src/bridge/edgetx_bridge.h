/*
 * RP2350 RC Transmitter - EdgeTX Bridge Layer
 *
 * This file provides minimal stubs and definitions to allow EdgeTX
 * code to compile and run on RP2350 without the full EdgeTX infrastructure.
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * Based on EdgeTX - Copyright (C) EdgeTX
 *
 * License: GPLv2
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// Forward declarations to avoid circular dependencies
#define SIMU 1  // Tell EdgeTX we're in simulation mode to skip STM32 specifics

// Basic constants from EdgeTX
#define MAX_OUTPUT_CHANNELS 8
#define MAX_MIXERS 32
#define MAX_EXPOS 16
#define MAX_INPUTS 8
#define MAX_ANALOG_INPUTS 8
#define MAX_TRIMS 8
#define MAX_CURVES 8
#define MAX_CURVE_POINTS 128

#define RESXu 1024
#define RESX 1024
#define RESXul 1024UL
#define PPM_CENTER 1500
#define PPM_CH_CENTER(x) PPM_CENTER
#define LIMIT_EXT_PERCENT 125

// Flight modes (simplified)
#define MAX_FLIGHT_MODES 1
extern uint8_t mixerCurrentFlightMode;

// Telemetry stubs
#define FRSKY_SPORT_BAUDRATE 57600
#define PPM_MSB_BAUDRATE 100000
#define TELEMETRY_STREAMING() false

// CRSF definitions
#define UART_SYNC 0xC8
#define COMMAND_ID 0x32
#define PING_DEVICES_ID 0x28
#define CHANNELS_ID 0x16
#define SUBCOMMAND_CRSF 0x10
#define SUBCOMMAND_CRSF_BIND 0x01
#define COMMAND_MODEL_SELECT_ID 0x05

#define MODULE_ADDRESS 0xEE
#define RECEIVER_ADDRESS 0xEC
#define RADIO_ADDRESS 0xEA
#define BROADCAST_ADDRESS 0x00

typedef uint32_t tmr10ms_t;
#define NUM_MODULES 2

// Module mode definitions
#define MODULE_MODE_NORMAL 0
#define MODULE_MODE_BIND 1

// CRSF frame and telemetry constants
#define CRSF_FRAME_MODELID 0
#define CRSF_FRAME_MODELID_SENT 1
#define TELEMETRY_RX_PACKET_SIZE 128
#define CROSSFIRE_PERIOD(x) 4000  // 4ms period for CRSF
#define CROSSFIRE_CHANNELS_COUNT 16
#define ARMING_MODE_SWITCH 1

// Switch source type
typedef int16_t swsrc_t;
#define SWSRC_NONE 0

// Switch evaluation stub
inline bool getSwitch(swsrc_t sw, uint8_t flags) {
    return false;  // Stub - always return false
}

// Module/protocol definitions (enum is in hal_interfaces/module_driver.h)

// PPM/SBUS protocol subtypes
#define PPM_PROTO_TLM_NONE 0
#define PPM_PROTO_TLM_MLINK 1
#define PPM_PROTO_TLM_SPORT 2

#define SBUS_PROTO_TLM_NONE 0
#define SBUS_PROTO_TLM_SPORT 1

// Pulse types
typedef uint16_t pulse_duration_t;
typedef uint16_t trainer_pulse_duration_t;

// Channel data - shared between mixer and protocol code
extern int16_t channelOutputs[MAX_OUTPUT_CHANNELS];
extern int16_t ex_chans[MAX_OUTPUT_CHANNELS];
extern int16_t anas[MAX_INPUTS];
extern int16_t calibratedAnalogs[MAX_ANALOG_INPUTS];

// Data structures (simplified from EdgeTX)
struct ModelHeader {
    char name[16];
    uint8_t modelId[2];
};

struct ModuleData {
    uint8_t channelsStart;
    int8_t channelsCount;
    uint8_t protocol;
    uint8_t subType;
    int8_t ppm_delay;
    uint8_t ppm_pulsePol : 1;
    uint8_t ppm_frameLength;
    uint8_t sbus_pulsePol : 1;
    uint8_t sbus_frameRate;
    struct {
        uint8_t crsfArmingMode;
        swsrc_t crsfArmingTrigger;
    } crsf;
};

// Module state structure
struct ModuleState {
    uint8_t counter;
    uint8_t mode;
};
extern ModuleState moduleState[NUM_MODULES];

// USB Joystick definitions
#define USB_JOYSTICK_MAX_CHANNELS 26

struct USBJoystickChData {
    uint8_t mode;        // USBJoystickCh mode
    uint8_t inversion;   // Invert axis
    uint8_t param;       // Button mode or axis
    uint8_t btn_num;     // Button number
    uint8_t switch_npos; // Switch positions

    // Helper function for button count
    uint8_t lastBtnNum() const {
        if (switch_npos == 0) return btn_num;
        return btn_num + switch_npos;
    }
};

struct USBJoystickSettings {
    uint8_t mode;
    uint8_t ifMode;
    uint8_t circularCut;
    // Channel/button/axis mapping (simplified)
    struct {
        uint8_t mode;
        int8_t param;
    } channels[26];
    struct {
        uint8_t mode;
        int8_t param;
    } buttons[32];
};

struct ModelData {
    ModelHeader header;
    ModuleData moduleData[2];
    bool extendedLimits;
    struct {
        uint8_t channelsStart;
        int8_t channelsCount;
    } trainerData;
    USBJoystickSettings usbJoystickExtMode;
    uint8_t usbJoystickIfMode;
    uint8_t usbJoystickCircularCut;
    USBJoystickChData usbJoystickCh[USB_JOYSTICK_MAX_CHANNELS];
};

struct RadioData {
    uint8_t currModel;
    uint8_t vBatMin;      // Battery voltage minimum (for USB joystick)
    uint8_t vBatMax;      // Battery voltage maximum (for USB joystick)
};

extern ModelData g_model;
extern RadioData g_eeGeneral;

// Global variables for USB and timing
extern uint8_t g_vbat100mV;  // Battery voltage in 0.1V units
extern uint32_t g_tmr10ms;   // 10ms timer counter

// Module access macros
#define GET_MODULE_PPM_DELAY(x) (g_model.moduleData[x].ppm_delay)
#define GET_MODULE_PPM_POLARITY(x) (g_model.moduleData[x].ppm_pulsePol)
#define PPM_PERIOD(x) ((g_model.moduleData[x].ppm_frameLength * 1000) + 22500)
#define PPM_TRAINER_PERIOD_HALF_US() 11250

#define GET_SBUS_POLARITY(x) (g_model.moduleData[x].sbus_pulsePol)
#define SBUS_PERIOD(x) ((g_model.moduleData[x].sbus_frameRate * 1000) + 9000)

// Expo function from EdgeTX mixer
int expo(int x, int k);

// Helper functions
inline int calcRESXto1000(int x) {
    return (x * 1000) / RESX;
}

inline void memclear(void* p, size_t size) {
    memset(p, 0, size);
}

template<class T>
inline T limit(T vmin, T x, T vmax) {
    return (x < vmin) ? vmin : ((x > vmax) ? vmax : x);
}

template<class T>
inline T min(T a, T b) {
    return a < b ? a : b;
}

template<class T>
inline T max(T a, T b) {
    return a > b ? a : b;
}

// Math helper functions
inline int divRoundClosest(int num, int denom) {
    if (denom == 0) return 0;
    return (num + denom / 2) / denom;
}

inline uint32_t hash(const void* ptr, uint32_t size) {
    // Simple hash function for USB joystick settings
    const uint8_t* data = (const uint8_t*)ptr;
    uint32_t hash = 0;
    for (uint32_t i = 0; i < size; i++) {
        hash = hash * 31 + data[i];
    }
    return hash;
}

#define calc100to256(x) ((x) * 256 / 100)

// Storage stub
#define EE_MODEL 1
inline void storageDirty(uint8_t) {}

// Mixer control stubs
inline void mixerTaskStop() {}
inline void mixerTaskStart() {}
inline void mixerSchedulerSetPeriod(uint8_t, uint32_t) {}

// Telemetry stubs (not implemented for basic TX)
inline void processExternalMLinkSerialData(uint8_t, uint8_t, uint8_t*, uint8_t*) {}
inline void processFrskySportTelemetryData(uint8_t, uint8_t, uint8_t*, uint8_t*) {}

// Module restart stub
inline void restartModuleAsync(uint8_t, uint8_t) {}

// Trainer stub
inline bool isTrainerValid() { return false; }

// Trainer pulse data (not used, but referenced by PPM code)
struct {
    struct {
        uint16_t* pulses;
        uint16_t* ptr;
    } ppm;
} trainerPulsesData;

// USB Joystick helpers
inline USBJoystickChData * usbJChAddress(uint8_t idx) {
    return (idx < USB_JOYSTICK_MAX_CHANNELS) ? &g_model.usbJoystickCh[idx] : nullptr;
}

inline int usbJoystickExtMode() {
    return g_model.usbJoystickExtMode.mode;
}

// CRSF module status stubs
struct CrossfireModuleStatus {
    bool queryCompleted;
};
extern CrossfireModuleStatus crossfireModuleStatus[NUM_MODULES];

struct ModuleSyncStatus {
    uint32_t period;

    bool isValid() const {
        return period > 0;
    }

    uint32_t getAdjustedRefreshRate() const {
        return period;
    }
};

inline ModuleSyncStatus& getModuleSyncStatus(uint8_t module) {
    static ModuleSyncStatus status[NUM_MODULES] = {};
    return status[module];
}

inline tmr10ms_t get_tmr10ms() {
    return (tmr10ms_t)g_tmr10ms;
}

// CRC functions
inline uint8_t crc8(const uint8_t* data, uint8_t len) {
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            crc = (crc & 0x80) ? (crc << 1) ^ 0xD5 : (crc << 1);
        }
    }
    return crc;
}

inline uint8_t crc8_BA(const uint8_t* data, uint8_t len) {
    // CRSF uses 0xBA polynomial for some frames
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            crc = (crc & 0x80) ? (crc << 1) ^ 0xBA : (crc << 1);
        }
    }
    return crc;
}

// Audio/popup stubs
inline void AUDIO_WARNING2() {}
#define POPUP_WARNING(x, y) {}
#define TRACE(x, ...) {}

// USB driver stubs (these check USB state)
inline int usbPlugged() {
    return 1;  // Always return plugged for now
}

inline int getSelectedUsbMode() {
    return 1;  // USB_JOYSTICK_MODE
}



// Include module_port.h for proper type definitions
#include "../edgetx_extracted/hal_interfaces/module_port.h"

// Module port stubs
inline uint8_t modulePortGetModule(etx_module_state_t* ctx) {
    return 0;  // Always return module 0
}

inline void modulePortDeInit(etx_module_state_t* ctx) {
    // Nothing to do
}

// Initialize USB joystick configuration (implemented in stubs.cpp)
void init_usb_joystick_config(void);
