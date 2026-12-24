// uses-cert: stamp-file GOLD FD59-5C1C-FF7C-5105
/// @file
/// Host tests of the run-state query that any task may ask.

#include <chrono>

#include <gtest/gtest.h>

#include "dsp/dsp_service_constants.hpp"
#include "dsp/snapshot_run_state.hpp"
#include "fakes.hpp"

namespace {

/// The query over a status the test publishes.
// uses-cert: stamp GOLD 32D5-3998-4DFD-89A4
struct Bench {
    dsp::AudioSnapshot snapshot;
    dsp::fakes::FakeAnalogPower power;
    dsp::fakes::FakeDspClock clock;
    dsp::ProgramOriginTracker origin;
    dsp::SnapshotRunState state{snapshot, power, clock, origin};

    /// Publishes a status taken now.
    // uses-cert: stamp GOLD BAB0-CA74-E1C1-7102
    void publish(dsp::DspState where, dsp::CoreSeen core)
    {
        snapshot.publish({.state = where,
                          .core = {.seen = core},
                          .takenAt = clock.now()});
    }
};

}  // namespace

/// Nothing published yet: not running.
// uses-cert: stamp GOLD 5FEA-C730-7B15-0FE7
TEST(SnapshotRunState, IsFalseBeforeTheFirstStatus)
{
    const Bench bench;
    EXPECT_FALSE(bench.state.running());
}

/// Running needs a Running service with a core seen running.
// uses-cert: stamp GOLD 1FA5-6C8C-C719-1A18
TEST(SnapshotRunState, NeedsARunningServiceAndCore)
{
    Bench bench;
    bench.publish(dsp::DspState::Running, dsp::CoreSeen::Running);
    EXPECT_TRUE(bench.state.running());
    for (const dsp::CoreSeen core :
         {dsp::CoreSeen::Unknown, dsp::CoreSeen::Suspect,
          dsp::CoreSeen::Lost}) {
        bench.publish(dsp::DspState::Running, core);
        EXPECT_FALSE(bench.state.running());
    }
    bench.publish(dsp::DspState::Failed, dsp::CoreSeen::Running);
    EXPECT_FALSE(bench.state.running());
}

/// The supply is asked at the time of the query.
// uses-cert: stamp GOLD 2768-D59D-C906-B7F4
TEST(SnapshotRunState, IsFalseWithTheSupplyOff)
{
    Bench bench;
    bench.publish(dsp::DspState::Running, dsp::CoreSeen::Running);
    bench.power.switchOff();
    EXPECT_FALSE(bench.state.running());
}

/// The status of a task that stopped does not stay true.
// uses-cert: stamp GOLD CEA3-EBB4-D4AF-BA52
TEST(SnapshotRunState, IsFalseOnAStaleStatus)
{
    Bench bench;
    bench.publish(dsp::DspState::Running, dsp::CoreSeen::Running);
    bench.clock.advance(dsp::kSnapshotStale - std::chrono::milliseconds{1});
    EXPECT_TRUE(bench.state.running());
    bench.clock.advance(std::chrono::milliseconds{1});
    EXPECT_FALSE(bench.state.running());
}

/// A foreign program makes a running core no proof of the firmware's.
// uses-cert: stamp GOLD 6B2D-89D3-EC94-BAE1
TEST(SnapshotRunState, IsFalseWithAForeignProgram)
{
    Bench bench;
    bench.publish(dsp::DspState::Running, dsp::CoreSeen::Running);
    EXPECT_TRUE(bench.state.running());
    bench.origin.markForeign();
    EXPECT_FALSE(bench.state.running());
}
