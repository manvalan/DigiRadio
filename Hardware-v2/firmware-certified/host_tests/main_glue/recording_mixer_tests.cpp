// uses-cert: stamp-file GOLD A562-FB05-41F4-D8B9
/// @file
/// The recording port of the mixer: what counts as a volume command.

#include <gtest/gtest.h>

#include <vector>

#include "main_glue/main_glue_rig.hpp"
#include "main_glue/mixer_glue_constants.hpp"

namespace {

/// A change of the level of the speaker.
// uses-cert: stamp GOLD 5ADD-E3ED-FA4A-8B1E
std::vector<dsp::MixerChange> speakerAt(core::Level<core::ddB> level)
{
    return {dsp::mixer::SetOutputLevel{dsp::MixerOutput::BtSpeaker, level}};
}

/// The volume the radio will save.
// uses-cert: stamp GOLD D3D4-08E3-1BF0-7BF3
core::Level<core::ddB> savedBy(const glue_test::Radio& radio)
{
    return radio.side.library.playback.current().volume().value();
}

}  // namespace

/// A moved speaker level is recorded.
// uses-cert: stamp GOLD FF9B-8FE4-D898-5DE0
TEST(RecordingMixer, RecordsAMovedSpeakerLevel)
{
    glue_test::Board board;
    glue_test::Radio radio(board);

    EXPECT_TRUE(radio.ports.mixer.apply(speakerAt(app_test::kOtherSpeaker)));

    EXPECT_EQ(radio.mixer.applied, 1);
    EXPECT_EQ(savedBy(radio), app_test::kOtherSpeaker);
}

/// The level it already has is no volume command.
// uses-cert: stamp GOLD FD9B-A298-6B58-C2C3
TEST(RecordingMixer, RecordsNothingForTheSameLevel)
{
    glue_test::Board board;
    glue_test::Radio radio(board);
    const auto before = savedBy(radio);
    const auto shown = radio.ports.mixer.view()
        .state.output(dsp::MixerOutput::BtSpeaker).level.value();

    EXPECT_TRUE(radio.ports.mixer.apply(speakerAt(shown)));

    EXPECT_EQ(savedBy(radio), before);
}

/// A refused request records nothing.
// uses-cert: stamp GOLD B1FA-8EBC-DE1A-6524
TEST(RecordingMixer, RecordsNothingWhenRefused)
{
    glue_test::Board board;
    glue_test::Radio radio(board);
    const auto before = savedBy(radio);
    radio.mixer.refusal = dsp::MixerRefusal::AnalogOff;

    const auto applied =
        radio.ports.mixer.apply(speakerAt(app_test::kOtherSpeaker));

    EXPECT_EQ(std::get<dsp::MixerRefusal>(applied.error()),
              dsp::MixerRefusal::AnalogOff);
    EXPECT_EQ(savedBy(radio), before);
}
