// uses-cert: stamp-file GOLD 76D2-69C6-ED10-DBDA
/// @file
/// L3 and L4: between the DSP and the ESP32.

#include <gtest/gtest.h>

#include "atest/audio_test_constants.hpp"
#include "atest/lines.hpp"
#include "fake_board.hpp"

namespace {

using namespace atest;
using atest::fakes::Board;

// uses-cert: stamp GOLD 9097-F228-1A04-B0C8
FailReason failureOf(const LineResult& result)
{
    return std::get<LineFail>(result).why;
}

// uses-cert: stamp GOLD 4577-774A-7BD4-6181
NotRunReason skipOf(const LineResult& result)
{
    return std::get<LineNotRun>(result).why;
}

// uses-cert: stamp GOLD E66C-2B0D-4076-82BF
aio::ListenReport failed(aio::I2sProbeFailure why)
{
    return {aio::ProbeFail{why}, std::nullopt};
}

// uses-cert: stamp GOLD A8ED-1A86-2E61-24AF
TEST(Esp32LineTest, BothAreNotRunWithTheOptionOffAndTouchNothing)
{
    Board board;
    board.conditions.i2sOn = false;
    EXPECT_EQ(skipOf(runDspToEsp32Line(board.ports)),
        NotRunReason::I2sOptionOff);
    EXPECT_EQ(skipOf(runEsp32ToDspLine(board.ports)),
        NotRunReason::I2sOptionOff);
    EXPECT_EQ(board.dsp.asked.size(), 0);
    EXPECT_EQ(board.sound.signal, dsp::TestSignal::Programme);
    EXPECT_EQ(board.sound.i2s.listens + board.sound.i2s.plays, 0);
}

// uses-cert: stamp GOLD BB67-F901-0531-4B36
TEST(Esp32LineTest, ListensToTheDspToneWithTheSpeakerMuted)
{
    Board board;
    const aio::ToneLevels tone{fakes::kHeardTone, fakes::kHeardTone};
    const aio::ToneLevels rms{fakes::kHeardRms, fakes::kHeardRms};
    board.sources.i2s.heard.reading = aio::ToneReading{rms, tone};
    const LineResult result = runDspToEsp32Line(board.ports);
    ASSERT_TRUE(std::holds_alternative<LinePass>(result));
    EXPECT_EQ(std::get<LinePass>(result).seen->on.left, fakes::kHeardTone);
    EXPECT_EQ(board.sound.signal, dsp::TestSignal::Tone);
    EXPECT_EQ(board.sound.output, dsp::MuteState::Muted);
}

// uses-cert: stamp GOLD 4EC2-8145-3D4C-D2A1
TEST(Esp32LineTest, WhatTheEsp32SaysBecomesTheResult)
{
    Board board;
    auto& heard = board.sources.i2s.heard;
    heard = failed(aio::I2sProbeFailure::Silent);
    EXPECT_EQ(failureOf(runDspToEsp32Line(board.ports)),
        FailReason::I2sSilent);
    heard = failed(aio::I2sProbeFailure::OneChannelSilent);
    EXPECT_EQ(failureOf(runDspToEsp32Line(board.ports)),
        FailReason::I2sSilent);
    heard = failed(aio::I2sProbeFailure::NoClock);
    EXPECT_EQ(failureOf(runDspToEsp32Line(board.ports)),
        FailReason::SourceError);
    heard = failed(aio::I2sProbeFailure::WrongFrequency);
    EXPECT_EQ(failureOf(runDspToEsp32Line(board.ports)),
        FailReason::BelowThreshold);
}

// uses-cert: stamp GOLD 1FA3-A872-EC02-7B54
TEST(Esp32LineTest, WhatCannotBeTriedIsNotRun)
{
    Board board;
    auto& heard = board.sources.i2s.heard;
    heard = {aio::ProbeNotRun{aio::I2sProbeSkip::DspNotRunning}, {}};
    EXPECT_EQ(skipOf(runDspToEsp32Line(board.ports)),
        NotRunReason::DspNotRunning);
    heard = {aio::ProbeNotRun{aio::I2sProbeSkip::Busy}, {}};
    EXPECT_EQ(
        skipOf(runDspToEsp32Line(board.ports)), NotRunReason::Busy);
    heard = {aio::ProbeNotRun{aio::I2sProbeSkip::OptionOff}, {}};
    EXPECT_EQ(skipOf(runDspToEsp32Line(board.ports)),
        NotRunReason::I2sOptionOff);
}

// uses-cert: stamp GOLD C30C-7738-C353-29DF
TEST(Esp32LineTest, ReadsTheDspInputWhileTheEsp32Plays)
{
    Board board;
    const LineResult result = runEsp32ToDspLine(board.ports);
    ASSERT_TRUE(std::holds_alternative<LinePass>(result));
    EXPECT_EQ(std::get<LinePass>(result).seen->muted->left, fakes::kQuiet);
    ASSERT_EQ(board.dsp.asked.size(), 2);
    EXPECT_EQ(board.dsp.asked.back().after, kEsp32ProbeDelay);
    EXPECT_EQ(board.sound.output, dsp::MuteState::Muted);
    EXPECT_EQ(board.sound.signal, dsp::TestSignal::Programme);
}

// uses-cert: stamp GOLD A482-E079-0188-510E
TEST(Esp32LineTest, APlayThatFailsFailsTheLine)
{
    Board board;
    board.sources.i2s.sent = aio::ProbeFail{aio::I2sProbeFailure::IoFailed};
    EXPECT_EQ(failureOf(runEsp32ToDspLine(board.ports)),
        FailReason::SourceError);
    board.sources.i2s.sent = aio::ProbeNotRun{aio::I2sProbeSkip::Busy};
    EXPECT_EQ(
        skipOf(runEsp32ToDspLine(board.ports)), NotRunReason::Busy);
}

}  // namespace
