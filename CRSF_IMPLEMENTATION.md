# CRSF/ExpressLRS Implementation for RP2350

## Overview

CRSF (Crossfire) is the protocol used by TBS Crossfire and ExpressLRS. It's **ideal for RP2350** because:

✅ **UART-based** - No precise timing like PPM
✅ **420kbps serial** - RP2350 UART handles this easily
✅ **Already extracted** - EdgeTX code in `edgetx_extracted/protocols/crossfire.cpp`
✅ **Modern & popular** - ExpressLRS is the most popular long-range system
✅ **No PIO needed** - Regular UART is sufficient

## CRSF Protocol Specs

### Serial Configuration
- **Baud Rate**: 420,000 bps
- **Format**: 8N1 (8 data bits, no parity, 1 stop bit)
- **Non-inverted** (unlike SBUS which is inverted)
- **Full duplex** (TX + RX for telemetry)

### Packet Structure
```
┌─────────┬────────┬──────────┬─────────────────┬─────┐
│ Address │ Length │   Type   │     Payload     │ CRC │
│ (1 byte)│(1 byte)│ (1 byte) │  (0-62 bytes)   │(1 B)│
└─────────┴────────┴──────────┴─────────────────┴─────┘
```

### Channel Frame (Type 0x16)
- **16 channels** in 22 bytes
- **11-bit resolution** per channel (0-2047)
- **Center**: 992 (0x3E0)
- **Range**: 172-1811 (aprox -100% to +100%)
- **Update rate**: 50Hz to 500Hz (configurable)

## Hardware Connection

### Basic Setup (No Telemetry)
```
RP2350              ExpressLRS Module
┌────────┐          ┌──────────────┐
│ GPIO 0 │─────────>│ RX (CRSF IN) │
│ (TX)   │          │              │
│        │          │ TX (CRSF OUT)│ (not connected)
│ GND    │─────────>│ GND          │
│ 5V     │─────────>│ 5V           │
└────────┘          └──────────────┘
```

### Full Setup (With Telemetry)
```
RP2350              ExpressLRS Module
┌────────┐          ┌──────────────┐
│ GPIO 0 │─────────>│ RX (CRSF IN) │
│ (TX)   │          │              │
│ GPIO 1 │<─────────│ TX (CRSF OUT)│
│ (RX)   │          │              │
│ GND    │─────────>│ GND          │
│ 5V     │─────────>│ 5V           │
└────────┘          └──────────────┘
```

## RP2350 Implementation

### Step 1: Update UART Driver

Edit `src/hal/rp2350_uart.c`:

```c
// CRSF-specific initialization
bool rp2350_uart_init_crsf(void) {
    // CRSF uses 420,000 baud, 8N1, non-inverted
    uart_init(UART_ID, 420000);

    gpio_set_function(UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_RX_PIN, GPIO_FUNC_UART);

    // 8 data bits, no parity, 1 stop bit
    uart_set_format(UART_ID, 8, 1, UART_PARITY_NONE);

    // Enable FIFO
    uart_set_fifo_enabled(UART_ID, true);

    return true;
}
```

### Step 2: Update Bridge Header

Add to `src/bridge/edgetx_bridge.h`:

```cpp
// CRSF definitions
#define UART_SYNC 0xC8
#define COMMAND_ID 0x32
#define PING_DEVICES_ID 0x28
#define SUBCOMMAND_CRSF 0x10
#define SUBCOMMAND_CRSF_BIND 0x01
#define COMMAND_MODEL_SELECT_ID 0x05

#define MODULE_ADDRESS 0xEE
#define RECEIVER_ADDRESS 0xEC
#define RADIO_ADDRESS 0xEA
#define BROADCAST_ADDRESS 0x00

#define CHANNELS_ID 0x16

// Telemetry stubs
#define TELEMETRY_STREAMING() false
#define NUM_MODULES 2

typedef uint32_t tmr10ms_t;

// Model header
struct ModelHeader {
    char name[16];
    uint8_t modelId[2];
};

// Update ModelData to include header
struct ModelData {
    ModelHeader header;
    // ... rest of fields
};

// CRC functions (already in edgetx_extracted/utils/crc.cpp)
extern uint8_t crc8(const uint8_t* ptr, uint32_t len);
extern uint8_t crc8_BA(const uint8_t* ptr, uint32_t len);
```

### Step 3: Update CMakeLists.txt

Add CRSF to protocol library:

```cmake
# EdgeTX protocol implementations
add_library(edgetx_protocols
    edgetx_extracted/protocols/ppm.cpp
    edgetx_extracted/protocols/sbus.cpp
    edgetx_extracted/protocols/crossfire.cpp  # ADD THIS
)
```

### Step 4: Create CRSF Integration

Create `src/core/crsf.cpp`:

```cpp
#include "crsf.h"
#include "../bridge/edgetx_bridge.h"
#include "../hal/rp2350_uart.h"

// From EdgeTX crossfire.cpp
extern uint8_t createCrossfireChannelsFrame(uint8_t moduleIdx,
                                           uint8_t* frame,
                                           int16_t* pulses);

void crsf_init(void) {
    rp2350_uart_init_crsf();
}

void crsf_send_channels(int16_t* channels, uint8_t num_channels) {
    uint8_t frame[64];

    // Create CRSF frame using EdgeTX code
    uint8_t frame_len = createCrossfireChannelsFrame(0, frame, channels);

    // Send via UART
    rp2350_uart_send_buffer(frame, frame_len);
}
```

### Step 5: Update Main Application

Edit `src/main.cpp`:

```cpp
#include "core/crsf.h"

// Add to protocol enum
typedef enum {
    PROTOCOL_PPM,
    PROTOCOL_SBUS,
    PROTOCOL_CRSF  // ADD THIS
} tx_protocol_t;

// Initialize
void system_init(void) {
    // ...
    if (current_protocol == PROTOCOL_CRSF) {
        printf("  - Initializing CRSF output... ");
        crsf_init();
        printf("OK\n");
    }
}

// Transmit function
void transmit_crsf(void) {
    // CRSF expects -1024 to +1024 range (EdgeTX format)
    // channelOutputs[] is already in this format
    crsf_send_channels(channelOutputs, NUM_CHANNELS);
}

// In main loop
if (current_protocol == PROTOCOL_CRSF) {
    transmit_crsf();
}
```

## PIO Enhancement (Optional)

While CRSF doesn't **need** PIO, you can use it for:

### 1. Precise Packet Timing

```pio
; CRSF packet pacer - ensures consistent 2ms spacing
.program crsf_pacer
    pull block              ; Wait for "send now" signal
    set x, 199              ; 2ms @ 100kHz = 200 cycles
delay:
    jmp x-- delay [99]      ; Delay loop
    irq 0                   ; Signal: ready for next packet
```

### 2. Inverted UART (if needed)

Some modules might need inverted signals:

```pio
.program uart_tx_inverted
    pull block
    set x, 7                ; 8 bits
    set pins, 0             ; Start bit (inverted = LOW)
bitloop:
    out pins, 1 [6]         ; Output bit (inverted)
    jmp x-- bitloop
    set pins, 1 [6]         ; Stop bit (inverted = HIGH)
```

### 3. Hardware CRC

```pio
; Compute CRC8 in hardware
.program crc8_hw
    pull block
    set y, 7                ; 8 bits
crc_loop:
    out x, 1                ; Get next bit
    ; XOR with polynomial 0xD5
    ; (simplified - full implementation needs lookup)
    jmp y-- crc_loop
    push                    ; Return CRC
```

## EdgeTX CRSF Functions Available

From `edgetx_extracted/protocols/crossfire.cpp`:

```cpp
// Channel data frame (main use)
uint8_t createCrossfireChannelsFrame(uint8_t moduleIdx,
                                     uint8_t* frame,
                                     int16_t* pulses);

// Bind command
uint8_t createCrossfireBindFrame(uint8_t moduleIdx, uint8_t* frame);

// Ping devices
uint8_t createCrossfirePingFrame(uint8_t moduleIdx, uint8_t* frame);

// Set model ID
uint8_t createCrossfireModelIDFrame(uint8_t moduleIdx, uint8_t* frame);
```

## Channel Mapping

EdgeTX → CRSF conversion:

```cpp
// EdgeTX format: -1024 to +1024
int16_t edgetx_value = channelOutputs[0];

// CRSF format: 172 to 1811 (center 992)
// Conversion done by EdgeTX code:
// crsf_value = 992 + (edgetx_value * 819) / 1024
```

## Telemetry (Advanced)

CRSF supports bidirectional telemetry:

```cpp
void crsf_process_telemetry(void) {
    uint8_t rx_buffer[64];
    uint8_t bytes_available = rp2350_uart_read_buffer(rx_buffer, 64);

    if (bytes_available > 0) {
        // Process telemetry frames
        // (EdgeTX has full telemetry parser)
        processCrossfireTelemetryData(0, rx_buffer, bytes_available);
    }
}
```

## Update Rates

CRSF supports multiple update rates:

| Rate | Period | Latency | Use Case |
|------|--------|---------|----------|
| 50Hz | 20ms | ~20ms | Long range |
| 150Hz | 6.67ms | ~7ms | Standard |
| 250Hz | 4ms | ~4ms | Racing |
| 500Hz | 2ms | ~2ms | Ultra low latency |

For RP2350, **150Hz is recommended** (6.67ms period):

```cpp
#define UPDATE_RATE_MS 7  // ~150Hz
```

## Testing with ExpressLRS

### 1. Flash ExpressLRS Receiver

Use ExpressLRS Configurator to flash your receiver.

### 2. Power Up

- Connect RP2350 TX (GPIO 0) to ExpressLRS RX
- Power both devices
- LED on receiver should blink (searching)

### 3. Bind

```cpp
// In your code, call once:
uint8_t bind_frame[16];
uint8_t len = createCrossfireBindFrame(0, bind_frame);
rp2350_uart_send_buffer(bind_frame, len);

// Receiver LED should turn solid
```

### 4. Verify

- Move sticks
- Receiver outputs should respond
- Check console: `Channels: CH1:992 CH2:992 CH3:992 CH4:992`

## Advantages of CRSF on RP2350

✅ **No PIO needed** - Standard UART works perfectly
✅ **High update rate** - Up to 500Hz (vs PPM's 50Hz)
✅ **More channels** - 16 channels (vs PPM's 8)
✅ **Better resolution** - 11-bit (vs PPM's ~10-bit)
✅ **Telemetry** - Bidirectional data
✅ **Modern ecosystem** - ExpressLRS is rapidly growing

## Comparison: PPM vs SBUS vs CRSF

| Feature | PPM | SBUS | CRSF |
|---------|-----|------|------|
| Channels | 8 | 16 | 16 |
| Resolution | ~10-bit | 11-bit | 11-bit |
| Update Rate | 50Hz | 70-100Hz | 50-500Hz |
| Latency | 20ms | 10-14ms | 2-20ms |
| Telemetry | No | Limited | Full |
| Hardware | PIO required | UART | UART |
| Popularity | Legacy | Common | Growing |
| **Best for RP2350** | ❌ Complex | ⭐ Good | ⭐⭐⭐ Excellent |

## Complete Example Code

Here's a minimal CRSF transmitter:

```cpp
// main.cpp
#include "pico/stdlib.h"
#include "hardware/uart.h"

#define CRSF_BAUDRATE 420000
#define NUM_CHANNELS 16

extern uint8_t createCrossfireChannelsFrame(uint8_t, uint8_t*, int16_t*);

int main() {
    stdio_init_all();

    // Init UART for CRSF
    uart_init(uart0, CRSF_BAUDRATE);
    gpio_set_function(0, GPIO_FUNC_UART);  // TX
    gpio_set_function(1, GPIO_FUNC_UART);  // RX
    uart_set_format(uart0, 8, 1, UART_PARITY_NONE);

    int16_t channels[NUM_CHANNELS];
    uint8_t frame[64];

    while (true) {
        // Read inputs (simplified)
        for (int i = 0; i < NUM_CHANNELS; i++) {
            channels[i] = 0;  // Center all channels
        }

        // Create CRSF frame (using EdgeTX code)
        uint8_t len = createCrossfireChannelsFrame(0, frame, channels);

        // Send
        uart_write_blocking(uart0, frame, len);

        sleep_ms(7);  // ~150Hz
    }
}
```

## Summary

**CRSF is the BEST protocol choice for RP2350** because:

1. ✅ Simple UART implementation (no complex PIO)
2. ✅ EdgeTX code already extracted
3. ✅ Modern, widely supported (ExpressLRS)
4. ✅ High performance (low latency, high rate)
5. ✅ Full telemetry support
6. ✅ Most popular long-range system

**Recommendation**: Implement CRSF as your primary protocol, keep PPM for legacy support.

---

**Next Steps**:
1. Update `CMakeLists.txt` to include `crossfire.cpp`
2. Add CRSF functions to `src/core/crsf.cpp`
3. Update `main.cpp` with CRSF protocol option
4. Test with ExpressLRS receiver
5. Enjoy modern, low-latency RC! 🚀
