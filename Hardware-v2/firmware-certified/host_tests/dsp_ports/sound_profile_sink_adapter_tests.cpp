// uses-cert: stamp-file GOLD D414-AAFE-4EEB-E72F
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

#include "dsp/cell_read.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/sound_profile_sink_adapter.hpp"
#include "dsp_ports_test_constants.hpp"
#include "eq_test_constants.hpp"
#include "scripted_dsp.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

namespace {

namespace values = dsp_ports::test;
using Result = std::expected<void, svc::SinkError>;
using dsp_ports::SoundProfileSinkAdapter;
using svc::ProfiledSource;
using svc::SinkError;

// The sink knows the mailbox and the status only: it has no way to reach the
// selector, whose mutex its caller holds.
static_assert(std::is_constructible_v<SoundProfileSinkAdapter,
    dsp::AudioMailbox&, const dsp::AudioSnapshot&>);

/// The sink over a status the test publishes.
// uses-cert: stamp GOLD 2281-1937-DB79-B9A4
struct SinkBench {
    /// Publishes a running DSP.
    // uses-cert: stamp GOLD EA10-6F7B-8480-2CEF
    SinkBench() { publish(dsp::DspState::Running); }

    /// Publishes a status in this state.
    // uses-cert: stamp GOLD B358-0320-1BFE-FDE1
    void publish(dsp::DspState state)
    {
        dsp::DspSnapshot status;
        status.state = state;
        snapshot.publish(status);
    }

    /// Applies the factory profile to the radio.
    // uses-cert: stamp GOLD E548-3198-1C3C-D9E7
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

/// How long the call took.
template <typename Call>
// uses-cert: stamp GOLD BCE4-F8BD-3DD7-CF9E
std::chrono::steady_clock::duration timed(Call call)
{
    const auto start = std::chrono::steady_clock::now();
    call();
    return std::chrono::steady_clock::now() - start;
}

/// A profile with a band in one stage, softer than the calibration.
// uses-cert: stamp GOLD 72A8-7FB5-5D55-24DB
core::SoundProfile bluetoothProfile()
{
    const core::EqBand band{
        core::EqFrequency::make(values::kProfileHz).value(),
        core::QFactor::make(values::kProfileQ).value(),
        core::EqGain::make(values::kProfileGain).value()};
    return core::SoundProfile::factory()
        .withLevel(core::TrimGain::make(values::kSourceLevel).value())
        .withStage(
            core::EqStageIndex::make(values::kProfileBandStage).value(), band)
        .value();
}

/// The sink over the real task on a fake chip.
// uses-cert: stamp GOLD 8D7B-D83E-FBE9-3735
struct LiveSink : dsp::test::TaskBench {
    /// Applies the profile while the task runs.
    // uses-cert: stamp GOLD 435B-0203-28CC-6A5F
    Result applied(const core::SoundProfile& profile)
    {
        std::jthread dspTask{values::runTask, std::ref(task)};
        return sink.apply(ProfiledSource::Bluetooth, profile);
    }

    /// The word the chip holds in a cell.
    // uses-cert: stamp GOLD 2AFF-DAC1-9FCC-5DA4
    std::int32_t held(std::uint16_t cell)
    {
        return dsp::readCellWord(board.bus, cell).value();
    }

    /// The sink over the task.
    SoundProfileSinkAdapter sink{mailbox, snapshot};
};

}  // namespace

/// A whole profile is one command.
// uses-cert: stamp GOLD CD04-505F-6399-7B83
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
// uses-cert: stamp GOLD E2B0-52A6-9F53-76F3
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
// uses-cert: stamp GOLD 5AEB-B537-669C-590E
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
// uses-cert: stamp GOLD DDC8-C31E-6FB7-FF7E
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
// uses-cert: stamp GOLD 719F-394F-D143-8DD2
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
// uses-cert: stamp GOLD AF13-DB9E-4318-8845
TEST(SoundProfileSink, FailsAtOnceWithAFullMailbox)
{
    SinkBench bench;
    while (bench.mailbox.submit(dsp::Mute{})) {
    }
    EXPECT_EQ(bench.apply().error(), SinkError::Failed);
}

/// On the real task the profile reaches the cells, within the time.
// uses-cert: stamp GOLD 81E7-4774-9267-6415
TEST(SoundProfileSinkEndToEnd, WritesTheProfileInTime)
{
    LiveSink bench;
    bench.task.tick();
    Result done;
    const auto took =
        timed([&] { done = bench.applied(bluetoothProfile()); });
    ASSERT_TRUE(done);
    EXPECT_LT(took, dsp_ports::kProfileReplyBound);
    EXPECT_TRUE(
        bench.sound.features.desired().eq.at(values::kProfileBandStage));
    EXPECT_LT(bench.held(dsp::test::kTrimBtLeftCell), dsp::test::kUnityCell);
    EXPECT_EQ(bench.held(dsp::test::kTrimBtLeftCell),
              bench.held(dsp::test::kTrimBtRightCell));
}
