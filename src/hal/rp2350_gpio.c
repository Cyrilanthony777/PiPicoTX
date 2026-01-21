/*
 * RP2350 GPIO Driver for RC Transmitter
 *
 * Implements digital input reading for switches/buttons
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * License: GPLv2
 */

#include "rp2350_gpio.h"
#include "hardware/gpio.h"

void rp2350_gpio_init_input(uint8_t pin, bool pullup) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);

    if (pullup) {
        gpio_pull_up(pin);
    } else {
        gpio_disable_pulls(pin);
    }
}

void rp2350_gpio_init_output(uint8_t pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, 0);
}

bool rp2350_gpio_read(uint8_t pin) {
    return gpio_get(pin);
}

void rp2350_gpio_write(uint8_t pin, bool value) {
    gpio_put(pin, value);
}

void rp2350_gpio_toggle(uint8_t pin) {
    gpio_put(pin, !gpio_get(pin));
}
