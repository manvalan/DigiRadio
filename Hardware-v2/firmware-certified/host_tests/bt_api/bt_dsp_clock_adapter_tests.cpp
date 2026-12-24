// uses-cert: stamp-file GOLD 9F1A-9698-5892-E32B
/// @file
/// The clock of the module follows the run state of the DSP.

#include <gtest/gtest.h>

#include "bt_api/bt_dsp_clock_adapter.hpp"

namespace {

using bt1058::DspClock;

/// Run state the test switches.
// uses-cert: stamp GOLD 0067-C3BE-0BF1-BA5E
class FakeRunState final : public dsp::IDspRunState {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 95D0-49A9-08E9-C6F7
    bool running() const override { return runs; }

    /// Whether it says running.
    bool runs = false;
};

/// The clock is there only while the program runs.
// uses-cert: stamp GOLD AAD7-2001-9944-5CEF
TEST(BtDspClockAdapter, FollowsTheRunState)
{
    FakeRunState run;
    const bt_api::BtDspClockAdapter clock{&run};
    EXPECT_EQ(clock.dspClock(), DspClock::Absent);
    run.runs = true;
    EXPECT_EQ(clock.dspClock(), DspClock::Running);
}

/// Without a run state there is no clock.
// uses-cert: stamp GOLD D8C1-D00F-4F2E-AAF2
TEST(BtDspClockAdapter, IsAbsentWithoutARunState)
{
    const bt_api::BtDspClockAdapter clock{nullptr};
    EXPECT_EQ(clock.dspClock(), DspClock::Absent);
}

}  // namespace
