// uses-cert: stamp-file GOLD 2D5B-4392-7CAE-2CB4
/// @file
/// The audio clock of the module, as the run state of the DSP tells it.
#pragma once

#include "bt1058/bt_dsp_clock_view.hpp"
#include "dsp/run_state.hpp"

namespace bt_api {

/// Running only while the run state says that the program runs. Without a run
/// state, as with a program that does not parse, the clock is always Absent.
// uses-cert: stamp GOLD 37E9-FA2D-0EEA-A924
class BtDspClockAdapter final : public bt1058::IBtDspClockView {
public:
    /// The run state may be null; else it must outlive the object.
    // uses-cert: stamp GOLD 129F-93C9-2FD8-D31E
    explicit BtDspClockAdapter(const dsp::IDspRunState* run) noexcept
        : run_(run) {}

    /// The clock of now.
    [[nodiscard]] bt1058::DspClock dspClock() const override;

private:
    const dsp::IDspRunState* run_;
};

}  // namespace bt_api
