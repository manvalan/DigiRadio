// uses-cert: stamp-file GOLD CA9C-3EE9-5A17-D4ED
/// @file
/// Per-board replacement of one register value of the DSP program.
#pragma once

#include <cstdint>

namespace dsp {

/// The loader sends `value` wherever the program writes the 2-byte register
/// at `address`; the value of the image never reaches the chip.
// uses-cert: stamp GOLD ACD5-3241-F839-8C01
struct RegisterOverride {
    /// Register address.
    std::uint16_t address;
    /// Value this board needs.
    std::uint16_t value;
};

}  // namespace dsp
