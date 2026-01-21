/*
 * RP2350 RC Transmitter - Main Application
 *
 * A simple RC transmitter using RP2350 (Pico 2) with EdgeTX protocol code
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * Based on EdgeTX - Copyright (C) EdgeTX
 *
 * License: GPLv2
 *
 * Hardware:
 *   - GPIO 26-29: ADC inputs for 4 gimbals/sticks
 *   - GPIO 15: PPM output
 *   - GPIO 0-1: UART TX/RX for SBUS/CRSF
 *   - USB: Console output
 */

#include "hardware/watchdog.h"
#include "pico/stdlib.h"
#include "tusb.h"
#include <bsp/board_api.h>
#include <stdio.h>

// Core modules
#include "core/channels.h"
#include "core/crsf.h"
#include "core/inputs.h"
#include "core/usb_joystick.h"

// HAL drivers
#include "hal/rp2350_adc.h"
#include "hal/rp2350_gpio.h"
#include "hal/rp2350_timer.h"
#include "hal/rp2350_uart.h"
#include "hal/rp2350_usb.h"
void custom_cdc_task(void);
// External declarations for USB
extern "C" {
void rp2350_usb_task(void);
void rp2350_usb_set_hid_descriptor(const uint8_t *descriptor, uint16_t len);

// EdgeTX USB joystick - C linkage
struct usbReport_t {
  uint8_t *ptr;
  uint8_t size;
};
struct usbReport_t usbReportDesc();
}

// EdgeTX USB joystick - C++ linkage
extern int setupUSBJoystick();

// EdgeTX bridge
#include "bridge/edgetx_bridge.h"

// Configuration
#define UPDATE_RATE_MS 7 // ~150Hz update rate (good for CRSF)
#define NUM_CHANNELS 8   // Number of channels to transmit

// Protocol enable/disable flags (set to true to enable each protocol)
#define ENABLE_PPM true   // GPIO 15 - PPM output
#define ENABLE_SBUS false // GPIO 0/1 - SBUS (conflicts with CRSF on same UART)
#define ENABLE_CRSF true  // GPIO 0/1 - CRSF (conflicts with SBUS on same UART)

// Note: SBUS and CRSF cannot run simultaneously as they use the same UART
// You can enable: PPM alone, SBUS alone, CRSF alone, PPM+SBUS, or PPM+CRSF
// All protocols can run in parallel with USB joystick

void print_banner(void) {
  printf("\n");
  printf("========================================\n");
  printf("  RP2350 RC Transmitter v1.3\n");
  printf("  Based on EdgeTX Protocol Code\n");
  printf("  Multi-Protocol Parallel Operation\n");
  printf("========================================\n");
  printf("\n");
  printf("Hardware:\n");
  printf("  - ADC CH0 (GPIO26): Right Stick H\n");
  printf("  - ADC CH1 (GPIO27): Right Stick V\n");
  printf("  - ADC CH2 (GPIO28): Left Stick H\n");
  printf("  - ADC CH3 (GPIO29): Left Stick V\n");
  printf("  - GPIO15: PPM Output\n");
  printf("  - GPIO0/1: UART (SBUS/CRSF)\n");
  printf("  - USB: CDC Console + HID Joystick\n");
  printf("\n");
  printf("Enabled Protocols:\n");
#if ENABLE_PPM
  printf("  ✓ PPM (GPIO15) - 50Hz, 8ch\n");
#endif
#if ENABLE_SBUS
  printf("  ✓ SBUS (UART) - 100Hz, 16ch\n");
#endif
#if ENABLE_CRSF
  printf("  ✓ CRSF (UART) - 150Hz, 16ch\n");
#endif
  printf("  ✓ USB HID Joystick - 150Hz\n");
  printf("\n");
  printf("Update Rate: %dHz\n", 1000 / UPDATE_RATE_MS);
  printf("Channels: %d\n", NUM_CHANNELS);
  printf("\n");
}

void system_init(void) {
  // 1. Initialize EdgeTX USB Joystick (Must be BEFORE tusb_init)
  usb_joystick_init();

  // 2. Initialize TinyUSB
  board_init();
  tusb_init();

  // TinyUSB board init callback after init
  if (board_init_after_tusb) {
    board_init_after_tusb();
  }

  // let pico sdk use the first cdc interface for std io
  stdio_init_all();

  print_banner();

  // Initialize input system
  inputs_init();

  // Initialize channel processing
  channels_init();

// Initialize all enabled RF protocols
#if ENABLE_PPM
  rp2350_ppm_init();
#endif

#if ENABLE_SBUS
  rp2350_uart_init(100000); // SBUS is 100kbps
#endif

#if ENABLE_CRSF
  crsf_init(); // CRSF is 420kbps
#endif

  printf("All protocols initialized\n\n");
}

void transmit_ppm(void) {
  uint16_t ppm_values[NUM_CHANNELS];

  // Get PPM values from channel processor
  channels_get_ppm_values(ppm_values, NUM_CHANNELS);

  // Send via PIO
  rp2350_ppm_send_pulses(ppm_values, NUM_CHANNELS);
}

void transmit_sbus(void) {
  // SBUS packet buffer (25 bytes)
  uint8_t sbus_packet[25];

  // Get SBUS packet from channel processor
  channels_get_sbus_packet(sbus_packet);

  // Send via UART
  rp2350_uart_send_buffer(sbus_packet, 25);
}

void transmit_crsf(void) {
  // CRSF uses channelOutputs directly (already in -1024 to +1024 format)
  crsf_send_channels(channelOutputs, NUM_CHANNELS);
}

int main() {
  // Initialize system
  system_init();

  // Main loop variables
  uint32_t loop_counter = 0;

  // Initial print
  printf("Starting main loop...\n");

  while (true) {
    // 1. Process USB tasks first (important for enumeration and CDC)
    // This must be called frequently to handle USB events
    rp2350_usb_task();

    // 2. Read inputs (ADC + switches)
    // This is done inside channels_process() usually, or explicitly called if
    // split
    inputs_read(channelOutputs, NUM_CHANNELS);

    // 3. Process channels (apply expo, mixing, etc.)
    channels_process();

    // 4. Update USB Joystick
    usb_joystick_update(channelOutputs, NUM_CHANNELS);

// 5. Transmit via ALL enabled RF protocols (in parallel)
#if ENABLE_PPM
    transmit_ppm();
#endif

#if ENABLE_SBUS
    transmit_sbus();
#endif

#if ENABLE_CRSF
    transmit_crsf();
#endif
    //  6. Debug / Status (occasional)
    if (loop_counter % 1000 == 0) {
      // printf("Loop: %d\n", loop_counter);
    }

    loop_counter++;

    // 7. Wait for next update cycle
    // sleep_ms(UPDATE_RATE_MS);
  }

  return 0;
}
