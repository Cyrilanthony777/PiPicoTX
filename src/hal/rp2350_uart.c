/*
 * RP2350 UART Driver for RC Transmitter
 *
 * Implements UART for SBUS/CRSF protocols
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * License: GPLv2
 */

#include "rp2350_uart.h"
#include "hardware/uart.h"
#include "hardware/gpio.h"

#define UART_ID uart0
#define UART_TX_PIN 0
#define UART_RX_PIN 1

static bool uart_initialized = false;

bool rp2350_uart_init(uint32_t baudrate) {
    if (uart_initialized) {
        return true;
    }

    uart_init(UART_ID, baudrate);

    // Set GPIO functions
    gpio_set_function(UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_RX_PIN, GPIO_FUNC_UART);

    // Set 8N1 format (8 data bits, no parity, 1 stop bit)
    uart_set_format(UART_ID, 8, 1, UART_PARITY_NONE);

    // Disable flow control
    uart_set_fifo_enabled(UART_ID, true);

    uart_initialized = true;
    return true;
}

void rp2350_uart_set_baudrate(uint32_t baudrate) {
    if (uart_initialized) {
        uart_set_baudrate(UART_ID, baudrate);
    }
}

void rp2350_uart_send_byte(uint8_t byte) {
    if (uart_initialized) {
        uart_putc_raw(UART_ID, byte);
    }
}

void rp2350_uart_send_buffer(const uint8_t* data, uint32_t length) {
    if (uart_initialized && data) {
        for (uint32_t i = 0; i < length; i++) {
            uart_putc_raw(UART_ID, data[i]);
        }
    }
}

bool rp2350_uart_is_tx_complete(void) {
    if (!uart_initialized) {
        return true;
    }
    return uart_is_writable(UART_ID);
}
