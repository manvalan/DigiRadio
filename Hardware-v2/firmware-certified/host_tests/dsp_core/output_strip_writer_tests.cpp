// uses-cert: stamp-file GOLD 10F9-AC34-56DC-AC92
/// @file
/// Host tests of the writer of the v6 output strips.

#include <gtest/gtest.h>

#include "strip_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerOutput;
using dsp::MuteState;
using dsp::mixer::OutputStripWriter;
using dsp::mixer::StereoRouting;
namespace v6 = dsp::v6;

// uses-cert: stamp GOLD 6584-0134-013A-9A27
class OutputStrips : public ::testing::Test {
protected:
    StripChip chip_;
    FakeSpeakerLevel speaker_;
    OutputStripWriter writer_{{chip_.safeload, chip_.delay, speaker_}};
};

// uses-cert: stamp GOLD C31B-F2AF-3FDE-8ED1
TEST_F(OutputStrips, TheSpeakerLevelGoesToItsOwnerAndNotToTheCells)
{
    ASSERT_TRUE(writer_.level(MixerOutput::BtSpeaker,
        stripGain(kStripUnity), stripGain(kStripMinus6)));
    EXPECT_EQ(speaker_.asked,
              std::vector{core::VolumeLevel::make(kStripMinus6).value()});
    EXPECT_TRUE(chip_.bus.writes().empty());
}

// uses-cert: stamp GOLD 97E1-AB26-37DE-03D7
TEST_F(OutputStrips, ARefusalOfTheSpeakerOwnerIsPassedOn)
{
    speaker_.answer = std::unexpected(dsp::DspError::CoreNotRunning);
    const auto done = writer_.level(MixerOutput::BtSpeaker,
        stripGain(kStripUnity), stripGain(kStripMinus6));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error().cause, dsp::DspError::CoreNotRunning);
    EXPECT_FALSE(done.error().reached);
}

// uses-cert: stamp GOLD 5F94-4DD8-16BB-6BF6
TEST_F(OutputStrips, TheEsp32LevelIsSteppedOnItsOwnCells)
{
    ASSERT_TRUE(writer_.level(MixerOutput::Esp32, stripGain(kStripUnity),
                              stripGain(kStripMinus6)));
    const auto left = dsp::addressOf(v6::kCellOutVolEsp32Left);
    const auto right = dsp::addressOf(v6::kCellOutVolEsp32Right);
    EXPECT_EQ(wordsOf(chip_.bus, left).back(), wordAt(kStripMinus6));
    EXPECT_EQ(wordsOf(chip_.bus, right).size(), 2);
    EXPECT_EQ(chip_.logged(kLoggedStepWait),
              chip_.loaded().size() + 1);
    EXPECT_TRUE(speaker_.asked.empty());
}

// uses-cert: stamp GOLD 7D0C-FC9E-3B5A-C7A2
TEST_F(OutputStrips, TheSpeakerMuteIsTheV6OutputMute)
{
    ASSERT_TRUE(writer_.mute(MixerOutput::BtSpeaker, MuteState::Muted));
    const std::vector<Loaded> want{
        {v6::kCellOutputMuteLeft, kWordMuted},
        {v6::kCellOutputMuteRight, kWordMuted}};
    EXPECT_EQ(chip_.loaded(), want);
    EXPECT_EQ(chip_.logged(kLoggedMuteWait), 1);
}

// uses-cert: stamp GOLD D7FA-3232-3C9E-F322
TEST_F(OutputStrips, ARoutingIsTheFourCellsInOneSafeload)
{
    const auto cross = dsp::mixer::crossOf(StereoRouting::Swapped);
    ASSERT_TRUE(writer_.routing(MixerOutput::Toslink, cross));
    const auto first = dsp::addressOf(v6::kCellOutMatrixToslink);
    const auto none = kWordMuted;
    const auto whole = kWordPassing;
    const std::vector<std::int32_t> words{none, whole, whole, none};
    const auto loaded = chip_.loaded();
    ASSERT_EQ(loaded.size(), words.size());
    for (std::size_t at = 0; at < words.size(); ++at) {
        EXPECT_EQ(loaded[at].cell, first + at);
        EXPECT_EQ(loaded[at].word, words[at]);
    }
    EXPECT_EQ(chip_.logged(kLoggedStepWait), 1);
}

// uses-cert: stamp GOLD 8FD5-DAB6-568D-2A3C
TEST_F(OutputStrips, ABusErrorEndsTheRouting)
{
    chip_.bus.failOnCall(1);
    EXPECT_FALSE(writer_.routing(MixerOutput::Esp32,
        dsp::mixer::crossOf(StereoRouting::Mono)));
    EXPECT_EQ(chip_.bus.writes().size(), 1);
}

}  // namespace
