# EdgeTX Extracted Code

This directory contains code extracted from the EdgeTX RC firmware project for use in the RP2350 RC Transmitter.

## Source

**EdgeTX**: https://github.com/EdgeTX/edgetx
**Version**: Based on EdgeTX 2.9+
**License**: GNU General Public License v2.0

## Attribution

```
Copyright (C) EdgeTX

Based on code named:
  opentx - https://github.com/opentx/opentx
  th9x - http://code.google.com/p/th9x
  er9x - http://code.google.com/p/er9x
  gruvin9x - http://code.google.com/p/gruvin9x

License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
```

## Contents

### protocols/ (4 files)
**Purpose**: RF protocol implementations (PPM, SBUS)

| File | Lines | Purpose |
|------|-------|---------|
| `ppm.cpp` | ~250 | PPM pulse generation |
| `ppm.h` | ~30 | PPM interface |
| `sbus.cpp` | ~220 | SBUS packet encoding |
| `sbus.h` | ~30 | SBUS interface |

**Usage**: These provide proven, tested protocol encoding used by thousands of EdgeTX radios.

### mixer/ (5 files)
**Purpose**: Channel processing and expo curves

| File | Lines | Purpose |
|------|-------|---------|
| `mixer.cpp` | ~1400 | Channel mixing engine |
| `curves.cpp` | ~400 | Expo curve calculations |
| `curves.h` | ~50 | Curve definitions |
| `analogs.cpp` | ~100 | Analog input processing |
| `analogs.h` | ~60 | Analog definitions |

**Key function**: `expo(x, k)` applies exponential curves to inputs

### utils/ (8 files)
**Purpose**: Utility functions and helpers

| File | Lines | Purpose |
|------|-------|---------|
| `crc.cpp` | ~200 | CRC8/CRC16 calculations |
| `crc.h` | ~36 | CRC interface |
| `edgetx_helpers.h` | ~120 | **CRITICAL**: limit(), min(), max() |
| `maths.cpp` | ~200 | Math utilities |
| `switches.cpp` | ~400 | Switch logic |
| `switches.h` | ~60 | Switch definitions |
| `timers.cpp` | ~300 | Timer logic |
| `timers.h` | ~80 | Timer definitions |

**Most important**: `edgetx_helpers.h` - used everywhere in EdgeTX code

### types/ (4 files)
**Purpose**: Data structure definitions

| File | Lines | Purpose |
|------|-------|---------|
| `edgetx_types.h` | ~300 | Type definitions |
| `edgetx_constants.h` | ~150 | Constants |
| `definitions.h` | ~200 | General definitions |
| `dataconstants.h` | ~100 | Data constants |

**Note**: These are simplified from full EdgeTX - only includes what we need

### hal_interfaces/ (20 files)
**Purpose**: Hardware Abstraction Layer templates

**These are REFERENCE ONLY** - show how EdgeTX abstracts hardware

Key interfaces:
- `module_driver.h` - Protocol driver structure
- `serial_driver.h` - UART abstraction
- `timer_driver.h` - Timer abstraction
- `adc_driver.h` - ADC abstraction

**Usage**: Use as templates for RP2350 driver implementation

## Modifications from Original

1. **Simplified for RP2350**:
   - Removed LCD/GUI code
   - Removed Lua scripting
   - Removed Bluetooth
   - Removed complex telemetry

2. **Changed Includes**:
   - `#include "edgetx.h"` → `#include "bridge/edgetx_bridge.h"`
   - Removed STM32-specific includes

3. **Stubbed Functions**:
   - Module management functions
   - Storage functions
   - Mixer scheduler

## Integration with RP2350

### How EdgeTX Code is Used

```
┌──────────────────────────────────────────────┐
│           Your Application                   │
│           (src/main.cpp)                     │
└────────────────┬─────────────────────────────┘
                 │
        ┌────────┴────────┐
        │                 │
        ▼                 ▼
┌──────────────┐    ┌──────────────┐
│ EdgeTX       │    │ RP2350 HAL   │
│ Protocols    │    │ Drivers      │
│ (this dir)   │    │ (src/hal/)   │
└──────┬───────┘    └──────┬───────┘
       │                   │
       └────────┬──────────┘
                │
                ▼
        ┌──────────────┐
        │ Bridge Layer │
        │ (stubs)      │
        └──────────────┘
```

### Example: Using PPM Protocol

```cpp
#include "protocols/ppm.h"

// Set channel values
extern int16_t channelOutputs[8];
channelOutputs[0] = 512;  // 50%

// Call EdgeTX encoder
pulse_duration_t pulses[16];
auto pulse_ptr = pulses;
uint32_t num_pulses = setupPulsesPPMModule(0, pulse_ptr);

// Send to RP2350 PIO
rp2350_ppm_send_pulses(pulses, num_pulses);
```

## Files NOT Extracted (Why)

### Not Needed:
- **GUI code**: No LCD on our transmitter
- **Lua**: No scripting engine needed
- **Telemetry**: Basic TX only
- **Bluetooth**: Not using wireless config
- **Multi-module**: Using internal protocols only

### Too Complex:
- **Full mixer**: We use simplified channel mapping
- **Curves**: We extract just expo function
- **Flight modes**: Single mode only

### STM32-Specific:
- **HAL drivers**: Replaced with RP2350 drivers
- **DMA code**: RP2350 uses different approach
- **RTOS**: Using Pico SDK instead of FreeRTOS

## Reusability Rating

| Component | Reusability | Effort to Integrate |
|-----------|-------------|---------------------|
| PPM Protocol | ⭐⭐⭐⭐⭐ 95% | Low - just bridge stubs |
| SBUS Protocol | ⭐⭐⭐⭐⭐ 95% | Low - just bridge stubs |
| Expo Function | ⭐⭐⭐⭐⭐ 100% | None - use as-is |
| CRC Functions | ⭐⭐⭐⭐⭐ 100% | None - use as-is |
| Math Helpers | ⭐⭐⭐⭐⭐ 100% | None - use as-is |
| Curve Functions | ⭐⭐⭐⭐ 85% | Medium - simplify structs |
| Mixer Engine | ⭐⭐⭐ 70% | High - many dependencies |
| Analog Processing | ⭐⭐⭐⭐ 80% | Medium - adapt to RP2350 ADC |

## License Compliance

✅ **This extraction is GPL v2.0 compliant**

We properly:
1. Include full GPLv2 license text (see `/LICENSE`)
2. Attribute EdgeTX as source
3. Preserve all copyright notices
4. Provide complete source code
5. Document all modifications

## Further Reading

- See `/EDGETX_EXTRACTION_GUIDE.md` for detailed integration guide
- See `/README.md` for overall project documentation
- See EdgeTX source: https://github.com/EdgeTX/edgetx

## Credits

Massive thanks to the EdgeTX team for creating this amazing open-source firmware!

Without EdgeTX, implementing these protocols would take months instead of days.

---

**EdgeTX**: https://edgetx.org
**OpenTX**: https://www.open-tx.org
**This project**: Licensed under GPLv2
