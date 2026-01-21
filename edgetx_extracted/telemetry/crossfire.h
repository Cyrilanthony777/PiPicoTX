/*
 * RP2350 RC Transmitter - CRSF Telemetry Stub
 *
 * This file provides minimal stubs for CRSF telemetry functions
 *
 * Copyright (C) 2025 RP2350 RC TX Project
 * Based on EdgeTX - Copyright (C) EdgeTX
 *
 * License: GPLv2
 */

#pragma once

#include <stdint.h>

// Telemetry stubs (not implemented for basic transmitter)
inline void processCrossfireTelemetryData(uint8_t data, uint8_t module) {}
inline void processCrossfireTelemetryFrame(uint8_t module, const uint8_t* frame, uint8_t len) {}
