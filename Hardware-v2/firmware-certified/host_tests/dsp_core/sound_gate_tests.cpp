// uses-cert: stamp-file GOLD 9596-13EE-0411-5552
/// @file
/// Host tests of the one gate of the sound: the reasons, the rule and what
/// the DSP task refuses.

#include <gtest/gtest.h>

#include <chrono>
#include <optional>
#include <vector>

#include "dsp/cell_read.hpp"
#include "dsp/sound_gate.hpp"
#include "eq_test_constants.hpp"
#include "sound_gate_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::DspError;
using dsp::HoldReason;
using dsp::test::TaskBench;

using dsp::test::kAboveStart;
using dsp::test::kBelowStart;
using dsp::test::kGateHigher;
using dsp::test::kGateLower;
using dsp::test::kGateNow;

/// A chip at kGateNow whose mixer was not read.
// uses-cert: stamp GOLD 8796-31C5-704A-E230
dsp::HeldLevels heldNow()
{
    return {dsp::ChipVolume{kGateNow}, std::nullopt, std::nullopt};
}

/// A chip read with the radio trimmed above Bluetooth.
// uses-cert: stamp GOLD EB1E-8946-8D27-AC99
dsp::HeldLevels heldTrims()
{
    const auto high = dsp::TrimGain::make(dsp::test::kRadioTrim).value();
    const auto low = dsp::TrimGain::make(dsp::test::kBluetoothTrim).value();
    return {dsp::ChipVolume{kGateNow},
        dsp::MixerChipState{{high, low, low}, dsp::MuteState::Passing},
        std::nullopt};
}

/// A trim of one input.
// uses-cert: stamp GOLD 19E4-E2DF-DDCF-FACE
dsp::AudioCommand trimTo(dsp::TrimInput input, double decibels)
{
    return dsp::PathCommand{dsp::SetSourceTrim{
        input, dsp::TrimGain::make(decibels).value()}};
}


/// A change of each kind of the sound.
// uses-cert: stamp GOLD 472D-5B98-064C-B243
std::vector<dsp::AudioCommand> soundChanges()
{
    const auto level = dsp::EnhanceLevel::make(0).value();
    const dsp::MatrixSetting matrix{dsp::Balance::make(0).value(),
        dsp::StereoWidth::make(1).value(), dsp::MonoMode::Off};
    return {dsp::SoundCommand{dsp::SetLoudness{dsp::LoudnessMode::On}},
        dsp::SoundCommand{dsp::SetBassBoost{level}},
        dsp::SoundCommand{dsp::SetSpread{level}},
        dsp::SoundCommand{dsp::SetMatrix{matrix}},
        dsp::SoundCommand{
            dsp::LoadCompressor{dsp::CompressorProfile::Bypass}},
        dsp::ChangeFeature{dsp::ProfileBands{}}};
}

/// Every change of the paths that opens or raises.
// uses-cert: stamp GOLD E4E5-9E5C-BAB7-ADC7
std::vector<dsp::AudioCommand> pathOpenings()
{
    return {dsp::PathCommand{dsp::SetOutputMute{dsp::MuteState::Passing}},
        dsp::PathCommand{dsp::SetSourceTrim{
            dsp::TrimInput::Radio, dsp::TrimGain::make(0).value()}},
        dsp::PathCommand{dsp::SetDucking{
            dsp::DuckState::Off, dsp::DuckDepth::make(0).value()}},
        dsp::PathCommand{dsp::SelectTestSignal{dsp::TestSignal::Tone}},
        dsp::PathCommand{dsp::SetToslinkDelay{
            dsp::ToslinkDelay::make(std::chrono::milliseconds{}).value()}}};
}

/// The sound of one input.
// uses-cert: stamp GOLD 0448-3085-18E9-C25F
dsp::AudioCommand inputSound()
{
    return dsp::ApplySourceSound{{},
        {dsp::TrimInput::Radio, dsp::TrimGain::make(0).value()},
        {dsp::LoudnessMode::Off}};
}

/// Every command that opens or raises, one of each kind.
// uses-cert: stamp GOLD FDC6-EE0D-A962-DB11
std::vector<dsp::AudioCommand> opening()
{
    std::vector<dsp::AudioCommand> all{dsp::SetVolumeDb{kGateHigher},
        dsp::SetVolumeDb{kGateNow}, dsp::Unmute{},
        dsp::SetSourceIndex{dsp::SourceIndex::Radio}, inputSound()};
    for (const auto& group : {soundChanges(), pathOpenings()}) {
        all.insert(all.end(), group.begin(), group.end());
    }
    return all;
}

/// Every command that opens or raises the running bench.
// uses-cert: stamp GOLD D788-D32C-5D7C-55AB
std::vector<dsp::AudioCommand> openingOnTheBench()
{
    std::vector<dsp::AudioCommand> all = opening();
    all.front() = dsp::SetVolumeDb{kAboveStart};
    all.erase(std::next(all.begin()));
    return all;
}

/// Every command that only closes or lowers.
// uses-cert: stamp GOLD 4F28-009C-ED3F-BBEE
std::vector<dsp::AudioCommand> closing()
{
    const auto depth = dsp::DuckDepth::make(0).value();
    return {dsp::SetVolumeDb{kGateLower}, dsp::Mute{},
        dsp::PathCommand{dsp::SetOutputMute{dsp::MuteState::Muted}},
        dsp::PathCommand{dsp::SetDucking{dsp::DuckState::On, depth}}};
}

/// The radio trimmed at kBluetoothTrim: above it is refused, below passes.
// uses-cert: stamp GOLD 05E0-BE93-C3EE-0266
void expectTrimHeldAt(TaskBench& bench)
{
    const auto above = bench.served(
        trimTo(dsp::TrimInput::Radio, dsp::test::kBetweenTrims));
    ASSERT_FALSE(above);
    EXPECT_EQ(above.error(), DspError::HeldRestart);
    EXPECT_TRUE(bench.served(
        trimTo(dsp::TrimInput::Radio, dsp::test::kBelowBluetooth)));
}

}  // namespace

// uses-cert: stamp GOLD 1BCD-EE37-B1F7-8FE8
TEST(SoundHold, TellsTheFirstReasonAndKeepsTheOthers)
{
    dsp::SoundHold hold;
    EXPECT_EQ(hold.reason(), std::nullopt);
    hold.hold(HoldReason::Restart);
    hold.hold(HoldReason::Ota);
    hold.hold(HoldReason::Ota);
    EXPECT_EQ(hold.reason(), HoldReason::Ota);
    hold.release(HoldReason::Ota);
    EXPECT_EQ(hold.reason(), HoldReason::Restart);
    hold.release(HoldReason::Stopping);
    hold.release(HoldReason::Restart);
    EXPECT_EQ(hold.reason(), std::nullopt);
}

// uses-cert: stamp GOLD DA48-3FE9-75ED-C57F
TEST(SoundGate, RefusesWhatOpensOrRaises)
{
    for (const auto& command : opening()) {
        EXPECT_TRUE(dsp::opensSound(command, heldNow())) << command.index();
    }
}

// uses-cert: stamp GOLD 290D-AB23-448F-72B9
TEST(SoundGate, PassesWhatClosesOrLowers)
{
    for (const auto& command : closing()) {
        EXPECT_FALSE(dsp::opensSound(command, heldNow())) << command.index();
    }
}

// uses-cert: stamp GOLD E862-92C7-1052-296C
TEST(SoundGate, RefusesAVolumeWhenTheCurrentOneIsUnknown)
{
    EXPECT_TRUE(dsp::opensSound(dsp::SetVolumeDb{kGateLower}, {}));
}

// uses-cert: stamp GOLD 51A3-E6AA-F732-B12F
TEST(SoundGate, NamesAnErrorForEachReason)
{
    EXPECT_EQ(dsp::heldError(HoldReason::Stopping), DspError::HeldStopping);
    EXPECT_EQ(dsp::heldError(HoldReason::SleepFade), DspError::HeldSleepFade);
    EXPECT_EQ(
        dsp::heldError(HoldReason::DspDownload), DspError::HeldDspDownload);
    EXPECT_EQ(dsp::heldError(HoldReason::Ota), DspError::HeldOta);
    EXPECT_EQ(dsp::heldError(HoldReason::Restart), DspError::HeldRestart);
    EXPECT_EQ(dsp::heldError(HoldReason::Standby), DspError::HeldStandby);
}

/// In standby nothing opens or raises and nothing reaches the chip, while
/// what closes or lowers passes.
// uses-cert: stamp GOLD 9754-3A4B-EF1F-4605
TEST(SoundGate, TheStandbyHoldsWhatOpens)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::Standby);
    const auto before = bench.board.bus.writes().size();
    for (const auto& command : openingOnTheBench()) {
        EXPECT_EQ(bench.served(command).error(), DspError::HeldStandby)
            << command.index();
    }
    EXPECT_EQ(bench.board.bus.writes().size(), before);
    EXPECT_TRUE(bench.served(dsp::Mute{}));
    EXPECT_TRUE(bench.served(dsp::SetVolumeDb{kBelowStart}));
}

// uses-cert: stamp GOLD 68A9-BA12-A2C1-B933
TEST(SoundGate, ATrimPassesOnlyBelowTheOneTheInputHas)
{
    using dsp::TrimInput;
    const auto held = heldTrims();
    EXPECT_FALSE(dsp::opensSound(
        trimTo(TrimInput::Radio, dsp::test::kBetweenTrims), held));
    EXPECT_TRUE(dsp::opensSound(
        trimTo(TrimInput::Bluetooth, dsp::test::kBetweenTrims), held));
    EXPECT_TRUE(dsp::opensSound(
        trimTo(TrimInput::Radio, dsp::test::kRadioTrim), held));
    EXPECT_TRUE(dsp::opensSound(
        trimTo(TrimInput::Radio, dsp::test::kAboveRadio), held));
    EXPECT_FALSE(dsp::opensSound(
        trimTo(TrimInput::Esp32, dsp::test::kBelowBluetooth), held));
}

// uses-cert: stamp GOLD 9F56-A0D5-E4BB-295B
TEST(SoundGate, RefusesATrimWhenTheMixerIsUnknown)
{
    EXPECT_TRUE(dsp::opensSound(
        trimTo(dsp::TrimInput::Radio, dsp::test::kBelowBluetooth),
        heldNow()));
}

/// The levels the gate knows of program v6 are those the firmware gave: a
/// download writes them again, and what was not read since is not known.
// uses-cert: stamp GOLD 1CF2-D828-3AB5-4A40
TEST(SoundGate, KnowsTheTrimsAgainAfterADownload)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.served(
        trimTo(dsp::TrimInput::Radio, dsp::test::kBluetoothTrim)));
    bench.hold.hold(HoldReason::Restart);
    ASSERT_TRUE(bench.service.beginMaintenance());
    bench.task.tick();
    EXPECT_EQ(bench.snapshot.mixer(), std::nullopt);
    bench.service.endMaintenance();
    bench.task.tick();
    bench.task.tick();
    expectTrimHeldAt(bench);
}

/// The same after the analog supply went and came back.
// uses-cert: stamp GOLD 4FB2-0D4E-35D0-A608
TEST(SoundGate, KnowsTheTrimsAgainAfterAPowerCycle)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.served(
        trimTo(dsp::TrimInput::Radio, dsp::test::kBluetoothTrim)));
    bench.hold.hold(HoldReason::Restart);
    bench.board.power.switchOff();
    bench.task.tick();
    EXPECT_EQ(bench.snapshot.mixer(), std::nullopt);
    bench.board.power.switchOn();
    bench.task.tick();
    bench.task.tick();
    expectTrimHeldAt(bench);
}

// uses-cert: stamp GOLD A4D2-1ECE-0ACF-3C20
TEST(SoundGate, ARaiseDuringTheStopWritesNothing)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::Stopping);
    const auto before = bench.board.bus.writes().size();
    EXPECT_EQ(bench.served(dsp::SetVolumeDb{kAboveStart}).error(),
        DspError::HeldStopping);
    EXPECT_EQ(bench.served(dsp::Unmute{}).error(), DspError::HeldStopping);
    EXPECT_EQ(bench.board.bus.writes().size(), before);
}

// uses-cert: stamp GOLD 8956-6A71-8AF2-6214
TEST(SoundGate, ALoweringPassesDuringTheStop)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::Stopping);
    const auto before = bench.board.bus.writes().size();
    EXPECT_TRUE(bench.served(dsp::SetVolumeDb{kBelowStart}));
    EXPECT_TRUE(bench.served(dsp::Mute{}));
    EXPECT_GT(bench.board.bus.writes().size(), before);
}

// uses-cert: stamp GOLD 65BD-ED32-9856-87A0
TEST(SoundGate, ServesEverythingOnceReleased)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::Stopping);
    bench.hold.release(HoldReason::Stopping);
    EXPECT_TRUE(bench.served(dsp::SetVolumeDb{kAboveStart}));
    EXPECT_TRUE(bench.served(dsp::Unmute{}));
}

// uses-cert: stamp GOLD 83D2-0A29-B735-825C
TEST(SoundGate, TheTaskHoldsWhileAnImageIsReceived)
{
    TaskBench bench;
    bench.task.tick();
    bench.update.receiving = true;
    EXPECT_EQ(bench.served(dsp::Unmute{}).error(), DspError::HeldOta);
    bench.update.receiving = false;
    EXPECT_TRUE(bench.served(dsp::Unmute{}));
    EXPECT_EQ(bench.hold.reason(), std::nullopt);
}

// uses-cert: stamp GOLD 2D6E-3FA0-01D7-B154
TEST(SoundGate, TheTaskHoldsWhileTheChipIsLent)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.service.beginMaintenance());
    bench.task.tick();
    EXPECT_EQ(bench.hold.reason(), HoldReason::DspDownload);
    bench.service.endMaintenance();
    bench.task.tick();
    bench.task.tick();
    EXPECT_EQ(bench.hold.reason(), std::nullopt);
}

/// An update that begins after the start of the tick still refuses the
/// command of that tick: the gate asks again just before the command. Here
/// it begins with the first write of the tick, the bands written again.
// uses-cert: stamp GOLD 3AC1-1AA1-75B0-3177
TEST(SoundGate, AnUpdateBegunWithinTheTickRefusesItsCommand)
{
    TaskBench bench;
    bench.task.tick();
    dsp::ProfileBands bands;
    bands.stages.front() = dsp::EqBandSetting::make(dsp::test::kRefCenterHz,
        dsp::test::kRefQ, dsp::test::kRefGainDb).value();
    ASSERT_TRUE(bench.served(dsp::ChangeFeature{bands}));
    bench.sound.features.invalidate();
    bench.update.watched = &bench.board.bus;
    bench.update.writesAtWatch = bench.board.bus.writes().size();
    EXPECT_EQ(bench.served(dsp::Unmute{}).error(), DspError::HeldOta);
}

// uses-cert: stamp GOLD E07A-B13F-E0A0-BB04
TEST(SoundGate, ALoweredInputPassesInTheTaskWhileHeld)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::Stopping);
    EXPECT_TRUE(bench.served(trimTo(dsp::TrimInput::Radio,
        dsp::test::kBelowBluetooth)));
    EXPECT_EQ(bench.served(trimTo(dsp::TrimInput::Radio, 0)).error(),
        DspError::HeldStopping);
}

/// The change of source crosses two inputs: it is refused whole, so nothing
/// of it reaches the chip.
// uses-cert: stamp GOLD 17F4-32CF-1BA3-36DC
TEST(SoundGate, ASourceChangeIsRefusedWholeWhileHeld)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::SleepFade);
    const auto before = bench.board.bus.writes().size();
    EXPECT_EQ(bench.served(dsp::SetSourceIndex{dsp::SourceIndex::Bluetooth})
                  .error(),
        DspError::HeldSleepFade);
    EXPECT_EQ(bench.board.bus.writes().size(), before);
}

// Condition 11 of the alarms (sveglie-timer-ora.md): an alarm from the
// standby lowers the volume to -45 dB under the Standby hold, after the
// download and before it releases the hold. The gate lets a lower volume
// pass only when it knows the current one: these two tests fix that it
// does on the first tick the program runs, so VolumeUnknown is not the
// normal outcome of an alarm.
// uses-cert: stamp GOLD 254F-7A45-EACE-EE04
TEST(SoundGate, TheVolumeIsKnownOnTheTickTheProgramStarts)
{
    TaskBench bench;
    bench.hold.hold(HoldReason::Standby);
    bench.task.tick();

    EXPECT_TRUE(bench.served(dsp::SetVolumeDb{dsp::test::kAlarmStartDb}));
}

// uses-cert: stamp GOLD 30B7-FB19-8EDA-A6B8
TEST(SoundGate, TheVolumeIsKnownAgainOnceANewDownloadRuns)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::Standby);
    ASSERT_TRUE(bench.service.beginMaintenance());
    bench.task.tick();
    // While the chip is away the alarm has to wait (kAlarmDspWait).
    EXPECT_EQ(bench.served(dsp::SetVolumeDb{dsp::test::kAlarmStartDb}).error(),
              DspError::Busy);
    bench.service.endMaintenance();
    bench.task.tick();

    EXPECT_TRUE(bench.served(dsp::SetVolumeDb{dsp::test::kAlarmStartDb}));
}

/// With every input closed the task still knows the volume the chip holds,
/// so under a hold a lower one passes and an equal or higher one does not.
// uses-cert: stamp GOLD FE90-09D7-DF9D-FBE5
TEST(SoundGate, KnowsTheVolumeWithEveryInputClosedWhileHeld)
{
    TaskBench bench;
    bench.preload(dsp::test::kInputRadioLeftCell,
                  dsp::test::kClosedInputWord);
    bench.task.tick();
    ASSERT_TRUE(bench.served(dsp::SetVolumeDb{kBelowStart}));
    bench.hold.hold(HoldReason::Standby);
    EXPECT_TRUE(bench.served(dsp::SetVolumeDb{kGateLower}));
    const auto seen = bench.snapshot.latest();
    ASSERT_TRUE(seen.audio);
    const double known = seen.audio->volumeDb;
    EXPECT_EQ(known, bench.controls.settings()->volumeDb);
    EXPECT_LT(known, kBelowStart);
    EXPECT_NE(dsp::readCellWord(bench.board.bus,
                  dsp::test::kMasterVolLeftCellV6).value(),
              dsp::test::kStartWord);
    EXPECT_EQ(bench.served(dsp::SetVolumeDb{known}).error(),
        DspError::HeldStandby);
    EXPECT_EQ(bench.served(dsp::SetVolumeDb{kBelowStart}).error(),
        DspError::HeldStandby);
}

/// With every input closed, a core that stopped answering leaves the volume
/// unknown: the chip is not read on its word, and under a hold even a lower
/// volume is refused.
// uses-cert: stamp GOLD A51C-D527-7411-B8DD
TEST(SoundGate, ForgetsTheVolumeOfADeadCoreWithEveryInputClosedWhileHeld)
{
    TaskBench bench;
    bench.preload(dsp::test::kInputRadioLeftCell,
                  dsp::test::kClosedInputWord);
    bench.task.tick();
    ASSERT_TRUE(bench.snapshot.latest().audio);
    bench.hold.hold(HoldReason::Standby);
    bench.serve(dsp::test::kCoreStatusAddress, 0);
    static_cast<void>(bench.served(dsp::Mute{}));
    EXPECT_FALSE(bench.snapshot.latest().audio);
    const auto before = bench.board.bus.writes().size();
    EXPECT_EQ(bench.served(dsp::SetVolumeDb{kGateLower}).error(),
        DspError::HeldStandby);
    EXPECT_EQ(bench.board.bus.writes().size(), before);
}

/// A volume the first read could not take is read again by the next tick,
/// also while the effects were read: an alarm does not find it unknown.
// uses-cert: stamp GOLD 4494-0EB2-9DB8-9A29
TEST(SoundGate, AVolumeUnreadAtTheStartIsReadByTheNextTick)
{
    TaskBench bench;
    bench.preload(dsp::test::kMasterVolLeftCellV6, dsp::test::kFloatingWord);
    bench.task.tick();
    ASSERT_FALSE(bench.snapshot.latest().audio);
    bench.preload(dsp::test::kMasterVolLeftCellV6, dsp::test::kStartWord);
    bench.hold.hold(HoldReason::Standby);

    EXPECT_TRUE(bench.served(dsp::SetVolumeDb{dsp::test::kGateLower}));
}
