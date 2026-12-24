// uses-cert: stamp-file GOLD 9EF8-6F06-6C8C-ADB1
/// @file
/// The recording port of the mixer: what counts as a volume command.

#include <gtest/gtest.h>

#include <vector>

#include "main_glue/main_glue_rig.hpp"
#include "main_glue/mixer_glue_constants.hpp"

namespace {

/// A change of the level of the speaker.
// uses-cert: stamp GOLD 7FC7-36A0-BF22-BE29
std::vector<dsp::MixerChange> speakerAt(core::Level<core::ddB> level)
{
    return {dsp::mixer::SetOutputLevel{dsp::MixerOutput::BtSpeaker, level}};
}

/// The volume the radio will save.
// uses-cert: stamp GOLD 33B7-D329-1A9C-DF40
core::Level<core::ddB> savedBy(const glue_test::Radio& radio)
{
    return radio.side.library.playback.current().volume().value();
}

}  // namespace

/// A moved speaker level is recorded.
// uses-cert: stamp GOLD 9066-028F-C2A0-B49C
TEST(RecordingMixer, RecordsAMovedSpeakerLevel)
{
    glue_test::Board board;
    glue_test::Radio radio(board);

    EXPECT_TRUE(radio.ports.mixer.apply(speakerAt(app_test::kOtherSpeaker)));

    EXPECT_EQ(radio.mixer.applied, 1);
    EXPECT_EQ(savedBy(radio), app_test::kOtherSpeaker);
}

/// The level it already has is no volume command.
// uses-cert: stamp GOLD 3100-EA88-32FA-2EFC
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
// uses-cert: stamp GOLD 1DD3-9B23-5D83-3E6A
TEST(RecordingMixer, RecordsNothingWhenRefused)
{
    glue_test::Board board;
    glue_test::Radio radio(board);
    const auto before = savedBy(radio);
    radio.mixer.refusal = dsp::MixerRefusal::AnalogOff;

    const auto applied =
        radio.ports.mixer.apply(speakerAt(app_test::kOtherSpeaker));

    EXPECT_EQ(applied.error(), dsp::MixerRefusal::AnalogOff);
    EXPECT_EQ(savedBy(radio), before);
}
