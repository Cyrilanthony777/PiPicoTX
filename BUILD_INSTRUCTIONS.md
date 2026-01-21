# Build Instructions - RP2350 RC Transmitter

## Prerequisites

### Required Software

1. **Pico SDK** (version 1.5.0 or later)
2. **CMake** (version 3.13 or later)
3. **ARM GCC Compiler** (arm-none-eabi-gcc)
4. **Git**

### Platform-Specific Setup

#### macOS

```bash
# Install Homebrew if not already installed
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Install required tools
brew install cmake
brew install --cask gcc-arm-embedded

# Install Pico SDK
cd ~
git clone https://github.com/raspberrypi/pico-sdk.git
cd pico-sdk
git submodule update --init
echo 'export PICO_SDK_PATH=~/pico-sdk' >> ~/.zshrc
source ~/.zshrc
```

#### Linux (Ubuntu/Debian)

```bash
# Update package list
sudo apt update

# Install build tools
sudo apt install -y cmake gcc-arm-none-eabi libnewlib-arm-none-eabi \
    libstdc++-arm-none-eabi-newlib build-essential git

# Install Pico SDK
cd ~
git clone https://github.com/raspberrypi/pico-sdk.git
cd pico-sdk
git submodule update --init
echo 'export PICO_SDK_PATH=~/pico-sdk' >> ~/.bashrc
source ~/.bashrc
```

#### Windows

1. **Install CMake**: Download from https://cmake.org/download/
2. **Install ARM GCC**: Download from https://developer.arm.com/downloads/-/gnu-rm
3. **Install Git**: Download from https://git-scm.com/download/win
4. **Install Pico SDK**:
   ```powershell
   cd C:\
   git clone https://github.com/raspberrypi/pico-sdk.git
   cd pico-sdk
   git submodule update --init
   setx PICO_SDK_PATH "C:\pico-sdk"
   ```

## Building the Firmware

### Step 1: Navigate to Project

```bash
cd /Users/cyril/projects/rp2350-rc-tx
```

### Step 2: Create Build Directory

```bash
mkdir build
cd build
```

### Step 3: Run CMake

```bash
cmake ..
```

**Expected output:**
```
-- The C compiler identification is GNU 13.2.0
-- The CXX compiler identification is GNU 13.2.0
-- The ASM compiler identification is GNU
-- Pico platform is rp2350 (in SDK version 1.5.1)
-- Build type is Release
-- Configuring done
-- Generating done
-- Build files have been written to: /Users/cyril/projects/rp2350-rc-tx/build
```

### Step 4: Build

**Option A: For RP2350A (Pico 2) - Default**
```bash
make -j4
```

**Option B: For RP2350B (80-pin)**
```bash
cmake -DPICO_BOARD_VARIANT=B ..
make -j4
```

**Expected output:**
```
[  2%] Building C object edgetx_utils/CMakeFiles/edgetx_utils.dir/crc.cpp.o
[  4%] Building C object edgetx_utils/CMakeFiles/edgetx_utils.dir/maths.cpp.o
...
[100%] Linking CXX executable rc_transmitter.elf
[100%] Built target rc_transmitter
```

### Step 5: Verify Build

```bash
ls -lh rc_transmitter.*
```

**Expected files:**
- `rc_transmitter.elf` - ELF binary
- `rc_transmitter.bin` - Raw binary
- `rc_transmitter.hex` - Intel HEX format
- `rc_transmitter.uf2` - UF2 bootloader format ← **This is what you need!**
- `rc_transmitter.dis` - Disassembly
- `rc_transmitter.map` - Memory map

## Flashing to Pico 2

### Method 1: UF2 Bootloader (Easiest)

1. **Hold BOOTSEL button** on Pico 2
2. **Connect USB cable** to computer
3. **Release BOOTSEL** - Pico appears as mass storage device named "RPI-RP2"
4. **Drag and drop** `rc_transmitter.uf2` onto the drive
5. **Pico automatically reboots** and runs your firmware

### Method 2: SWD Debug Probe (Advanced)

If you have a Raspberry Pi Debug Probe or another SWD programmer:

```bash
openocd -f interface/cmsis-dap.cfg -f target/rp2040.cfg \
    -c "program rc_transmitter.elf verify reset exit"
```

### Method 3: picotool (Command Line)

```bash
# Install picotool
brew install picotool  # macOS
# or
sudo apt install picotool  # Linux

# Put Pico in BOOTSEL mode, then:
picotool load rc_transmitter.uf2
picotool reboot
```

## Verifying Installation

### Step 1: Connect to USB Console

#### macOS/Linux
```bash
# Find the device
ls /dev/tty.usb*

# Connect (use the actual device name)
screen /dev/tty.usbmodem14101 115200
```

#### Windows
1. Open **Device Manager**
2. Find **Ports (COM & LPT)**
3. Note the COM port (e.g., COM3)
4. Use **PuTTY** or **Tera Term**:
   - Port: COM3
   - Baud: 115200

### Step 2: Check Output

You should see:
```
========================================
  RP2350 RC Transmitter v1.0
  Based on EdgeTX Protocol Code
========================================

Hardware:
  - ADC CH0 (GPIO26): Right Stick H
  - ADC CH1 (GPIO27): Right Stick V
  - ADC CH2 (GPIO28): Left Stick H
  - ADC CH3 (GPIO29): Left Stick V
  - GPIO15: PPM Output
  - GPIO0/1: UART (SBUS)

Protocol: PPM
Update Rate: 100Hz
Channels: 4

Initializing system...
  - Initializing inputs... OK
  - Initializing channels... OK
  - Initializing PPM output... OK

System ready!

Entering main loop...

Channels: CH1:1500 CH2:1500 CH3:1500 CH4:1500
```

## Troubleshooting Build Issues

### Issue: "PICO_SDK_PATH not set"

**Solution:**
```bash
export PICO_SDK_PATH=~/pico-sdk
# or wherever you installed Pico SDK
```

### Issue: "arm-none-eabi-gcc not found"

**Solution:**
```bash
# macOS
brew install gcc-arm-embedded

# Linux
sudo apt install gcc-arm-none-eabi

# Windows: Add ARM GCC to PATH
```

### Issue: CMake can't find Pico SDK

**Solution:**
```bash
# Manually specify in cmake
cmake -DPICO_SDK_PATH=~/pico-sdk ..
```

### Issue: "ppm.pio.h not found"

**Cause**: PIO file not being processed

**Solution:**
```bash
# Clean and rebuild
rm -rf build
mkdir build
cd build
cmake ..
make
```

### Issue: Build fails with C++ errors in EdgeTX files

**Likely causes**:
1. Missing includes in bridge header
2. Undefined constants

**Solution:**
Check `src/bridge/edgetx_bridge.h` has all required definitions:
```cpp
#define MAX_OUTPUT_CHANNELS 8
#define RESX 1024
// ... etc
```

## Build Configuration Options

### Change Number of Channels

Edit `src/main.cpp`:
```cpp
#define NUM_CHANNELS 8  // Change from 4 to 8
```

Then rebuild:
```bash
cd build
make
```

### Change Protocol

Edit `src/main.cpp`:
```cpp
static tx_protocol_t current_protocol = PROTOCOL_SBUS;  // Change from PPM
```

### Enable Debug Output

Add to `CMakeLists.txt`:
```cmake
add_compile_definitions(DEBUG=1)
```

### Optimize for Size

Edit `CMakeLists.txt`:
```cmake
add_compile_options(-Os)  # Optimize for size instead of -O2
```

## Clean Build

If things aren't working, try a clean build:

```bash
cd /Users/cyril/projects/rp2350-rc-tx
rm -rf build
mkdir build
cd build
cmake ..
make -j4
```

## Testing Without Hardware

### Simulation Mode (Linux/macOS only)

The project includes EdgeTX code that can detect simulation mode:

```bash
# Add to CMakeLists.txt
add_compile_definitions(SIMU=1)

# Build normally
cmake .. && make
```

This disables STM32-specific code but won't actually run on PC (needs RP2350 hardware).

## Next Steps

After successful build:

1. ✅ **Flash firmware** to Pico 2
2. ✅ **Connect USB** console
3. ✅ **Verify output** shows "System ready!"
4. 🔧 **Connect hardware** (potentiometers to GPIO 26-29)
5. 📡 **Connect PPM output** (GPIO 15 to receiver)
6. 🎮 **Test stick movements** appear in console
7. ✈️ **Verify receiver** responds to inputs

## Build Artifacts

After successful build, you'll have:

| File | Size | Purpose |
|------|------|---------|
| `rc_transmitter.uf2` | ~30KB | **Flash this to Pico** |
| `rc_transmitter.elf` | ~400KB | Debug symbols |
| `rc_transmitter.bin` | ~30KB | Raw binary |
| `rc_transmitter.map` | ~100KB | Memory map |
| `rc_transmitter.dis` | ~300KB | Disassembly |

**Only `rc_transmitter.uf2` is needed for normal use.**

## Continuous Development

### Rebuild After Changes

```bash
cd build
make -j4
```

No need to run `cmake ..` again unless you:
- Added new files
- Changed CMakeLists.txt
- Changed PIO files

### Quick Flash Script

Create `flash.sh`:
```bash
#!/bin/bash
cd build
make -j4 && \
echo "Waiting for Pico in BOOTSEL mode..." && \
while [ ! -d "/Volumes/RPI-RP2" ]; do sleep 0.5; done && \
cp rc_transmitter.uf2 /Volumes/RPI-RP2/ && \
echo "Flashed successfully!"
```

Make executable and use:
```bash
chmod +x flash.sh
./flash.sh
```

## Success Criteria

✅ Build completes without errors
✅ `rc_transmitter.uf2` file created
✅ File size is ~25-30KB
✅ Flashing to Pico succeeds
✅ USB console shows startup banner
✅ Channel values update when sticks move

**If all criteria met: YOU'RE READY TO FLY!** 🚀

---

*Last updated: 2026-01-20*
*Pico SDK version: 1.5.1+*
*Tested on: macOS 14, Ubuntu 22.04*
