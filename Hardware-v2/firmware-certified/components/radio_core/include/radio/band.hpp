// uses-cert: stamp-file GOLD B4B8-090C-62D0-94A5
/// @file
/// The two bands of the tuner, each with its own application image.
#pragma once

#include <cstdint>

namespace radio {

/// Band the chip runs.
enum class Band : std::uint8_t {
    /// FM broadcast.
    Fm,
    /// DAB Band III.
    Dab,
};

}  // namespace radio
