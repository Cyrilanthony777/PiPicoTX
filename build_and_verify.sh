#!/bin/bash

# Build and Verification Script for RP2350 RC Transmitter
# This script builds the firmware and performs basic checks

set -e  # Exit on error

echo "========================================"
echo "RP2350 RC Transmitter - Build & Verify"
echo "========================================"
echo ""

# Colors for output
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Step 1: Check if we're in the right directory
if [ ! -f "CMakeLists.txt" ]; then
    echo -e "${RED}ERROR: CMakeLists.txt not found${NC}"
    echo "Please run this script from the project root directory"
    exit 1
fi

echo -e "${GREEN}✓ Project directory verified${NC}"

# Step 2: Check for Pico SDK
if [ -z "$PICO_SDK_PATH" ]; then
    echo -e "${YELLOW}WARNING: PICO_SDK_PATH not set${NC}"
    echo "Attempting to use default location..."

    # Try common locations
    if [ -d "$HOME/pico/pico-sdk" ]; then
        export PICO_SDK_PATH="$HOME/pico/pico-sdk"
        echo -e "${GREEN}✓ Found Pico SDK at $PICO_SDK_PATH${NC}"
    elif [ -d "/opt/pico-sdk" ]; then
        export PICO_SDK_PATH="/opt/pico-sdk"
        echo -e "${GREEN}✓ Found Pico SDK at $PICO_SDK_PATH${NC}"
    else
        echo -e "${RED}ERROR: Pico SDK not found${NC}"
        echo "Please set PICO_SDK_PATH environment variable"
        exit 1
    fi
else
    echo -e "${GREEN}✓ Pico SDK found at $PICO_SDK_PATH${NC}"
fi

# Step 3: Create build directory
echo ""
echo "Creating build directory..."
mkdir -p build
cd build

# Step 4: Run CMake
echo ""
echo "Running CMake..."
cmake .. || {
    echo -e "${RED}ERROR: CMake configuration failed${NC}"
    exit 1
}
echo -e "${GREEN}✓ CMake configuration successful${NC}"

# Step 5: Build
echo ""
echo "Building firmware..."
make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4) || {
    echo -e "${RED}ERROR: Build failed${NC}"
    exit 1
}
echo -e "${GREEN}✓ Build successful${NC}"

# Step 6: Check output files
echo ""
echo "Verifying output files..."

if [ ! -f "rc_transmitter.uf2" ]; then
    echo -e "${RED}ERROR: rc_transmitter.uf2 not found${NC}"
    exit 1
fi

if [ ! -f "rc_transmitter.elf" ]; then
    echo -e "${RED}ERROR: rc_transmitter.elf not found${NC}"
    exit 1
fi

echo -e "${GREEN}✓ Output files verified${NC}"

# Step 7: Show file sizes
echo ""
echo "Firmware size information:"
ls -lh rc_transmitter.uf2 rc_transmitter.elf | awk '{print "  " $9 ": " $5}'

# Step 8: Show memory usage
echo ""
echo "Memory usage:"
arm-none-eabi-size rc_transmitter.elf || {
    echo -e "${YELLOW}WARNING: arm-none-eabi-size not found, skipping memory analysis${NC}"
}

# Step 9: Summary
echo ""
echo "========================================"
echo -e "${GREEN}BUILD SUCCESSFUL!${NC}"
echo "========================================"
echo ""
echo "Next steps:"
echo "  1. Hold BOOTSEL button on Pico 2"
echo "  2. Connect USB cable"
echo "  3. Copy build/rc_transmitter.uf2 to RPI-RP2 drive"
echo "  4. Device will reboot with new firmware"
echo ""
echo "To monitor console:"
echo "  macOS/Linux: screen /dev/tty.usbmodem* 115200"
echo "  Windows: Use PuTTY with COM port"
echo ""
echo "To test USB joystick:"
echo "  macOS: system_profiler SPUSBDataType | grep -A 10 EdgeTX"
echo "  Linux: jstest /dev/input/js0"
echo "  Windows: Control Panel > Game Controllers"
echo ""
echo "Documentation:"
echo "  - USB_QUICK_START.md for quick setup"
echo "  - USB_SIMULATOR_GUIDE.md for detailed guide"
echo "  - README.md for overview"
echo ""
echo "Happy flying! 🚀"
