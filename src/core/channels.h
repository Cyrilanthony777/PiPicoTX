/*
 * Channel Processing Module Header
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * License: GPLv2
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void channels_init(void);
void channels_process(void);
void channels_get_ppm_values(uint16_t* ppm_values, uint8_t num_channels);
void channels_get_sbus_packet(uint8_t* packet);
void channels_print_debug(void);

#ifdef __cplusplus
}
#endif
