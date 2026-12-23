// uses-cert: stamp-file GOLD DBF9-3C09-F33A-2993
/// @file
/// The clock of the module follows the run state of the DSP.

#include <gtest/gtest.h>

#include "bt_api/bt_dsp_clock_adapter.hpp"

namespace {

using bt1058::DspClock;

/// Run state the test switches.
// uses-cert: stamp GOLD ED05-3D14-7BE0-823C
class FakeRunState final : public dsp::IDspRunState {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 35BE-DD02-E643-004C
    bool running() const override { return runs; }

    /// Whether it says running.
    bool runs = false;
};

/// The clock is there only while the program runs.
// uses-cert: stamp GOLD 718A-34E2-5493-5E08
TEST(BtDspClockAdapter, FollowsTheRunState)
{
    FakeRunState run;
    const bt_api::BtDspClockAdapter clock{&run};
    EXPECT_EQ(clock.dspClock(), DspClock::Absent);
    run.runs = true;
    EXPECT_EQ(clock.dspClock(), DspClock::Running);
}

/// Without a run state there is no clock.
// uses-cert: stamp GOLD ED10-A1F5-EAF7-CB15
TEST(BtDspClockAdapter, IsAbsentWithoutARunState)
{
    const bt_api::BtDspClockAdapter clock{nullptr};
    EXPECT_EQ(clock.dspClock(), DspClock::Absent);
}

}  // namespace
