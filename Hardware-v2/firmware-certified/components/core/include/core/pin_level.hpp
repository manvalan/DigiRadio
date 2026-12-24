// uses-cert: stamp-file GOLD 3935-5FEF-D288-29B7
/// @file
/// Logic level of a pin.
#pragma once

#include <cstdint>

namespace core {

/// What a pin is driven to, or reads as.
enum class PinLevel : std::uint8_t {
    /// Logic zero.
    Low,
    /// Logic one.
    High
};

}  // namespace core
