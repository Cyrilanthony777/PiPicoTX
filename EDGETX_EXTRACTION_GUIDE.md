# EdgeTX Code Extraction Guide

This document explains which EdgeTX files were extracted, how they're used, and how to integrate them with RP2350.

## Extracted Files Summary

### Category 1: RF Protocols (4 files)
**Location**: `edgetx_extracted/protocols/`

| File | Source | Purpose | Modifications Needed |
|------|--------|---------|---------------------|
| `ppm.cpp` | `src/pulses/ppm.cpp` | PPM pulse encoding | Change includes, stub module functions |
| `ppm.h` | `src/pulses/ppm.h` | PPM interface | None |
| `sbus.cpp` | `src/pulses/sbus.cpp` | SBUS packet encoding | Change includes, stub module functions |
| `sbus.h` | `src/pulses/sbus.h` | SBUS interface | None |

**What they do**: Encode channel data into RF protocol format (PPM timings or SBUS packets)

**How RP2350 uses them**:
1. Call `setupPulsesPPM()` with channel data
2. Get back pulse timings
3. Send timings to PIO for physical output

### Category 2: Mixer & Curves (5 files)
**Location**: `edgetx_extracted/mixer/`

| File | Source | Purpose | Usage |
|------|--------|---------|-------|
| `mixer.cpp` | `src/mixer.cpp` | Channel mixing engine | Extract `expo()` function |
| `curves.cpp` | `src/curves.cpp` | Curve interpolation | Extract curve application |
| `curves.h` | `src/curves.h` | Curve definitions | Reference |
| `analogs.cpp` | `src/analogs.cpp` | Analog input processing | Extract calibration logic |
| `analogs.h` | `src/analogs.h` | Analog definitions | Reference |

**What they do**: Apply expo curves, mixing, and calibration to raw stick inputs

**How RP2350 uses them**:
- `expo(value, 30)` applies 30% exponential curve to stick input
- Makes center more sensitive, ends less sensitive

### Category 3: Utilities (7 files)
**Location**: `edgetx_extracted/utils/`

| File | Source | Purpose | Reusability |
|------|--------|---------|-------------|
| `crc.cpp` | `src/crc.cpp` | CRC8/CRC16 calculation | 100% - use as-is |
| `crc.h` | `src/crc.h` | CRC interface | 100% |
| `edgetx_helpers.h` | `src/edgetx_helpers.h` | `limit()`, `min()`, `max()` | 100% - CRITICAL |
| `maths.cpp` | `src/maths.cpp` | Math utilities | 80% |
| `switches.cpp` | `src/switches.cpp` | Switch logic | 70% |
| `switches.h` | `src/switches.h` | Switch definitions | 80% |
| `timers.cpp` | `src/timers.cpp` | Timer logic | 60% |

**What they do**: Provide helper functions needed by protocol and mixer code

**Critical file**: `edgetx_helpers.h` - contains `limit()` template used EVERYWHERE

### Category 4: Types & Constants (4 files)
**Location**: `edgetx_extracted/types/`

| File | Source | Purpose |
|------|--------|---------|
| `edgetx_types.h` | `src/edgetx_types.h` | Type definitions |
| `edgetx_constants.h` | `src/edgetx_constants.h` | Constants |
| `definitions.h` | `src/definitions.h` | General definitions |
| `dataconstants.h` | `src/dataconstants.h` | Data constants |

**What they do**: Define data structures, constants, and types

**Modification needed**: Simplify structs to remove unused fields

### Category 5: HAL Interfaces (12 files)
**Location**: `edgetx_extracted/hal_interfaces/`

These are **reference templates** - NOT used directly. They show:
- What functions the protocol code expects
- How to structure your RP2350 drivers

**Key interfaces**:
- `module_driver.h` - How protocol drivers are structured
- `serial_driver.h` - UART abstraction pattern
- `timer_driver.h` - Timer abstraction pattern
- `adc_driver.h` - ADC abstraction pattern

## Integration Architecture

```
┌─────────────────────────────────────────────────────┐
│                 Your Application                    │
│               (src/main.cpp)                        │
└─────────────────┬───────────────────────────────────┘
                  │
         ┌────────┴────────┐
         │                 │
         ▼                 ▼
┌─────────────────┐  ┌─────────────────┐
│  Edge TX         │  │  RP2350 HAL    │
│  Protocols       │  │  Drivers       │
│  (extracted)     │  │  (custom)      │
└────────┬─────────┘  └────────┬───────┘
         │                     │
         │    ┌───────────────┐│
         └────► Bridge Layer  ◄┘
              │ (stubs)       │
              └───────────────┘
```

## How to Use Extracted Files

### 1. PPM Protocol Example

```cpp
// In your RP2350 code:
#include "edgetx_extracted/protocols/ppm.h"

// Prepare channel data (EdgeTX format: -1024 to +1024)
extern int16_t channelOutputs[8];
channelOutputs[0] = 512;   // 50% right
channelOutputs[1] = -512;  // 50% down
// ... set other channels

// Call EdgeTX PPM encoder
pulse_duration_t pulses[16];
auto pulse_ptr = pulses;
setupPulsesPPMModule(0, pulse_ptr);  // Module 0

// Now pulses[] contains timing values
// Send to PIO:
rp2350_ppm_send_pulses(pulses, num_pulses);
```

### 2. SBUS Protocol Example

```cpp
#include "edgetx_extracted/protocols/sbus.h"

// Prepare channel data (same as PPM)
// ...

// Call EdgeTX SBUS encoder
uint8_t sbus_packet[25];
auto packet_ptr = sbus_packet;
setupPulsesSbus(0, packet_ptr);

// Send via UART:
rp2350_uart_send_buffer(sbus_packet, 25);
```

### 3. Expo Curve Example

```cpp
// In your channel processing:
int16_t raw_stick = adc_read();  // 0-4095
int16_t centered = (raw_stick - 2048) * 2;  // Convert to -2048 to +2048

// Apply expo using EdgeTX function
int16_t expo_value = expo(centered, 30);  // 30% expo

// Result: more sensitive in center, less at ends
```

## Required Bridge Layer

The bridge layer (`src/bridge/`) provides:

### 1. Global Variables

EdgeTX code expects these globals:

```cpp
ModelData g_model;             // Model configuration
int16_t channelOutputs[8];     // Channel data
```

### 2. Stub Functions

Functions EdgeTX calls but we don't need:

```cpp
void storageDirty(uint8_t) {}  // Storage notification
void mixerTaskStop() {}        // Mixer control
void mixerTaskStart() {}       // Mixer control
```

### 3. Macros & Constants

```cpp
#define MAX_OUTPUT_CHANNELS 8
#define RESX 1024
#define PPM_CENTER 1500
```

## Compilation Flow

### 1. EdgeTX Code Compiles Against Bridge

```
ppm.cpp  ──┐
           ├──► Uses bridge/edgetx_bridge.h
sbus.cpp ──┘    (provides stubs & globals)
```

### 2. Your Code Uses Protocols

```
main.cpp ──► protocols/ppm.h
           └──► protocols/sbus.h
```

### 3. CMake Links Everything

```cmake
add_library(edgetx_protocols ppm.cpp sbus.cpp)
add_library(edgetx_bridge stubs.cpp)
add_executable(rc_tx main.cpp)
target_link_libraries(rc_tx edgetx_protocols edgetx_bridge)
```

## Modification Checklist

When adapting EdgeTX files:

- [ ] Change `#include "edgetx.h"` to `#include "bridge/edgetx_bridge.h"`
- [ ] Remove LCD-related code (`#if defined(COLORLCD)` blocks)
- [ ] Remove Lua code (`#if defined(LUA)` blocks)
- [ ] Simplify data structures (remove unused fields)
- [ ] Keep protocol encoding logic intact
- [ ] Keep CRC/math functions intact

## Testing Extracted Code

### 1. Verify PPM Output

```cpp
// Test: Center sticks should give 1500µs
channelOutputs[0] = 0;  // Center
setupPulsesPPMModule(0, pulses);
// Check: pulses[0] should be ~3000 (1500µs * 2)
```

### 2. Verify SBUS Packet

```cpp
// Test: SBUS packet should be 25 bytes
setupPulsesSbus(0, packet);
assert(packet - start == 25);
assert(packet[0] == 0x0F);  // Start byte
assert(packet[24] == 0x00); // End byte
```

### 3. Verify Expo

```cpp
// Test: Center should stay center
assert(expo(0, 30) == 0);

// Test: Full deflection unchanged
assert(expo(1024, 30) == 1024);
assert(expo(-1024, 30) == -1024);
```

## Troubleshooting

### "Undefined reference to channelOutputs"
**Fix**: Add `extern int16_t channelOutputs[8];` to bridge header

### "error: 'g_model' was not declared"
**Fix**: Add `extern ModelData g_model;` to bridge header

### "PROTOCOL_CHANNELS_PPM undeclared"
**Fix**: Include protocol enum in bridge header

### PPM pulses are wrong
**Check**:
1. `channelOutputs[]` range is -1024 to +1024
2. `PPM_CENTER` is defined as 1500
3. PIO clock divider matches expected timing

## File Dependencies

```
ppm.cpp depends on:
├── edgetx_helpers.h (limit, min, max)
├── module_port.h (interface definition)
├── g_model (global variable)
└── channelOutputs[] (global array)

sbus.cpp depends on:
├── edgetx_helpers.h (limit)
├── crc.h (checksum)
├── g_model (global variable)
└── channelOutputs[] (global array)

mixer.cpp depends on:
├── curves.cpp (expo function)
├── edgetx_helpers.h (limit, min, max)
└── maths.cpp (divRoundClosest)
```

## Performance Notes

### Memory Usage (RP2350)
- EdgeTX protocols: ~8KB code
- EdgeTX mixer: ~12KB code
- Bridge layer: ~1KB code
- **Total overhead**: ~21KB (trivial on 264KB RP2350)

### CPU Usage
- PPM encoding: <100µs per frame
- SBUS encoding: <200µs per packet
- Expo calculation: <50µs per channel
- **Total per cycle**: <1ms (plenty of headroom)

## Conclusion

The EdgeTX extraction gives you:
- **Proven protocol implementations** (tested on thousands of radios)
- **Precise timing and encoding** (no need to reinvent)
- **Clean abstraction** (via bridge layer)
- **Small footprint** (~25KB code)

You provide:
- **Hardware drivers** (ADC, UART, PIO for RP2350)
- **Application logic** (how inputs map to channels)
- **Minimal stubs** (bridge layer)

Result: Working RC transmitter in days, not months!
