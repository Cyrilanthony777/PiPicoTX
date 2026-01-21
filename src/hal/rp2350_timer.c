/*
 * RP2350 Timer/PIO Driver for PPM Generation
 *
 * Uses PIO to generate precise PPM pulses
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * License: GPLv2
 */

#include "rp2350_timer.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/pio.h"
#include "ppm.pio.h"

#define PPM_OUTPUT_PIN 15
#define MAX_PPM_CHANNELS 16

static PIO pio = pio0;
static uint sm = 0;
static bool pio_initialized = false;

// DMA resources
static int dma_chan = -1;
static uint32_t
    dma_buffer[MAX_PPM_CHANNELS + 2]; // +1 for sync, +1 for padding/safety

bool rp2350_ppm_init(void) {
  if (pio_initialized) {
    return true;
  }

  // Load PIO program
  uint offset = pio_add_program(pio, &ppm_program);

  // Claim a state machine
  sm = pio_claim_unused_sm(pio, true);

  // Initialize the PIO program
  ppm_program_init(pio, sm, offset, PPM_OUTPUT_PIN);

  // Claim DMA channel
  dma_chan = dma_claim_unused_channel(true);
  dma_channel_config c = dma_channel_get_default_config(dma_chan);
  channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
  channel_config_set_read_increment(&c, true);
  channel_config_set_dreq(&c, pio_get_dreq(pio, sm, true)); // TX DREQ

  dma_channel_configure(dma_chan, &c,
                        &pio->txf[sm], // Destination pointer
                        NULL,          // Source pointer (set later)
                        0,             // Number of transfers (set later)
                        false          // Don't start yet
  );

  pio_initialized = true;
  return true;
}

void rp2350_ppm_send_pulses(const uint16_t *pulses, uint8_t num_pulses) {
  if (!pio_initialized || !pulses || num_pulses > MAX_PPM_CHANNELS) {
    return;
  }

  // Check if DMA/PIO is still busy sending the previous frame
  if (dma_channel_is_busy(dma_chan)) {
    return; // Skip this update - non-blocking!
  }

  // Prepare DMA buffer
  // We convert 16-bit pulses to 32-bit for the DMA transfer
  for (uint8_t i = 0; i < num_pulses; i++) {
    dma_buffer[i] = pulses[i];
  }
  // Add sync pulse (3000us -> 3000 ticks of 1us)
  // Note: The PIO loop is actually 8 cycles??
  // The previous code put '3000' for sync.
  // Let's keep using the same values as the functioning blocking code.
  dma_buffer[num_pulses] = 3000;

  // Start DMA transfer
  // Count is num_pulses + 1 (sync)
  dma_channel_transfer_from_buffer_now(dma_chan, dma_buffer, num_pulses + 1);
}

bool rp2350_ppm_is_tx_complete(void) {
  if (!pio_initialized) {
    return true;
  }
  return !dma_channel_is_busy(dma_chan);
}
