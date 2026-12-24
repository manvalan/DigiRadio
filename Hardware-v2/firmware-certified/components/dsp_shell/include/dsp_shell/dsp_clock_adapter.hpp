// uses-cert: stamp-file GOLD 28AC-4FFD-0069-5492
/// @file
/// Clock of the DSP code over the monotonic clock of the board.
#pragma once

#include "core/monotonic_clock.hpp"
#include "dsp/dsp_clock.hpp"

namespace dsp_shell {

/// Gives the board's instant in the DSP's own type. Any task may ask if the
/// board's clock allows it.
// uses-cert: stamp GOLD 2FCF-DFB4-9B3D-46DE
class DspClockAdapter final : public dsp::IDspClock {
public:
    /// The clock must outlive the object.
    // uses-cert: stamp GOLD 92B5-49E2-C8F6-0112
    explicit DspClockAdapter(const core::IMonotonicClock& clock) noexcept
        : clock_(clock) {}

    /// The instant now.
    [[nodiscard]] dsp::BootInstant now() const override;

private:
    const core::IMonotonicClock& clock_;
};

}  // namespace dsp_shell
