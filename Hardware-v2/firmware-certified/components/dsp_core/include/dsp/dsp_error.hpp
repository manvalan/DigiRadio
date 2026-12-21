// uses-cert: stamp-file GOLD D49E-D3B1-743D-0080
/// @file
/// Failure causes of the ADAU1452 code.
#pragma once

#include <cstdint>

namespace dsp {

/// Why an ADAU1452 step did not succeed. A step that was not run counts as
/// failed, never as passed.
enum class DspError : std::uint8_t {
    Spi,
    NotPowered,
    Unhealthy,
    PllNoLock,
    CoreNotRunning,
    Download,
    BadArgument,
    Timeout,
    BadImage,
};

}  // namespace dsp
