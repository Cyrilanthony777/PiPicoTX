cmake_minimum_required(VERSION 3.13)

# Target board: Raspberry Pi Pico 2 (RP2350)
# Change to 'pico' for RP2040 / original Pico
set(PICO_BOARD pico2 CACHE STRING "Board type")

# Pull in Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(rp2350_rc_tx C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize the Pico SDK
pico_sdk_init()

if (NOT DEFINED PICO_BOARD_VARIANT)
    set(PICO_BOARD_VARIANT "A" CACHE STRING "Board Variant: A (30-pin) or B (80-pin)" FORCE)
endif()

if (PICO_BOARD_VARIANT STREQUAL "B")
    add_compile_definitions(RP2350_BOARD_B=1)
    message(STATUS "Building for RP2350B (80-pin, 8 ADC)")
else()
    add_compile_definitions(RP2350_BOARD_A=1)
    message(STATUS "Building for RP2350A (Pico 2, 4 ADC)")
endif()

# EdgeTX extracted utilities
add_library(edgetx_utils
    edgetx_extracted/utils/crc.cpp
)

target_include_directories(edgetx_utils PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/utils
    ${CMAKE_CURRENT_LIST_DIR}/src/bridge
)

# EdgeTX protocol implementations
add_library(edgetx_protocols
    edgetx_extracted/protocols/ppm.cpp
    edgetx_extracted/protocols/sbus.cpp
    edgetx_extracted/protocols/crossfire.cpp
)

target_include_directories(edgetx_protocols PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/protocols
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/utils
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/hal_interfaces
    ${CMAKE_CURRENT_LIST_DIR}/src/bridge
)

target_compile_definitions(edgetx_protocols PRIVATE SIMU=1)

target_link_libraries(edgetx_protocols edgetx_utils)

# EdgeTX mixer - REMOVED (using simplified channel processing instead)

# EdgeTX USB joystick
add_library(edgetx_usb
    edgetx_extracted/usb/usb_joystick.cpp
)

target_include_directories(edgetx_usb PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/usb
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/utils
    ${CMAKE_CURRENT_LIST_DIR}/src/bridge
    ${CMAKE_CURRENT_LIST_DIR}/src/hal
)

target_link_libraries(edgetx_usb edgetx_utils)

# RP2350 HAL implementation
add_library(rp2350_hal
    src/hal/rp2350_adc.c
    src/hal/rp2350_gpio.c
    src/hal/rp2350_uart.c
    src/hal/rp2350_timer.c
    src/hal/rp2350_usb.c
    src/hal/usb_descriptors.c
)

target_include_directories(rp2350_hal PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src/hal
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/hal_interfaces
)

target_link_libraries(rp2350_hal
    pico_stdlib
    hardware_adc
    hardware_gpio
    hardware_uart
    hardware_timer
    hardware_pio
    hardware_clocks
    hardware_dma
    tinyusb_device
    tinyusb_board
)

# PIO programs
pico_generate_pio_header(rp2350_hal ${CMAKE_CURRENT_LIST_DIR}/pio/ppm.pio)

# Bridge layer
add_library(edgetx_bridge
    src/bridge/stubs.cpp
)

target_include_directories(edgetx_bridge PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src/bridge
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/utils
)

# Main executable
add_executable(rc_transmitter
    src/main.cpp
    src/core/channels.cpp
    src/core/inputs.cpp
    src/core/crsf.cpp
    src/core/usb_joystick.cpp
)

target_include_directories(rc_transmitter PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src
    ${CMAKE_CURRENT_LIST_DIR}/src/bridge
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/protocols
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/usb
    ${CMAKE_CURRENT_LIST_DIR}/edgetx_extracted/utils
)

target_link_libraries(rc_transmitter
    edgetx_protocols
    edgetx_usb
    edgetx_utils
    edgetx_bridge
    rp2350_hal
    pico_stdlib
    hardware_adc
    hardware_pio
    hardware_uart
    hardware_flash
    tinyusb_device
    tinyusb_board
)

# Disable stdio (we'll initialize TinyUSB manually)
pico_enable_stdio_usb(rc_transmitter 0)
pico_enable_stdio_uart(rc_transmitter 0)

# Create map/bin/hex/uf2 files
pico_add_extra_outputs(rc_transmitter)
