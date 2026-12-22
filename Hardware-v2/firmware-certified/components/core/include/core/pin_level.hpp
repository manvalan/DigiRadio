// uses-cert: stamp-file GOLD 695C-5921-51D2-7F3D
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
