// uses-cert: stamp-file GOLD A3C5-79C4-8AC3-9AEB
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
};

}  // namespace dsp
