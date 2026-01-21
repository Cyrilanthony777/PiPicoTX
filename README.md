# RP2350 RC Transmitter

A stripped-down RC transmitter firmware for Raspberry Pi Pico 2 (RP2350), using protocol implementations extracted from EdgeTX.

## Features

- **Multi-Protocol Support**: PPM, SBUS, and CRSF/ExpressLRS
- **Parallel Operation**: Multiple RF protocols transmit simultaneously (no mode switching!)
- **USB Joystick Mode**: Works as HID joystick for PC flight simulators
- **All-in-One**: USB + PPM + CRSF can all work at the same time
- **EdgeTX Compatible**: Uses same USB VID/PID and protocols as EdgeTX radios
- **No LCD required**: Configuration via USB CDC serial console
- **Precise timing**: PIO-based PPM generation with microsecond accuracy
- **Expo curves**: Extracted from EdgeTX for smooth control feel
- **Low latency**: 150Hz update rate (7ms) for all protocols
- **Simple, clean codebase**: ~3,000 lines vs EdgeTX's 200,000+

## Hardware Variants

This firmware supports two variants of the RP2350 MCU, selected at build time.

### 1. RP2350A (Raspberry Pi Pico 2)
- **Package**: 30-pin, QFN-60 (Pico 2 form factor)
- **ADC Channels**: 4 (Internal)
- **Total Inputs**: 8 Channels (4 Analog + 4 Digital)
- **Build Flag**: Default (no flag needed)

### 2. RP2350B (High I/O)
- **Package**: 80-pin QFN
- **ADC Channels**: 8 (Internal)
- **Total Inputs**: 8 Channels (7 Analog + 1 Digital) + Battery Monitor
- **Build Flag**: `-DPICO_BOARD_VARIANT=B`

### Pinout Configuration

| Function | RP2350A (Pico 2) GPIO | RP2350B GPIO | Description |
|----------|-----------------------|--------------|-------------|
| **Stick R-H** | 26 (ADC0) | 26 (ADC0) | CH1 |
| **Stick R-V** | 27 (ADC1) | 27 (ADC1) | CH2 |
| **Stick L-H** | 28 (ADC2) | 28 (ADC2) | CH3 |
| **Stick L-V** | 29 (ADC3) | 29 (ADC3) | CH4 |
| **Aux 1** | 2 (Digital) | 40 (ADC4) | CH5 |
| **Aux 2** | 3 (Digital) | 41 (ADC5) | CH6 |
| **Aux 3** | 4 (Digital) | 42 (ADC6) | CH7 |
| **Aux 4** | 5 (Digital) | 7 (Digital) | CH8 |
| **Battery** | N/A | 43 (ADC7) | Battery Voltage |
| **PPM Out** | 15 | 15 | PPM Signal |
| **UART TX** | 0 | 0 | SBUS/CRSF Out |
| **UART RX** | 1 | 1 | SBUS/CRSF In |
| **USB** | USB | USB | Console + HID |

## Project Structure

```
rp2350-rc-tx/
├── edgetx_extracted/          # Extracted EdgeTX code
│   ├── protocols/             # PPM, SBUS, CRSF implementations
│   ├── mixer/                 # Channel mixing & curves
│   ├── usb/                   # USB joystick implementation
│   ├── utils/                 # CRC, math helpers
│   ├── types/                 # Data structures
│   └── hal_interfaces/        # HAL templates (reference)
│
├── src/                       # RP2350-specific code
│   ├── main.cpp               # Main application
│   ├── hal/                   # RP2350 drivers (ADC, UART, PIO, USB)
│   ├── core/                  # Channel processing, inputs, USB joystick
│   └── bridge/                # EdgeTX integration glue
│
├── pio/                       # PIO programs
│   └── ppm.pio                # PPM pulse generator
│
└── CMakeLists.txt             # Build configuration
```

## Building

### Prerequisites

1. **Pico SDK**: Install Raspberry Pi Pico SDK
   ```bash
   cd ~
   git clone https://github.com/raspberrypi/pico-sdk.git
   cd pico-sdk
   git submodule update --init
   export PICO_SDK_PATH=~/pico-sdk
   ```

2. **Toolchain**: ARM GCC compiler
   ```bash
   # macOS
   brew install cmake gcc-arm-embedded

   # Linux
   sudo apt install cmake gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib
   ```

### Compile for RP2350A (Pico 2) - Default

```bash
cd rp2350-rc-tx
mkdir build
cd build
cmake ..
make -j4
```

### Compile for RP2350B (80-pin)

```bash
cd rp2350-rc-tx
mkdir build
cd build
cmake -DPICO_BOARD_VARIANT=B ..
make -j4
```

### Flash to Device

1. Hold BOOTSEL button while connecting USB
2. Copy `build/rc_transmitter.uf2` to the mounted drive
3. Device will reboot and run the firmware

## Usage

### Mode 1: USB Simulator (PC Flight Sim)

1. **Connect USB cable** to PC
2. **Firmware auto-enumerates** as:
   - CDC Serial port (console)
   - HID Joystick (simulator)
3. **Open simulator** (RealFlight, FPV Freerider, etc.)
4. **Select "EdgeTX Joystick"** in controller settings
5. **Calibrate and fly!**

See **[USB_QUICK_START.md](USB_QUICK_START.md)** for details.

### Mode 2: RF Transmitter (Real Flying)

1. **Connect RF module** to GPIO 0/1 (CRSF/SBUS) or GPIO 15 (PPM)
2. **Power the Pico** via USB or battery
3. **Bind receiver** (if needed)
4. **Fly!**

### Mode 3: Both! (Developer/Testing)

- USB cable connected → Console debugging + Simulator
- RF module connected → Real aircraft control
- **Both work simultaneously**

### Monitor via USB Console

```bash
# macOS/Linux
screen /dev/tty.usbmodem* 115200

# Windows
# Use PuTTY or Tera Term on COM port
```

You'll see:
```
========================================
  RP2350 RC Transmitter v1.0
  Based on EdgeTX Protocol Code
========================================

Protocol: PPM
Update Rate: 100Hz
Channels: 4

Channels: CH1:1523 CH2:1487 CH3:1501 CH4:1512
```

### 3. Test with Receiver

- Bind your PPM receiver
- Move sticks and verify servo movement
- PPM values should range from 1000-2000µs

## Configuration

Edit `src/main.cpp` to enable/disable protocols:

```cpp
// Protocol enable/disable flags
#define ENABLE_PPM    true   // GPIO 15 - PPM output
#define ENABLE_SBUS   false  // GPIO 0/1 - SBUS (conflicts with CRSF)
#define ENABLE_CRSF   true   // GPIO 0/1 - CRSF (conflicts with SBUS)

#define NUM_CHANNELS 8       // Number of channels (4-8)
#define UPDATE_RATE_MS 7     // Update rate (7ms = 150Hz)
```

**Note**: SBUS and CRSF cannot run simultaneously (same UART). Valid combos:
- PPM + CRSF (recommended)
- PPM + SBUS
- CRSF only
- Any combination + USB joystick

See **[PARALLEL_PROTOCOLS.md](PARALLEL_PROTOCOLS.md)** for detailed configuration guide.

## Attribution & License

This project uses code extracted from **EdgeTX** (https://github.com/EdgeTX/edgetx)

### EdgeTX Components Used:
- RF Protocol implementations (PPM, SBUS)
- Channel expo algorithms
- CRC and utility functions

**Original EdgeTX Copyright (C) EdgeTX**
Based on OpenTX - https://github.com/opentx/opentx

**License: GNU General Public License v2.0**

See `LICENSE` file for full GPL v2.0 text.

As required by GPLv2, modifications and full source code are provided in this repository.

## Supported Protocols

### RF Protocols:
- ✅ **PPM** (Pulse Position Modulation) - 8 channels, 50Hz, GPIO 15
- ✅ **SBUS** (FrSky serial protocol) - 16 channels, 100Hz, GPIO 0/1
- ✅ **CRSF** (TBS Crossfire / ExpressLRS) - 16 channels, 150Hz, GPIO 0/1

### USB Protocol:
- ✅ **HID Joystick** - 26 axes, 32 buttons, 150Hz, USB port
- ✅ **CDC Serial** - Console debugging, USB port
- 🔄 **DSM2** (Spektrum) - See `edgetx_extracted/protocols/dsm2.cpp`

## Development Roadmap

### Phase 1: Core Functionality ✅
- [x] PPM output via PIO
- [x] SBUS protocol support
- [x] CRSF/ExpressLRS support
- [x] ADC input reading
- [x] Basic channel processing
- [x] EdgeTX integration

### Phase 2: USB Features ✅
- [x] USB HID Joystick (simulator mode)
- [x] USB CDC Serial (console)
- [x] Composite USB device
- [x] Parallel USB + RF operation
- [x] EdgeTX-compatible VID/PID

### Phase 3: Advanced (Future)
- [ ] Stick calibration
- [ ] Settings storage (flash)
- [ ] Multiple model memories
- [ ] Simple channel mixing
- [ ] Failsafe configuration
- [ ] Web-based configuration UI
- [ ] Battery monitoring

## Troubleshooting

### No PPM output
- Check GPIO 15 connection
- Verify PIO is initializing (check console output)
- Use oscilloscope to verify 1000-2000µs pulses

### Erratic stick behavior
- Check ADC connections (GPIO 26-29)
- Verify potentiometer wiring (GND, 3.3V, wiper)
- Run calibration (not yet implemented - use manual trim)

### USB console not working
- Ensure `pico_enable_stdio_usb` is set to 1 in CMakeLists.txt
- Try different USB cable (must support data, not charge-only)
- Check baud rate (115200)
- Find correct port: `/dev/tty.usbmodem*` (macOS) or `/dev/ttyACM*` (Linux) or COMx (Windows)

### USB joystick not detected
- Check if HID device appears in system (see [USB_QUICK_START.md](USB_QUICK_START.md))
- Windows: Control Panel > Game Controllers
- Linux: `jstest /dev/input/js0`
- Verify console shows "USB mounted" message

## Contributing

Contributions welcome! Please:
1. Follow existing code style
2. Test on actual hardware
3. Update documentation
4. Maintain GPLv2 license compliance

## Support

For issues or questions:
- GitHub Issues: [Create an issue](https://github.com/your-repo/issues)
- EdgeTX Community: https://edgetx.org

## Documentation

- **[PARALLEL_PROTOCOLS.md](PARALLEL_PROTOCOLS.md)** - Multi-protocol parallel operation guide
- **[USB_QUICK_START.md](USB_QUICK_START.md)** - Quick guide to USB simulator mode
- **[USB_SIMULATOR_GUIDE.md](USB_SIMULATOR_GUIDE.md)** - Complete USB implementation details
- **[CRSF_QUICK_START.md](CRSF_QUICK_START.md)** - CRSF/ExpressLRS setup guide
- **[CRSF_IMPLEMENTATION.md](CRSF_IMPLEMENTATION.md)** - CRSF technical details
- **[BUILD_INSTRUCTIONS.md](BUILD_INSTRUCTIONS.md)** - Detailed build guide
- **[EDGETX_EXTRACTION_GUIDE.md](EDGETX_EXTRACTION_GUIDE.md)** - How EdgeTX integration works

## Credits

- **EdgeTX Team**: For the amazing open-source RC firmware
- **Raspberry Pi Foundation**: For the RP2350 platform and Pico SDK
- **OpenTX Project**: Original firmware that EdgeTX is based on
- **TinyUSB Project**: Excellent USB device stack

## License

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

See LICENSE file for details.
