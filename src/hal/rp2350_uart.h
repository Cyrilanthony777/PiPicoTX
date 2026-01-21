/*
 * RP2350 UART Driver Header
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

bool rp2350_uart_init(uint32_t baudrate);
void rp2350_uart_set_baudrate(uint32_t baudrate);
void rp2350_uart_send_byte(uint8_t byte);
void rp2350_uart_send_buffer(const uint8_t* data, uint32_t length);
bool rp2350_uart_is_tx_complete(void);

#ifdef __cplusplus
}
#endif
