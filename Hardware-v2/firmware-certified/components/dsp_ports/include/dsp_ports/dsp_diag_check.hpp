// uses-cert: stamp-file GOLD B716-D1DF-231B-34C3
/// @file
/// The diag check of the DSP, answered from the published status.
#pragma once

#include <atomic>

#include "diag/diag_check.hpp"
#include "diag/reading_cell.hpp"
#include "dsp/analog_power.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/boot_instant.hpp"

namespace dsp_ports {

/// NotRun, "starting", until the start of the DSP reports, so that it can be
/// registered before any task runs. A program that does not parse makes it
/// Failed, "bad_program". Once watching it is Passed only while the
/// firmware's program runs on a core seen running, Failed with the reason
/// otherwise, NotRun while the supply is off, the start has no verdict or
/// the chip is lent. A pass says "enhancement_stale" instead of "ok" while a
/// chosen stereo or bass level could not be written. That reading carries
/// the instant of the status, which the DSP task publishes at every period:
/// the registry finds the pass of a stalled task stale. Any task may ask:
/// the bus is never used.
// uses-cert: stamp GOLD 455C-36FD-2A67-B961
class DspDiagCheck final : public diag::IDiagCheck {
public:
    /// Both must outlive the object.
    DspDiagCheck(const dsp::AudioSnapshot& snapshot,
                 const dsp::IAnalogPower& power) noexcept;

    /// From here on the check answers from the published status.
    void watch() noexcept;

    /// The program does not parse, found at this instant: the check fails
    /// for good. Not to be followed by watch().
    void reportBadProgram(dsp::BootInstant at);

    /// The verdict of the start, or on the status published last.
    [[nodiscard]] diag::Reading read() const override;

private:
    const dsp::AudioSnapshot& snapshot_;
    const dsp::IAnalogPower& power_;
    diag::ReadingCell start_;
    std::atomic<bool> watching_{false};
};

}  // namespace dsp_ports
