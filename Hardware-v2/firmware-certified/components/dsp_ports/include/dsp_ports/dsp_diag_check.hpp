// uses-cert: stamp-file GOLD 6AC5-A1C6-F1CE-4AE9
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
/// firmware's program runs on a core seen running ("ok prog=" and the start
/// of its digest), Failed with the reason
/// otherwise, NotRun while the supply is off, the start has no verdict or
/// the chip is lent. That reading carries the instant of the status, which
/// the DSP task publishes at every period: the registry finds the pass of a
/// stalled task stale. Any task may ask: the bus is never used.
// uses-cert: stamp GOLD F7C1-21A1-35C0-BF28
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
