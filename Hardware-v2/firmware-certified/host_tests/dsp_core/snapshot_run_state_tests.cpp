// uses-cert: stamp-file GOLD 88A1-A997-CB25-2BCE
/// @file
/// Host tests of the run-state query that any task may ask.

#include <chrono>

#include <gtest/gtest.h>

#include "dsp/dsp_service_constants.hpp"
#include "dsp/snapshot_run_state.hpp"
#include "fakes.hpp"

namespace {

/// The query over a status the test publishes.
// uses-cert: stamp GOLD B50E-F764-5782-B9A4
struct Bench {
    dsp::AudioSnapshot snapshot;
    dsp::fakes::FakeAnalogPower power;
    dsp::fakes::FakeDspClock clock;
    dsp::ProgramOriginTracker origin;
    dsp::SnapshotRunState state{snapshot, power, clock, origin};

    /// Publishes a status taken now.
    // uses-cert: stamp GOLD 4D85-BE8C-2DC6-2FDE
    void publish(dsp::DspState where, dsp::CoreSeen core)
    {
        snapshot.publish({.state = where,
                          .core = {.seen = core},
                          .takenAt = clock.now()});
    }
};

}  // namespace

/// Nothing published yet: not running.
// uses-cert: stamp GOLD 5847-75A4-F607-A1E6
TEST(SnapshotRunState, IsFalseBeforeTheFirstStatus)
{
    const Bench bench;
    EXPECT_FALSE(bench.state.running());
}

/// Running needs a Running service with a core seen running.
// uses-cert: stamp GOLD 34B3-22F7-45A2-336A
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
// uses-cert: stamp GOLD F097-47D6-29F9-4ED5
TEST(SnapshotRunState, IsFalseWithTheSupplyOff)
{
    Bench bench;
    bench.publish(dsp::DspState::Running, dsp::CoreSeen::Running);
    bench.power.switchOff();
    EXPECT_FALSE(bench.state.running());
}

/// The status of a task that stopped does not stay true.
// uses-cert: stamp GOLD 709D-1170-C742-533D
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
// uses-cert: stamp GOLD 2BA6-F123-D03E-0EA5
TEST(SnapshotRunState, IsFalseWithAForeignProgram)
{
    Bench bench;
    bench.publish(dsp::DspState::Running, dsp::CoreSeen::Running);
    EXPECT_TRUE(bench.state.running());
    bench.origin.markForeign();
    EXPECT_FALSE(bench.state.running());
}
