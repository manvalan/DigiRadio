// uses-cert: stamp-file GOLD 9390-0B32-84DD-A629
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
    /// The filter would be unstable once rounded to the cells' words.
    Unstable,
    /// The cells do not hold what was just written to them.
    ReadbackMismatch,
    /// The program on the chip is not the firmware's: its cells are unknown.
    ForeignProgram,
    /// The sound is held: the command would open or raise it, so it was not
    /// carried out. One value for each HoldReason.
    HeldStopping,
    HeldSleepFade,
    HeldDspDownload,
    HeldOta,
    HeldRestart,
    HeldStandby,
};

}  // namespace dsp
