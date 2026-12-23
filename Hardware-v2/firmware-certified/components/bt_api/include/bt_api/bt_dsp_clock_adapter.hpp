// uses-cert: stamp-file GOLD A008-583E-BD2F-35AB
/// @file
/// The audio clock of the module, as the run state of the DSP tells it.
#pragma once

#include "bt1058/bt_dsp_clock_view.hpp"
#include "dsp/run_state.hpp"

namespace bt_api {

/// Running only while the run state says that the program runs. Without a run
/// state, as with a program that does not parse, the clock is always Absent.
// uses-cert: stamp GOLD 2811-F198-F4FF-52EB
class BtDspClockAdapter final : public bt1058::IBtDspClockView {
public:
    /// The run state may be null; else it must outlive the object.
    // uses-cert: stamp GOLD 393D-D7E1-6805-D080
    explicit BtDspClockAdapter(const dsp::IDspRunState* run) noexcept
        : run_(run) {}

    /// The clock of now.
    [[nodiscard]] bt1058::DspClock dspClock() const override;

private:
    const dsp::IDspRunState* run_;
};

}  // namespace bt_api
