// uses-cert: stamp-file GOLD 3AC6-AC41-810C-C437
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
    OptionMismatch,
    Busy,
    /// A command was in progress when its waiter gave up. Timeout on a
    /// command instead means it was cancelled and never carried out.
    OutcomeUnknown,
};

}  // namespace dsp
