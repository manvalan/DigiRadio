// uses-cert: stamp-file GOLD 69DE-58F3-EEB7-282D
/// @file
/// Host tests of the types, the capabilities and the state of the mixer.

#include <gtest/gtest.h>

#include "dsp/mixer_inputs.hpp"
#include "mixer_test_states.hpp"

namespace {

using dsp::LevelKind;
using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::MuteKind;

/// The refusal of those parts for program v5.1.
// uses-cert: stamp GOLD 1428-CE97-DCBD-8350
dsp::MixerRefusal refusalOf(const dsp::MixerStateParts& parts)
{
    return dsp::MixerState::make(parts, dsp::kProgramV51Mixer).error();
}

}  // namespace

/// Every input has a ramped mute and the trim range; only one is heard.
// uses-cert: stamp GOLD 483F-775C-C07F-136F
TEST(MixerCapabilities, InputsOfProgramV51AreVariable)
{
    for (const auto& strip : dsp::kProgramV51Mixer.inputs) {
        EXPECT_EQ(strip.level, LevelKind::Variable);
        EXPECT_EQ(strip.mute, MuteKind::Ramped);
        EXPECT_EQ(strip.span.lowest, core::TrimGainRange::kMin);
        EXPECT_EQ(strip.span.highest, core::TrimGainRange::kMax);
    }
    EXPECT_EQ(dsp::kProgramV51Mixer.sum, dsp::SumKind::OneAtATime);
}

/// The speaker is variable; the two line outputs are fixed and not mutable.
// uses-cert: stamp GOLD AF05-27DB-95C0-2A95
TEST(MixerCapabilities, OnlyTheSpeakerOutputOfProgramV51Moves)
{
    const auto& [speaker, toslink, esp32] = dsp::kProgramV51Mixer.outputs;
    EXPECT_EQ(speaker.level, LevelKind::Variable);
    EXPECT_EQ(speaker.mute, MuteKind::Ramped);
    EXPECT_EQ(speaker.span.highest, core::VolumeRange::kMax);
    for (const auto& line : {toslink, esp32}) {
        EXPECT_EQ(line.level, LevelKind::Fixed);
        EXPECT_EQ(line.mute, MuteKind::Unavailable);
    }
}

/// The state gives back each strip and the listened input.
// uses-cert: stamp GOLD E3F3-238B-4CD7-7628
TEST(MixerState, HoldsItsStrips)
{
    const auto state = dsp::test::usualState();
    EXPECT_EQ(state.input(MixerInput::Esp32).level.value(),
              dsp::test::kEsp32Trim);
    EXPECT_EQ(state.output(MixerOutput::BtSpeaker).level.value(),
              dsp::test::kSpeakerLevel);
    EXPECT_EQ(state.listening(), MixerInput::Radio);
    EXPECT_EQ(state.listeningTo(MixerInput::Bluetooth).listening(),
              MixerInput::Bluetooth);
}

/// A line output away from its fixed level does not exist.
// uses-cert: stamp GOLD 94C3-6E90-0DB9-9D60
TEST(MixerState, RefusesAMovedLineOutput)
{
    auto parts = dsp::test::usualParts();
    parts.outputs.back().level =
        core::VolumeLevel::make(dsp::test::kLineOffLevel).value();
    EXPECT_EQ(refusalOf(parts), dsp::MixerRefusal::OutOfRange);
}

/// Nor does a muted output that cannot be muted.
// uses-cert: stamp GOLD E2FC-66FA-B02B-7C7C
TEST(MixerState, RefusesAMutedLineOutput)
{
    auto parts = dsp::test::usualParts();
    parts.outputs.back().mute = dsp::MuteState::Muted;
    EXPECT_EQ(refusalOf(parts), dsp::MixerRefusal::NoMute);
}

/// An input outside the span of the program does not exist either.
// uses-cert: stamp GOLD 308E-1A83-01BB-E681
TEST(MixerState, RefusesAnInputOutsideItsSpan)
{
    auto capabilities = dsp::kProgramV51Mixer;
    capabilities.inputs.front().span.highest = dsp::test::kRadioTrim
        - dsp::test::kBluetoothTrim;
    const auto made =
        dsp::MixerState::make(dsp::test::usualParts(), capabilities);
    ASSERT_FALSE(made);
    EXPECT_EQ(made.error(), dsp::MixerRefusal::OutOfRange);
}

/// The inputs of the mixer are those of the trims and of the selector.
// uses-cert: stamp GOLD 8ECD-1EAF-592E-FAED
TEST(MixerInputs, ConvertBothWays)
{
    for (const auto input :
         {MixerInput::Radio, MixerInput::Bluetooth, MixerInput::Esp32}) {
        EXPECT_EQ(dsp::mixerInputOf(dsp::sourceIndexOf(input)), input);
    }
    EXPECT_EQ(dsp::trimInputOf(MixerInput::Esp32), dsp::TrimInput::Esp32);
    EXPECT_EQ(dsp::trimInputOf(MixerInput::Bluetooth),
              dsp::TrimInput::Bluetooth);
    EXPECT_EQ(dsp::sourceIndexOf(MixerInput::Esp32), dsp::SourceIndex::Esp32);
    EXPECT_FALSE(dsp::mixerInputOf(dsp::SourceIndex::Beep));
}
