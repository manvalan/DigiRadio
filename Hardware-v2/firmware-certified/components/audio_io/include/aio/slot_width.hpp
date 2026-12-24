// uses-cert: stamp-file GOLD 87D2-EBF8-C11C-EB5F
/// @file
/// Width of one slot of the I2S frame.
#pragma once

#include <cstdint>

namespace aio {

/// Widths of a slot that the link knows.
enum class SlotWidth : std::uint8_t {
    /// Slots of 32 bits.
    Bits32,
};

}  // namespace aio
