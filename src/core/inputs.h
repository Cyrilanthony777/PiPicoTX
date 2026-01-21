/*
 * Input Reading Module Header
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

void inputs_init(void);
void inputs_read(int16_t* values, uint8_t num_channels);
bool inputs_get_switch(uint8_t switch_id);

#ifdef __cplusplus
}
#endif
