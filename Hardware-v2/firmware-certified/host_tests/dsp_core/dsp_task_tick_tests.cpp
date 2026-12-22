// uses-cert: stamp-file GOLD 0C6F-9841-445C-8697
/// @file
/// Host tests of one tick of the DSP task: service step, one mailbox command
/// and the published snapshot.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "dsp/dsp_service_constants.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp/snapshot_run_state.hpp"
#include "dsp_test_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "safeload_log.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::kNoWait;
using State = dsp::DspState;
using dsp::test::TaskBench;

/// The answer a command already has.
// uses-cert: stamp GOLD 1874-142D-F1CA-9891
std::expected<void, dsp::DspError> answerOf(
    TaskBench& bench, dsp::AudioMailbox::Ticket ticket)
{
    return bench.mailbox.awaitResult(ticket, kNoWait);
}

/// The reload takes the next tick and forgets what the chip was told.
// uses-cert: stamp GOLD 4C7A-3E92-3C54-0C85
TEST(DspTaskTick, ReloadsTheProgramWhenAsked)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.served(dsp::PathCommand{
        dsp::SetOutputMute{dsp::MuteState::Muted}}));
    ASSERT_TRUE(bench.served(dsp::ReloadProgram{}));
    EXPECT_EQ(bench.snapshot.latest().state, State::Booting);
    EXPECT_FALSE(bench.snapshot.latest().audio);
    EXPECT_EQ(bench.snapshot.latestPaths().output, dsp::MuteState::Passing);
    bench.task.tick();
    EXPECT_EQ(bench.snapshot.latest().state, State::Running);
    EXPECT_TRUE(bench.snapshot.latest().audio);
}

/// The reload as the chip does it: the image opens the source again, which
/// the fake bus, keyed by the start of each block, does not.
// uses-cert: stamp GOLD FCE1-3321-233F-DF4B
void reload(TaskBench& bench)
{
    ASSERT_TRUE(bench.served(dsp::ReloadProgram{}));
    bench.preload(dsp::test::kSourceMuteLeftCell, dsp::test::kUnityCell);
    bench.preload(dsp::test::kSourceMuteRightCell, dsp::test::kUnityCell);
    bench.task.tick();
}

/// The downloaded program is open; the user's mute is put back on it.
// uses-cert: stamp GOLD C018-2E69-FDE6-F4C1
TEST(DspTaskTick, AReloadKeepsTheMuteOfTheUser)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.served(dsp::Mute{}));
    reload(bench);
    ASSERT_TRUE(bench.snapshot.latest().audio);
    EXPECT_TRUE(bench.snapshot.latest().audio->muted);
}

/// A user who did not mute is not muted by a reload.
// uses-cert: stamp GOLD 0F07-AF70-78CA-9DFD
TEST(DspTaskTick, AReloadMutesNobodyWhoWasNot)
{
    TaskBench bench;
    bench.task.tick();
    reload(bench);
    ASSERT_TRUE(bench.snapshot.latest().audio);
    EXPECT_FALSE(bench.snapshot.latest().audio->muted);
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
// uses-cert: stamp GOLD C4B8-CE65-8DD8-1DAE
TEST(DspTaskTick, AnswersWithTheCauseOfAFailedCommand)
{
    TaskBench bench;
    bench.task.tick();
    const auto ticket = bench.mailbox.submit(
        dsp::SetVolumeDb{dsp::test::kAboveTopDb}).value();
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

/// The status carries what is known of the core and when it was taken.
// uses-cert: stamp GOLD DB10-73E8-DB52-9735
TEST(DspTaskTick, PublishesTheCoreAndTheInstant)
{
    TaskBench bench;
    bench.board.clock.advance(dsp::kSnapshotStale);
    bench.task.tick();
    const auto seen = bench.snapshot.latest();
    EXPECT_EQ(seen.core.seen, dsp::CoreSeen::Running);
    EXPECT_EQ(seen.takenAt, bench.board.clock.now());
}

/// While the core is suspect the commands are refused and the audio is not
/// claimed; a good read brings both back.
// uses-cert: stamp GOLD 6201-C831-B6C0-9A9B
TEST(DspTaskTick, RefusesCommandsWhileTheCoreIsSuspect)
{
    TaskBench bench;
    bench.task.tick();
    bench.task.tick();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    bench.board.clock.advance(dsp::kCoreCheckPeriod);
    const auto writes = bench.board.bus.writes().size();
    const auto ticket = bench.mailbox.submit(dsp::Mute{}).value();
    bench.task.tick();
    EXPECT_EQ(answerOf(bench, ticket).error(), dsp::DspError::Unhealthy);
    EXPECT_EQ(bench.board.bus.writes().size(), writes);
    EXPECT_EQ(bench.snapshot.latest().state, State::Running);
    EXPECT_EQ(bench.snapshot.latest().core.seen, dsp::CoreSeen::Suspect);
    EXPECT_FALSE(bench.snapshot.latest().audio);
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    bench.task.tick();
    EXPECT_EQ(bench.snapshot.latest().core.seen, dsp::CoreSeen::Running);
    EXPECT_TRUE(bench.snapshot.latest().audio);
}

/// The query of the other tasks is answered without touching the bus.
// uses-cert: stamp GOLD 138A-4321-8A75-4A24
TEST(DspTaskTick, RunStateQueryLeavesTheBusAlone)
{
    TaskBench bench;
    bench.task.tick();
    const dsp::SnapshotRunState state{
        bench.snapshot, bench.board.power, bench.board.clock, bench.origin};
    const auto actions = bench.board.log.size();
    EXPECT_TRUE(state.running());
    EXPECT_EQ(bench.board.log.size(), actions);
}

/// No command writes a cell of program v5 into a foreign program.
// uses-cert: stamp GOLD 627A-ACF1-C5D4-11C6
TEST(DspTaskTick, RefusesCommandsOnAForeignProgram)
{
    TaskBench bench;
    bench.task.tick();
    bench.origin.markForeign();
    const auto actions = bench.board.log.size();
    const auto ticket = bench.mailbox.submit(dsp::Mute{}).value();
    bench.task.tick();
    EXPECT_EQ(answerOf(bench, ticket).error(),
              dsp::DspError::ForeignProgram);
    EXPECT_EQ(bench.board.log.size(), actions);
    EXPECT_EQ(bench.snapshot.latest().audio.error(),
              dsp::DspError::ForeignProgram);
}

/// The stages of a foreign program are not the ones read before.
// uses-cert: stamp GOLD CEF6-3831-6EED-5EAE
TEST(DspTaskTick, ForgetsTheEnhancementsOfAForeignProgram)
{
    TaskBench bench;
    bench.task.tick();
    EXPECT_TRUE(bench.snapshot.latest().enhancements.has_value());
    bench.origin.markForeign();
    bench.task.tick();
    ASSERT_FALSE(bench.snapshot.latest().enhancements.has_value());
    EXPECT_EQ(bench.snapshot.latest().enhancements.error(),
              dsp::DspError::ForeignProgram);
}

/// Once the firmware loads its program again, commands work again.
// uses-cert: stamp GOLD E5EF-AE65-3251-8BE7
TEST(DspTaskTick, ServesAgainAfterTheFirmwareReload)
{
    TaskBench bench;
    bench.origin.markForeign();
    bench.board.power.switchOff();
    bench.task.tick();
    bench.board.power.switchOn();
    bench.task.tick();
    EXPECT_EQ(bench.origin.origin(), dsp::ProgramOrigin::Firmware);
    EXPECT_TRUE(bench.snapshot.latest().audio.has_value());
}
