// uses-cert: stamp-file GOLD E5A2-32D1-5F95-2051
/// @file
/// Clock of the DSP code over the monotonic clock of the board.
#pragma once

#include "core/monotonic_clock.hpp"
#include "dsp/dsp_clock.hpp"

namespace dsp_shell {

/// Gives the board's instant in the DSP's own type. Any task may ask if the
/// board's clock allows it.
// uses-cert: stamp GOLD 5B5E-95A4-99D3-A612
class DspClockAdapter final : public dsp::IDspClock {
public:
    /// The clock must outlive the object.
    // uses-cert: stamp GOLD 1BDD-D9CE-FE87-33D0
    explicit DspClockAdapter(const core::IMonotonicClock& clock) noexcept
        : clock_(clock) {}

    /// The instant now.
    [[nodiscard]] dsp::BootInstant now() const override;

private:
    const core::IMonotonicClock& clock_;
};

}  // namespace dsp_shell
