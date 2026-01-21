/*
 * RP2350 GPIO Driver Header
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

void rp2350_gpio_init_input(uint8_t pin, bool pullup);
void rp2350_gpio_init_output(uint8_t pin);
bool rp2350_gpio_read(uint8_t pin);
void rp2350_gpio_write(uint8_t pin, bool value);
void rp2350_gpio_toggle(uint8_t pin);

#ifdef __cplusplus
}
#endif
