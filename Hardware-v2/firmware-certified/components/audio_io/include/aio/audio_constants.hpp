// uses-cert: stamp-file GOLD 1ECE-8337-F7B0-CBDE
/// @file
/// Format and timing values of the ESP32 I2S link. This file holds values
/// only, so that every number has one name.
#pragma once

#include <cstdint>

#include "aio/slot_width.hpp"
#include "core/quantity.hpp"

namespace aio {

/// Sample rate set by the ADAU codec that masters the bus.
constexpr core::Frequency<core::Hz> kI2sSampleRate{48000};
/// Width of one slot of the Philips I2S frame.
constexpr SlotWidth kI2sSlotWidth = SlotWidth::Bits32;
/// Slots in one frame: left and right.
constexpr std::uint8_t kI2sSlotCount = 2;
/// Longest wait of one read or write. Without the codec clock a slave
/// channel moves no data, so no wait may be endless.
constexpr core::Delay<core::ms> kI2sIoTimeout{100};

}  // namespace aio
