// uses-cert: stamp-file GOLD C711-B47B-723D-F6BD
/// @file
/// L1: from the tuner to the DSP.

#include <gtest/gtest.h>

#include "atest/lines.hpp"
#include "fake_board.hpp"

namespace {

using namespace atest;
using atest::fakes::Board;

// uses-cert: stamp GOLD 4633-AE93-D7BD-D6F3
FailReason failureOf(const LineResult& result)
{
    return std::get<LineFail>(result).why;
}

// uses-cert: stamp GOLD FC24-CC03-5FC8-C673
TEST(RadioLineTest, PassesWhenTheToneComesAndGoes)
{
    Board board;
    const LineResult result = runRadioLine(board.ports);
    ASSERT_TRUE(std::holds_alternative<LinePass>(result));
    const Contrast seen = *std::get<LinePass>(result).seen;
    EXPECT_EQ(seen.on.left, fakes::kLoud);
    EXPECT_EQ(seen.muted->left, fakes::kQuiet);
}

// uses-cert: stamp GOLD D853-1A51-8916-E557
TEST(RadioLineTest, MutesTheSpeakerAndStopsTheTone)
{
    Board board;
    static_cast<void>(runRadioLine(board.ports));
    EXPECT_EQ(board.sound.output, dsp::MuteState::Muted);
    EXPECT_FALSE(board.sound.tunerTone);
    EXPECT_EQ(board.sources.radio.stops, 1);
}

// uses-cert: stamp GOLD 7BCD-2986-EF3F-0AA1
TEST(RadioLineTest, FailsBelowTheThreshold)
{
    Board board;
    board.dsp.script.loud = fakes::kTooFaint;
    EXPECT_EQ(failureOf(runRadioLine(board.ports)),
        FailReason::BelowThreshold);
}

// uses-cert: stamp GOLD 2181-36AD-17DF-1D84
TEST(RadioLineTest, FailsWithoutContrast)
{
    Board board;
    board.dsp.script.quiet = fakes::kShallowQuiet;
    EXPECT_EQ(
        failureOf(runRadioLine(board.ports)), FailReason::NoContrast);
}

// uses-cert: stamp GOLD 7363-9BC7-1056-A025
TEST(RadioLineTest, ASourceErrorFailsAndStillStopsTheTone)
{
    Board board;
    board.sources.radio.broken = true;
    EXPECT_EQ(
        failureOf(runRadioLine(board.ports)), FailReason::SourceError);
    EXPECT_EQ(board.sources.radio.stops, 1);
    EXPECT_TRUE(board.dsp.asked.empty());
}

// uses-cert: stamp GOLD B74A-2E4F-A5C0-07D3
TEST(RadioLineTest, ADspErrorFailsAndStillStopsTheTone)
{
    Board board;
    board.dsp.script.measureError = dsp::ProbeError::Timeout;
    EXPECT_EQ(failureOf(runRadioLine(board.ports)), FailReason::DspError);
    EXPECT_FALSE(board.sound.tunerTone);
}

// uses-cert: stamp GOLD C447-542A-E94D-2B7C
TEST(RadioLineTest, ABusyProbeIsNotRun)
{
    Board board;
    board.dsp.script.measureError = dsp::ProbeError::Busy;
    const LineResult result = runRadioLine(board.ports);
    EXPECT_EQ(std::get<LineNotRun>(result).why, NotRunReason::Busy);
}

}  // namespace
