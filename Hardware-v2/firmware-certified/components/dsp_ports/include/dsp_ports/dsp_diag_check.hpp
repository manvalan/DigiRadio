// uses-cert: stamp-file GOLD 54E8-A39F-7C35-64A9
/// @file
/// The diag check of the DSP, answered from the published status.
#pragma once

#include "diag/diag_check.hpp"
#include "dsp/analog_power.hpp"
#include "dsp/audio_snapshot.hpp"

namespace dsp_ports {

/// Passed only while the firmware's program runs on a core seen running,
/// Failed with the reason otherwise, NotRun while the supply is off, the
/// start has no verdict or the chip is lent. The reading carries the instant
/// of the status, which the DSP task publishes at every period: the registry
/// finds the pass of a stalled task stale. Any task may ask: the bus is
/// never used.
// uses-cert: stamp GOLD 5DD1-1F26-1B43-A8FE
class DspDiagCheck final : public diag::IDiagCheck {
public:
    /// Both must outlive the object.
    // uses-cert: stamp GOLD 1E4E-9B7F-1213-E638
    DspDiagCheck(const dsp::AudioSnapshot& snapshot,
                 const dsp::IAnalogPower& power) noexcept
        : snapshot_(snapshot), power_(power)
    {
    }

    /// The verdict on the status published last.
    [[nodiscard]] diag::Reading read() const override;

private:
    const dsp::AudioSnapshot& snapshot_;
    const dsp::IAnalogPower& power_;
};

}  // namespace dsp_ports
