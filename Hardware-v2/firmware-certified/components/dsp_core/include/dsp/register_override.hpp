// uses-cert: stamp-file GOLD DB6F-A863-B4AE-85C9
/// @file
/// Per-board replacement of one register value of the DSP program.
#pragma once

#include <cstdint>

namespace dsp {

/// The loader sends `value` wherever the program writes the 2-byte register
/// at `address`; the value of the image never reaches the chip.
// uses-cert: stamp GOLD 9307-01EC-70F9-83A3
struct RegisterOverride {
    /// Register address.
    std::uint16_t address;
    /// Value this board needs.
    std::uint16_t value;
};

}  // namespace dsp
