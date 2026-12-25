// uses-cert: stamp-file GOLD FCEA-C14A-8F51-AC60
/// @file
/// Host tests of the one gate of the sound: the reasons, the rule and what
/// the DSP task refuses.

#include <gtest/gtest.h>

#include <chrono>
#include <optional>
#include <vector>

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
using dsp::test::kGateTrimHigher;
using dsp::test::kGateTrimLower;
using dsp::test::kGateTrimNow;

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

/// Every command that only closes or lowers.
// uses-cert: stamp GOLD 4F28-009C-ED3F-BBEE
std::vector<dsp::AudioCommand> closing()
{
    const auto depth = dsp::DuckDepth::make(0).value();
    return {dsp::SetVolumeDb{kGateLower}, dsp::Mute{},
        dsp::PathCommand{dsp::SetOutputMute{dsp::MuteState::Muted}},
        dsp::PathCommand{dsp::SetDucking{dsp::DuckState::On, depth}}};
}

/// A trim of the radio input.
// uses-cert: stamp GOLD 0280-5EAB-3C47-6D79
dsp::AudioCommand radioTrim(double decibels)
{
    return dsp::PathCommand{dsp::SetSourceTrim{
        dsp::TrimInput::Radio, dsp::TrimGain::make(decibels).value()}};
}

/// A chip whose inputs are all at one trim.
// uses-cert: stamp GOLD B59F-0E7B-F380-F5BE
dsp::MixerChipState chipAtTheTrim()
{
    const auto trim = dsp::TrimGain::make(kGateTrimNow).value();
    return {{trim, trim, trim}, dsp::MuteState::Passing};
}

}  // namespace

/// The level of an input is lowered through the mixer while the sound is
/// held; raising it, or writing the same, is refused.
// uses-cert: stamp GOLD 6BA6-D916-9290-2D65
TEST(SoundGate, PassesOnlyATrimBelowWhatTheInputHas)
{
    const dsp::MixerChipState chip = chipAtTheTrim();
    EXPECT_FALSE(
        dsp::opensSound(radioTrim(kGateTrimLower), kGateNow, &chip));
    EXPECT_TRUE(dsp::opensSound(radioTrim(kGateTrimNow), kGateNow, &chip));
    EXPECT_TRUE(
        dsp::opensSound(radioTrim(kGateTrimHigher), kGateNow, &chip));
    EXPECT_TRUE(dsp::opensSound(radioTrim(kGateTrimLower), kGateNow));
}

// uses-cert: stamp GOLD 7C36-A57F-9B43-4245
TEST(SoundGate, ALoweredInputPassesInTheTaskWhileHeld)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::Stopping);
    EXPECT_TRUE(bench.served(radioTrim(kGateTrimLower)));
    EXPECT_EQ(bench.served(radioTrim(0)).error(), DspError::HeldStopping);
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

// uses-cert: stamp GOLD D991-7AB9-3865-1BB2
TEST(SoundGate, RefusesWhatOpensOrRaises)
{
    for (const auto& command : opening()) {
        EXPECT_TRUE(dsp::opensSound(command, kGateNow)) << command.index();
    }
}

// uses-cert: stamp GOLD 3924-4015-258C-9C4D
TEST(SoundGate, PassesWhatClosesOrLowers)
{
    for (const auto& command : closing()) {
        EXPECT_FALSE(dsp::opensSound(command, kGateNow)) << command.index();
    }
}

// uses-cert: stamp GOLD C288-75E0-9A5C-9302
TEST(SoundGate, RefusesAVolumeWhenTheCurrentOneIsUnknown)
{
    EXPECT_TRUE(dsp::opensSound(dsp::SetVolumeDb{kGateLower}, std::nullopt));
}

// uses-cert: stamp GOLD 9290-9C2F-5932-0FBC
TEST(SoundGate, NamesAnErrorForEachReason)
{
    EXPECT_EQ(dsp::heldError(HoldReason::Stopping), DspError::HeldStopping);
    EXPECT_EQ(dsp::heldError(HoldReason::SleepFade), DspError::HeldSleepFade);
    EXPECT_EQ(
        dsp::heldError(HoldReason::DspDownload), DspError::HeldDspDownload);
    EXPECT_EQ(dsp::heldError(HoldReason::Ota), DspError::HeldOta);
    EXPECT_EQ(dsp::heldError(HoldReason::Restart), DspError::HeldRestart);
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
