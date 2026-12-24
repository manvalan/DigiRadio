// uses-cert: stamp-file GOLD 8F19-1A47-5791-9E2B
/// @file
/// Host tests of the profile sink, against a published status and against
/// the real DSP task.

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <optional>
#include <thread>
#include <type_traits>
#include <utility>
#include <variant>

#include "banded_profile.hpp"
#include "dsp/cell_read.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/sound_profile_sink_adapter.hpp"
#include "dsp_ports_test_constants.hpp"
#include "eq_test_constants.hpp"
#include "scripted_dsp.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"
#include "timed.hpp"

namespace {

namespace values = dsp_ports::test;
using Result = std::expected<void, svc::SinkError>;
using dsp_ports::SoundProfileSinkAdapter;
using dsp_ports::test::timed;
using svc::ProfiledSource;
using svc::SinkError;

// The sink knows the mailbox and the status only: it has no way to reach the
// selector, whose mutex its caller holds.
static_assert(std::is_constructible_v<SoundProfileSinkAdapter,
    dsp::AudioMailbox&, const dsp::AudioSnapshot&>);

/// The sink over a status the test publishes.
// uses-cert: stamp GOLD C354-E39D-6BEF-6B11
struct SinkBench {
    /// Publishes a running DSP.
    // uses-cert: stamp GOLD 3418-E89D-97F1-6AB7
    SinkBench() { publish(dsp::DspState::Running); }

    /// Publishes a status in this state.
    // uses-cert: stamp GOLD 77B7-840E-EF8E-87C1
    void publish(dsp::DspState state)
    {
        dsp::DspSnapshot status;
        status.state = state;
        snapshot.publish(status);
    }

    /// Applies the factory profile to the radio.
    // uses-cert: stamp GOLD 9DC0-1C43-3BB0-05D9
    Result apply()
    {
        return sink.apply(ProfiledSource::Fm, core::SoundProfile::factory());
    }

    /// Commands of the sink.
    dsp::AudioMailbox mailbox;
    /// Status the sink reads.
    dsp::AudioSnapshot snapshot;
    /// The sink under test.
    SoundProfileSinkAdapter sink{mailbox, snapshot};
};

/// The sink over the real task on a fake chip.
// uses-cert: stamp GOLD 36E3-A4EA-212A-D617
struct LiveSink : dsp::test::TaskBench {
    /// Applies the profile while the task runs.
    // uses-cert: stamp GOLD 8412-084B-45F4-D71F
    Result applied(const core::SoundProfile& profile)
    {
        std::jthread dspTask{values::runTask, std::ref(task)};
        return sink.apply(ProfiledSource::Bluetooth, profile);
    }

    /// The word the chip holds in a cell.
    // uses-cert: stamp GOLD 0044-8920-205D-2392
    std::int32_t held(std::uint16_t cell)
    {
        return dsp::readCellWord(board.bus, cell).value();
    }

    /// The sink over the task.
    SoundProfileSinkAdapter sink{mailbox, snapshot};
};

}  // namespace

/// A whole profile is one command.
// uses-cert: stamp GOLD 11D7-1BB1-796D-BBA6
TEST(SoundProfileSink, SendsOneCommand)
{
    SinkBench bench;
    values::ScriptedDsp chip{bench.mailbox};
    ASSERT_TRUE(bench.apply());
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), 1U);
    EXPECT_TRUE(std::holds_alternative<dsp::ApplySourceSound>(seen.front()));
}

/// The failure of the command reaches the caller.
// uses-cert: stamp GOLD D7BC-FBCC-53F9-E578
TEST(SoundProfileSink, PassesOnTheFailureOfTheCommand)
{
    for (const auto& [cause, failure] :
         {std::pair{dsp::DspError::NotPowered, SinkError::AnalogOff},
          std::pair{dsp::DspError::CoreNotRunning, SinkError::NotReady},
          std::pair{dsp::DspError::ReadbackMismatch, SinkError::Failed},
          std::pair{dsp::DspError::Unstable, SinkError::Rejected},
          std::pair{dsp::DspError::Unhealthy, SinkError::Failed}}) {
        SinkBench bench;
        values::ScriptedDsp chip{bench.mailbox, std::unexpected(cause)};
        EXPECT_EQ(bench.apply().error(), failure);
    }
}

/// Without the supply or a running DSP nothing is sent.
// uses-cert: stamp GOLD 9CAC-B154-49AA-ED7F
TEST(SoundProfileSink, SendsNothingToADspThatDoesNotRun)
{
    for (const auto& [state, failure] :
         {std::pair{dsp::DspState::AnalogOff, SinkError::AnalogOff},
          std::pair{dsp::DspState::Booting, SinkError::NotReady},
          std::pair{dsp::DspState::Loading, SinkError::NotReady},
          std::pair{dsp::DspState::Failed, SinkError::NotReady}}) {
        SinkBench bench;
        bench.publish(state);
        EXPECT_EQ(bench.apply().error(), failure);
        EXPECT_FALSE(bench.mailbox.takeNext());
    }
}

/// A DSP that leaves Running with the command queued abandons it as
/// unhealthy: the caller is told it is not ready.
// uses-cert: stamp GOLD 7189-4BBF-7DD5-EF96
TEST(SoundProfileSink, ADspThatStopsMeanwhileIsNotReady)
{
    SinkBench bench;
    std::jthread task{[&bench] {
        std::optional<dsp::AudioMailbox::Pending> next;
        while (!(next = bench.mailbox.takeNext())) {
            std::this_thread::yield();
        }
        bench.publish(dsp::DspState::Failed);
        bench.mailbox.complete(
            next->ticket, std::unexpected(dsp::DspError::Unhealthy));
    }};
    EXPECT_EQ(bench.apply().error(), SinkError::NotReady);
}

/// With no task to answer it gives up within the time the selector allows,
/// and the command is never carried out.
// uses-cert: stamp GOLD C29F-803F-4010-8E59
TEST(SoundProfileSink, AnswersInTimeWithoutATask)
{
    SinkBench bench;
    Result done;
    const auto took = timed([&] { done = bench.apply(); });
    EXPECT_EQ(done.error(), SinkError::Timeout);
    EXPECT_LT(took, dsp_ports::kProfileReplyBound);
    EXPECT_FALSE(bench.mailbox.takeNext());
}

/// A full mailbox fails at once.
// uses-cert: stamp GOLD B828-0D51-C3C0-9375
TEST(SoundProfileSink, FailsAtOnceWithAFullMailbox)
{
    SinkBench bench;
    while (bench.mailbox.submit(dsp::Mute{})) {
    }
    EXPECT_EQ(bench.apply().error(), SinkError::Failed);
}

/// On the real task the profile reaches the cells, within the time.
// uses-cert: stamp GOLD 5051-5103-D8FE-C696
TEST(SoundProfileSinkEndToEnd, WritesTheProfileInTime)
{
    LiveSink bench;
    bench.task.tick();
    Result done;
    const auto took =
        timed([&] { done = bench.applied(values::bandedProfile()); });
    ASSERT_TRUE(done);
    EXPECT_LT(took, dsp_ports::kProfileReplyBound);
    EXPECT_TRUE(
        bench.sound.features.desired().eq.at(values::kProfileBandStage));
    EXPECT_LT(bench.held(dsp::test::kTrimBtLeftCell), dsp::test::kUnityCell);
    EXPECT_EQ(bench.held(dsp::test::kTrimBtLeftCell),
              bench.held(dsp::test::kTrimBtRightCell));
}
