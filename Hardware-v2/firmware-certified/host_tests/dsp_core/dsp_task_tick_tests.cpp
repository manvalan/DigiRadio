// uses-cert: stamp-file GOLD 4E3A-61DF-7D0C-73F3
/// @file
/// Host tests of one tick of the DSP task: service step, one mailbox command
/// and the published snapshot.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "dsp/dsp_task_tick.hpp"
#include "dsp/safeload.hpp"
#include "dsp_test_constants.hpp"
#include "safeload_log.hpp"
#include "service_bench.hpp"

namespace {

using dsp::test::kNoWait;
using State = dsp::DspState;

/// The service with its controls, mailbox, snapshot and tick.
// uses-cert: stamp GOLD C724-CE41-A8A3-191A
struct TaskBench : dsp::test::Bench {
    // uses-cert: stamp GOLD 3369-FAC4-0B2C-53B9
    TaskBench()
    {
        preload(dsp::test::kMasterVolLeftCell, dsp::test::kStartWord);
        preload(dsp::test::kMasterVolRightCell, dsp::test::kStartWord);
        preload(dsp::test::kSourceMuteLeftCell, dsp::test::kUnityCell);
        preload(dsp::test::kSourceMuteRightCell, dsp::test::kUnityCell);
    }

    /// Puts one word in a cell of the chip.
    // uses-cert: stamp GOLD 21C0-3401-C017-7E60
    void preload(std::uint16_t cell, std::int32_t word)
    {
        const auto bytes = dsp::cellBytes(word);
        board.bus.preload(cell, {bytes.begin(), bytes.end()});
    }

    /// Controls over the service.
    dsp::AudioControls controls{{board.bus, board.delay, service}};
    /// Commands of the other tasks.
    dsp::AudioMailbox mailbox;
    /// Published status.
    dsp::AudioSnapshot snapshot;
    /// The tick under test.
    dsp::DspTaskTick task{{service, controls, mailbox, snapshot}};
};

/// The answer a command already has.
// uses-cert: stamp GOLD 1874-142D-F1CA-9891
std::expected<void, dsp::DspError> answerOf(
    TaskBench& bench, dsp::AudioMailbox::Ticket ticket)
{
    return bench.mailbox.awaitResult(ticket, kNoWait);
}

}  // namespace

/// Before the first tick the snapshot says off and knows no audio.
// uses-cert: stamp GOLD 3D40-95FC-1A00-1060
TEST(DspTaskTick, SnapshotStartsUnknown)
{
    TaskBench bench;
    const auto seen = bench.snapshot.latest();
    EXPECT_EQ(seen.state, State::AnalogOff);
    ASSERT_FALSE(seen.audio);
    EXPECT_EQ(seen.audio.error(), dsp::DspError::NotPowered);
}

/// Supply off: every command is refused at once and the bus stays quiet.
// uses-cert: stamp GOLD F9D5-64C8-83D6-5A98
TEST(DspTaskTick, RefusesAllCommandsWithoutSupply)
{
    TaskBench bench;
    bench.board.power.switchOff();
    const auto mute = bench.mailbox.submit(dsp::Mute{}).value();
    const auto unmute = bench.mailbox.submit(dsp::Unmute{}).value();
    bench.task.tick();
    EXPECT_EQ(answerOf(bench, mute).error(), dsp::DspError::NotPowered);
    EXPECT_EQ(answerOf(bench, unmute).error(), dsp::DspError::NotPowered);
    EXPECT_EQ(bench.board.log, dsp::fakes::CallLog{"pins.releaseAll"});
}

/// A failed bring-up refuses commands and publishes its cause.
// uses-cert: stamp GOLD F256-D2B6-E1A2-88EF
TEST(DspTaskTick, RefusesCommandsAfterAFailedStart)
{
    TaskBench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.task.tick();
    const auto actions = bench.board.log.size();
    const auto ticket = bench.mailbox.submit(dsp::Mute{}).value();
    bench.task.tick();
    EXPECT_EQ(answerOf(bench, ticket).error(), dsp::DspError::Unhealthy);
    EXPECT_EQ(bench.board.log.size(), actions);
    const auto seen = bench.snapshot.latest();
    EXPECT_EQ(seen.state, State::Failed);
    EXPECT_EQ(seen.lastError, dsp::DspError::PllNoLock);
    EXPECT_EQ(seen.audio.error(), dsp::DspError::CoreNotRunning);
}

/// A command taken and never completed is answered once the service no
/// longer runs, so its slot does not stay taken.
// uses-cert: stamp GOLD C5AA-67ED-9569-613E
TEST(DspTaskTick, AnswersATakenCommandWhenTheSupplyGoes)
{
    TaskBench bench;
    bench.task.tick();
    const auto ticket = bench.mailbox.submit(dsp::Mute{}).value();
    ASSERT_TRUE(bench.mailbox.takeNext());
    bench.board.power.switchOff();
    bench.task.tick();
    EXPECT_EQ(answerOf(bench, ticket).error(), dsp::DspError::NotPowered);
}

/// Running: the snapshot holds what the chip holds, not a default.
// uses-cert: stamp GOLD 6DD2-AF1C-FDEE-5D7D
TEST(DspTaskTick, PublishesTheAudioOfTheChip)
{
    TaskBench bench;
    bench.preload(dsp::test::kSourceSelectCell, dsp::test::kBeepIndex);
    bench.task.tick();
    const auto seen = bench.snapshot.latest();
    EXPECT_EQ(seen.state, State::Running);
    ASSERT_TRUE(seen.audio);
    EXPECT_EQ(seen.audio->volumeDb, dsp::test::kStartDb);
    EXPECT_FALSE(seen.audio->muted);
    EXPECT_EQ(seen.audio->source, dsp::SourceIndex::Beep);
}

/// Each kind of command is carried out, answered and seen in the snapshot.
// uses-cert: stamp GOLD E79C-C1EE-EF00-3361
TEST(DspTaskTick, CarriesOutCommandsAndPublishes)
{
    TaskBench bench;
    bench.task.tick();
    const auto volume = bench.mailbox.submit(
        dsp::SetVolumeDb{dsp::test::kMidDb}).value();
    bench.task.tick();
    EXPECT_TRUE(answerOf(bench, volume));
    EXPECT_EQ(bench.snapshot.latest().audio->volumeDb, dsp::test::kMidDb);
    ASSERT_TRUE(bench.mailbox.submit(dsp::Mute{}));
    bench.task.tick();
    EXPECT_TRUE(bench.snapshot.latest().audio->muted);
    ASSERT_TRUE(bench.mailbox.submit(dsp::Unmute{}));
    bench.task.tick();
    EXPECT_FALSE(bench.snapshot.latest().audio->muted);
}

/// The source command writes the index cell and nothing else.
// uses-cert: stamp GOLD 4D64-B5C4-AD00-661F
TEST(DspTaskTick, SourceCommandDoesNotMute)
{
    TaskBench bench;
    bench.task.tick();
    const auto& writes = bench.board.bus.writes();
    const auto before = writes.size();
    ASSERT_TRUE(bench.mailbox.submit(
        dsp::SetSourceIndex{dsp::SourceIndex::Bluetooth}));
    bench.task.tick();
    ASSERT_EQ(writes.size(), before + dsp::test::kWritesPerSafeload);
    EXPECT_EQ(dsp::test::busWord(writes[before]),
              dsp::test::kBluetoothIndex);
    EXPECT_EQ(dsp::test::busWord(writes[before + 1]),
              dsp::test::kSourceSelectCell);
    EXPECT_EQ(bench.snapshot.latest().audio->source,
              dsp::SourceIndex::Bluetooth);
}

/// One command for each tick, oldest first.
// uses-cert: stamp GOLD BD46-243D-9D1F-6335
TEST(DspTaskTick, CarriesOutOneCommandPerTick)
{
    TaskBench bench;
    bench.task.tick();
    const auto first = bench.mailbox.submit(dsp::Mute{}).value();
    const auto second = bench.mailbox.submit(dsp::Unmute{}).value();
    bench.task.tick();
    EXPECT_TRUE(answerOf(bench, first));
    EXPECT_TRUE(bench.snapshot.latest().audio->muted);
    bench.task.tick();
    EXPECT_TRUE(answerOf(bench, second));
    EXPECT_FALSE(bench.snapshot.latest().audio->muted);
}

/// A volume whose waiter gave up never reaches the chip.
// uses-cert: stamp GOLD A540-5E1A-ACE7-D151
TEST(DspTaskTick, DoesNotCarryOutATimedOutCommand)
{
    TaskBench bench;
    bench.task.tick();
    const auto writes = bench.board.bus.writes().size();
    const auto ticket = bench.mailbox.submit(
        dsp::SetVolumeDb{dsp::test::kFullDb}).value();
    EXPECT_EQ(answerOf(bench, ticket).error(), dsp::DspError::Timeout);
    bench.task.tick();
    EXPECT_EQ(bench.board.bus.writes().size(), writes);
    EXPECT_EQ(bench.snapshot.latest().audio->volumeDb, dsp::test::kStartDb);
}

/// A command that fails gives its cause to its waiter.
// uses-cert: stamp GOLD 00F6-A982-6624-487F
TEST(DspTaskTick, AnswersWithTheCauseOfAFailedCommand)
{
    TaskBench bench;
    bench.task.tick();
    const auto ticket = bench.mailbox.submit(
        dsp::SetVolumeDb{dsp::test::kAboveFullDb}).value();
    bench.task.tick();
    EXPECT_EQ(answerOf(bench, ticket).error(), dsp::DspError::BadArgument);
}

/// A source cell that names no source makes the audio unknown.
// uses-cert: stamp GOLD 4BE6-76EF-BFF7-C972
TEST(DspTaskTick, UnreadableAudioIsNotInvented)
{
    TaskBench bench;
    bench.preload(dsp::test::kSourceSelectCell, dsp::test::kNoSourceWord);
    bench.task.tick();
    const auto seen = bench.snapshot.latest();
    ASSERT_FALSE(seen.audio);
    EXPECT_EQ(seen.audio.error(), dsp::DspError::Unhealthy);
}

/// Losing the supply forgets the audio that was read.
// uses-cert: stamp GOLD 2E04-D2A7-8F00-98C5
TEST(DspTaskTick, ForgetsTheAudioWhenTheSupplyGoes)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.power.switchOff();
    bench.task.tick();
    const auto seen = bench.snapshot.latest();
    EXPECT_EQ(seen.state, State::AnalogOff);
    ASSERT_FALSE(seen.audio);
    EXPECT_EQ(seen.audio.error(), dsp::DspError::NotPowered);
}
