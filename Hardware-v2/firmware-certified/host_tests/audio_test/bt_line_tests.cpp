// uses-cert: stamp-file GOLD 794C-1274-1F85-23AF
/// @file
/// L2: from the DSP to the Bluetooth speaker.

#include <gtest/gtest.h>

#include "atest/audio_test_constants.hpp"
#include "atest/lines.hpp"
#include "fake_board.hpp"

namespace {

using namespace atest;
using atest::fakes::Board;

// uses-cert: stamp GOLD 49A4-28DB-B096-2B67
FailReason failureOf(const LineResult& result)
{
    return std::get<LineFail>(result).why;
}

// uses-cert: stamp GOLD AFC8-42A0-C275-D7B6
NotRunReason skipOf(const LineResult& result)
{
    return std::get<LineNotRun>(result).why;
}

// uses-cert: stamp GOLD 8773-3CB6-F0AE-7E0E
TEST(BtLineTest, PassesWithLevelAndStreaming)
{
    Board board;
    const LineResult result = runDspToBtLine(board.ports);
    ASSERT_TRUE(std::holds_alternative<LinePass>(result));
    EXPECT_EQ(board.sources.a2dp.refreshes, 1);
}

// uses-cert: stamp GOLD 3ED1-5CE5-D931-8A50
TEST(BtLineTest, TheToneNeverPlaysAtTheVolumeOfTheUser)
{
    Board board;
    board.dsp.script.onArm = [&board] {
        EXPECT_EQ(board.sound.volume, kTestVolume);
        EXPECT_EQ(board.sound.signal, dsp::TestSignal::Tone);
    };
    static_cast<void>(runDspToBtLine(board.ports));
    EXPECT_EQ(board.dsp.asked.size(), 2);
}

// uses-cert: stamp GOLD 80A4-581C-C162-18A2
TEST(BtLineTest, NoToneWhenTheVolumeCannotBeLowered)
{
    Board board;
    board.volume.broken = true;
    EXPECT_EQ(
        failureOf(runDspToBtLine(board.ports)), FailReason::DspError);
    EXPECT_EQ(board.sound.signal, dsp::TestSignal::Programme);
}

// uses-cert: stamp GOLD DD6B-0E0A-66B5-948D
TEST(BtLineTest, FailsBelowTheThresholdWhateverTheModuleSays)
{
    Board board;
    board.dsp.script.loud = core::Level<core::ddBFS>{fakes::kBelowSpeaker};
    board.sources.a2dp.outcome =
        bt1058::A2dpNotRun{bt1058::A2dpSkip::NoSpeaker};
    EXPECT_EQ(failureOf(runDspToBtLine(board.ports)),
        FailReason::BelowThreshold);
}

// uses-cert: stamp GOLD 95A7-35C9-2CC6-3ECF
TEST(BtLineTest, NoSpeakerIsNotRun)
{
    Board board;
    board.sources.a2dp.outcome =
        bt1058::A2dpNotRun{bt1058::A2dpSkip::NoSpeaker};
    EXPECT_EQ(
        skipOf(runDspToBtLine(board.ports)), NotRunReason::NoSpeaker);
}

// uses-cert: stamp GOLD 0549-48B4-C12A-E513
TEST(BtLineTest, ModuleNotReadyAndAnalogOffAreNotRun)
{
    Board board;
    board.sources.a2dp.outcome =
        bt1058::A2dpNotRun{bt1058::A2dpSkip::ModuleNotReady};
    EXPECT_EQ(
        skipOf(runDspToBtLine(board.ports)), NotRunReason::ModuleNotReady);
    board.sources.a2dp.outcome =
        bt1058::A2dpNotRun{bt1058::A2dpSkip::AnalogOff};
    EXPECT_EQ(skipOf(runDspToBtLine(board.ports)), NotRunReason::AnalogOff);
}

// uses-cert: stamp GOLD A2DB-51E7-2BD4-C7E5
TEST(BtLineTest, ConnectedButNotStreamingFails)
{
    Board board;
    board.sources.a2dp.outcome =
        bt1058::A2dpFail{bt1058::A2dpFailure::NotStreaming};
    EXPECT_EQ(
        failureOf(runDspToBtLine(board.ports)), FailReason::NotStreaming);
    board.sources.a2dp.outcome =
        bt1058::A2dpFail{bt1058::A2dpFailure::ModuleFault};
    EXPECT_EQ(
        failureOf(runDspToBtLine(board.ports)), FailReason::SourceError);
}

// uses-cert: stamp GOLD 0AA1-3013-6FC4-9E7B
TEST(BtLineTest, WaitsForTheReadingAndGivesUpAfterTheBudget)
{
    Board board;
    board.sources.a2dp.answersFrom = fakes::kLateReading;
    EXPECT_TRUE(std::holds_alternative<LinePass>(
        runDspToBtLine(board.ports)));
    Board silent;
    silent.sources.a2dp.outcome.reset();
    EXPECT_EQ(skipOf(runDspToBtLine(silent.ports)),
        NotRunReason::NoFreshReading);
}

}  // namespace
