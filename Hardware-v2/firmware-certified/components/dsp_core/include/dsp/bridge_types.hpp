// uses-cert: stamp-file GOLD 1C03-493F-915B-0340
/// @file
/// Named states of the SigmaStudio+ bridge.
#pragma once

#include <cstdint>

namespace dsp {

/// What an open bridge may write. The command that opens it fixes it.
enum class BridgeScope : std::uint8_t {
    /// Reads, data memory and safeload: no program can be loaded.
    Parameters,
    /// A whole download: registers and program memory too.
    Program,
};

}  // namespace dsp
