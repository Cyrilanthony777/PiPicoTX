/*
 * RP2350 Timer/PIO Driver Header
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

bool rp2350_ppm_init(void);
void rp2350_ppm_send_pulses(const uint16_t* pulses, uint8_t num_pulses);
bool rp2350_ppm_is_tx_complete(void);

#ifdef __cplusplus
}
#endif
