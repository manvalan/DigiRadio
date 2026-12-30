// uses-cert: stamp-file GOLD C0A4-8AC1-1F96-5730
/// @file
/// Host tests of one tick of the DSP task: service step, one mailbox command
/// and the published snapshot.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/chip_toslink_conditions.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp/output_strip_writer.hpp"
#include "dsp/ramped_speaker_level.hpp"
#include "dsp/snapshot_run_state.hpp"
#include "dsp/toslink_enable_register.hpp"
#include "dsp/toslink_pin_register.hpp"
#include "dsp_test_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "safeload_log.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::kNoWait;
using State = dsp::DspState;
using dsp::test::TaskBench;

/// The answer a command already has.
// uses-cert: stamp GOLD 0598-7905-E23C-A91D
std::expected<void, dsp::DspError> answerOf(
    TaskBench& bench, dsp::AudioMailbox::Ticket ticket)
{
    return bench.mailbox.awaitResult(ticket, kNoWait);
}

}  // namespace

/// Before the first tick the snapshot says off and knows no audio.
// uses-cert: stamp GOLD 2921-9B05-1D24-1A03
TEST(DspTaskTick, SnapshotStartsUnknown)
{
    TaskBench bench;
    const auto seen = bench.snapshot.latest();
    EXPECT_EQ(seen.state, State::AnalogOff);
    ASSERT_FALSE(seen.audio);
    EXPECT_EQ(seen.audio.error(), dsp::DspError::NotPowered);
}

/// Supply off: every command is refused at once and the bus stays quiet.
// uses-cert: stamp GOLD 6E8C-E297-6C59-5275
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
// uses-cert: stamp GOLD C871-D17E-7B6F-A8F3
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
// uses-cert: stamp GOLD 4B83-4451-0BF3-F5FF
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
// uses-cert: stamp GOLD 17BE-46A0-4307-0B7D
TEST(DspTaskTick, PublishesTheAudioOfTheChip)
{
    TaskBench bench;
    bench.preload(dsp::test::kBeepPressedCellV6, dsp::test::kUnityCell);
    bench.task.tick();
    const auto seen = bench.snapshot.latest();
    EXPECT_EQ(seen.state, State::Running);
    ASSERT_TRUE(seen.audio);
    EXPECT_EQ(seen.audio->volumeDb, dsp::test::kStartDb);
    EXPECT_FALSE(seen.audio->muted);
    EXPECT_EQ(seen.audio->source, dsp::SourceIndex::Beep);
}

/// Each kind of command is carried out, answered and seen in the snapshot.
// uses-cert: stamp GOLD 3150-C8F9-1753-75F1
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

/// The source command crosses the inputs and leaves the source mute alone.
// uses-cert: stamp GOLD 4A9D-519D-76FB-06C6
TEST(DspTaskTick, SourceCommandDoesNotMute)
{
    TaskBench bench;
    bench.task.tick();
    const auto& bus = bench.board.bus;
    ASSERT_TRUE(bench.mailbox.submit(
        dsp::SetSourceIndex{dsp::SourceIndex::Bluetooth}));
    bench.task.tick();
    EXPECT_EQ(dsp::test::wordsOf(bus, dsp::test::kInputRadioLeftCell).back(),
              dsp::test::kClosedInputWord);
    EXPECT_EQ(
        dsp::test::wordsOf(bus, dsp::test::kInputBluetoothLeftCell).back(),
        dsp::test::kUnityCell);
    EXPECT_TRUE(
        dsp::test::wordsOf(bus, dsp::test::kSourceMuteLeftCellV6).empty());
    EXPECT_EQ(bench.snapshot.latest().audio->source,
              dsp::SourceIndex::Bluetooth);
}

/// The source selector mutes around its command: the cross works under that
/// mute and leaves it to the unmute.
// uses-cert: stamp GOLD 2707-7E0E-ACFB-BAC0
TEST(DspTaskTick, ASourceCommandUnderTheMuteStaysMuted)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.served(dsp::Mute{}));
    ASSERT_TRUE(bench.served(
        dsp::SetSourceIndex{dsp::SourceIndex::Bluetooth}));
    EXPECT_TRUE(bench.snapshot.latest().audio->muted);
    EXPECT_EQ(bench.snapshot.latest().audio->source,
              dsp::SourceIndex::Bluetooth);
    ASSERT_TRUE(bench.served(dsp::Unmute{}));
    EXPECT_FALSE(bench.snapshot.latest().audio->muted);
}

/// One command for each tick, oldest first.
// uses-cert: stamp GOLD 5A81-131C-3409-A708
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
// uses-cert: stamp GOLD 5E9A-4644-CEE9-196C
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
// uses-cert: stamp GOLD 2A3F-6983-BC16-5479
TEST(DspTaskTick, AnswersWithTheCauseOfAFailedCommand)
{
    TaskBench bench;
    bench.task.tick();
    const auto ticket = bench.mailbox.submit(
        dsp::SetVolumeDb{dsp::test::kAboveTopDb}).value();
    bench.task.tick();
    EXPECT_EQ(answerOf(bench, ticket).error(), dsp::DspError::BadArgument);
}

/// With no input open and no beep the audio is read and names no input.
// uses-cert: stamp GOLD DB06-4328-CB62-3F11
TEST(DspTaskTick, ReadsTheAudioWithEveryInputClosed)
{
    TaskBench bench;
    bench.preload(dsp::test::kInputRadioLeftCell,
                  dsp::test::kClosedInputWord);
    bench.task.tick();
    const auto seen = bench.snapshot.latest();
    ASSERT_TRUE(seen.audio);
    EXPECT_EQ(seen.audio->source, std::nullopt);
    EXPECT_EQ(seen.audio->volumeDb, dsp::test::kStartDb);
}

/// Losing the supply forgets the audio that was read.
// uses-cert: stamp GOLD 285B-26B3-7112-735C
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
// uses-cert: stamp GOLD FBA3-87B5-4AE9-2512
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
// uses-cert: stamp GOLD 096F-1171-753A-1131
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
// uses-cert: stamp GOLD 3AC9-5C15-2A7F-80F7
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
// uses-cert: stamp GOLD 60F4-6A58-82C2-82CF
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
// uses-cert: stamp GOLD BC9F-634B-22F9-B9AF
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
// uses-cert: stamp GOLD FAC0-11DD-EF7D-90A0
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

namespace {

/// No update is ever being received.
// uses-cert: stamp GOLD 32F9-B926-6B75-2570
class Idle final : public dsp::IUpdateActivity {
public:
    // uses-cert: stamp GOLD A1DC-E7DC-A611-01D0
    bool inProgress() const override { return false; }
};

/// The optical output over the chip of the bench, never commanded.
// uses-cert: stamp GOLD B2C0-44B5-A597-285A
struct Optical {
    // uses-cert: stamp GOLD E63D-69AA-4C35-47F2
    explicit Optical(TaskBench& bench) : speaker(bench.controls),
        outputs({bench.sound.writers.safeload, bench.board.delay, speaker}),
        conditions(bench.board.power, bench.parts.probe, update),
        transmitter(bench.parts.registers), pin(bench.parts.registers),
        toslink({transmitter, pin, conditions, outputs}) {}

    Idle update;
    dsp::RampedSpeakerLevel speaker;
    dsp::mixer::OutputStripWriter outputs;
    dsp::ChipToslinkConditions conditions;
    dsp::mixer::ToslinkEnableRegister transmitter;
    dsp::mixer::ToslinkPinRegister pin;
    dsp::mixer::ToslinkPower toslink;
};

}  // namespace

/// What the optical output is known to be goes out with the status.
// uses-cert: stamp GOLD 82F7-0ECD-660F-948B
TEST(DspTaskTick, PublishesWhatTheOpticalOutputIsKnownToBe)
{
    TaskBench bench;
    bench.task.tick();
    EXPECT_FALSE(bench.snapshot.optical().has_value());
    Optical optical{bench};
    dsp::DspTaskTick tick{{bench.service, bench.controls, bench.mailbox,
                           bench.snapshot, bench.board.clock,
                           {bench.effects, bench.paths, bench.sound.features,
                            bench.sound.mixing.scenes, &optical.toslink},
                           {bench.origin, bench.job, bench.hold, bench.update}},
                          bench.sweeper};
    tick.tick();
    EXPECT_EQ(bench.snapshot.optical(), dsp::mixer::OpticalState::Unknown);
}


namespace {

/// The desk of the task wants the optical output on and its switch is
/// busy; the radio is then listened.
// uses-cert: stamp GOLD 8B6C-41FF-1BB7-17A9
void askOpticalRefused(TaskBench& bench)
{
    bench.sound.mixing.scenes.seed({dsp::mixer::factoryScene(
            dsp::mixer::FactoryScene::Radio), std::nullopt,
        dsp::factoryCurve(dsp::FactoryPreset::Neutral), std::nullopt,
        dsp::mixer::OutputPower::On, dsp::SourceIndex::Radio,
        {dsp::SpeakerCorrection::flat(dsp::MixerOutput::BtSpeaker),
         dsp::SpeakerCorrection::flat(dsp::MixerOutput::Toslink),
         dsp::SpeakerCorrection::flat(dsp::MixerOutput::Esp32)}});
    static_cast<void>(bench.sound.mixing.scenes.restore());
    bench.sound.mixing.power.refusal = dsp::DspError::Busy;
    static_cast<void>(
        bench.served(dsp::SetSourceIndex{dsp::SourceIndex::Radio}));
    // The tick after the listen carries the wish out.
    bench.task.tick();
}

}  // namespace

/// A refused optical output is published as such and tried again by the
/// tick, but not while the sound is held.
// uses-cert: stamp GOLD FD2D-7471-2B05-38DA
TEST(DspTaskTick, TriesARefusedOpticalOutputAgainWhenNothingHoldsTheSound)
{
    TaskBench bench;
    askOpticalRefused(bench);
    EXPECT_EQ(bench.snapshot.optical(), dsp::mixer::OpticalState::Refused);
    bench.sound.mixing.power.refusal.reset();
    bench.update.receiving = true;
    bench.task.tick();
    EXPECT_EQ(bench.snapshot.optical(), dsp::mixer::OpticalState::Refused);
    bench.update.receiving = false;
    bench.task.tick();
    EXPECT_NE(bench.snapshot.optical(), dsp::mixer::OpticalState::Refused);
}

/// With the analog section off the outputs are closed: the next program
/// does not switch the optical output on by itself.
// uses-cert: stamp GOLD EF41-C6B8-1140-8CE6
TEST(DspTaskTick, AnalogOffClosesTheOutputsForTheOpticalOutput)
{
    TaskBench bench;
    askOpticalRefused(bench);
    bench.board.power.switchOff();
    bench.task.tick();
    ASSERT_EQ(bench.snapshot.latest().state, State::AnalogOff);
    bench.sound.mixing.power.refusal.reset();
    bench.sound.mixing.power.asked.clear();
    static_cast<void>(bench.sound.mixing.scenes.restore());
    EXPECT_TRUE(bench.sound.mixing.power.asked.empty());
}
