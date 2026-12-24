// uses-cert: stamp-file GOLD ED85-292D-B469-532B
/// @file
/// Host tests of the rules of the mixer and of its names.

#include <gtest/gtest.h>

#include <variant>
#include <vector>

#include "dsp/mixer_names.hpp"
#include "dsp/mixer_rules.hpp"
#include "mixer_test_states.hpp"

namespace {

using dsp::MixerChange;
using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::MixerRefusal;
using dsp::MuteState;
namespace mix = dsp::mixer;

/// What the rules of program v5.1 make of those changes to that state.
// uses-cert: stamp GOLD 48F3-98AC-395C-8FFF
std::expected<dsp::MixerOutcome, MixerRefusal> applied(
    const dsp::MixerState& state, const std::vector<MixerChange>& changes)
{
    const dsp::MixerRules rules{dsp::kProgramV51Mixer};
    return rules.apply(state, changes);
}

/// The refusal of those changes to the usual state.
// uses-cert: stamp GOLD 83AC-E164-4A3F-EF6B
MixerRefusal refusalOf(const std::vector<MixerChange>& changes)
{
    return applied(dsp::test::usualState(), changes).error();
}

/// The only action of an outcome, if it is of that kind.
template <typename Action>
// uses-cert: stamp GOLD CAC0-9191-4C88-8E7B
const Action* onlyAction(const dsp::MixerOutcome& outcome)
{
    return outcome.actions.size() == 1
        ? std::get_if<Action>(&outcome.actions.front())
        : nullptr;
}

/// The usual state with the input muted.
// uses-cert: stamp GOLD 3848-4734-CD52-C922
dsp::MixerState withMuted(MixerInput input)
{
    const auto done = applied(dsp::test::usualState(),
        {mix::SetInputMute{input, MuteState::Muted}});
    return done.value().state;
}

}  // namespace

/// The level of any input is its trim, listened or not.
// uses-cert: stamp GOLD F61B-6E41-974B-A7CF
TEST(MixerRules, InputLevelIsATrim)
{
    const auto done = applied(dsp::test::usualState(),
        {mix::SetInputLevel{MixerInput::Esp32, dsp::test::kNewTrim}});
    ASSERT_TRUE(done);
    const auto* trim = onlyAction<dsp::SetSourceTrim>(*done);
    ASSERT_NE(trim, nullptr);
    EXPECT_EQ(trim->input, dsp::TrimInput::Esp32);
    EXPECT_DOUBLE_EQ(trim->gain.decibels(), dsp::test::kNewTrimDb);
    EXPECT_EQ(done->state.input(MixerInput::Esp32).level.value(),
              dsp::test::kNewTrim);
}

/// Muting the listened input closes the source; unmuting opens it.
// uses-cert: stamp GOLD A1F3-B1FD-4D80-74C1
TEST(MixerRules, MuteOfTheListenedInputIsTheSourceMute)
{
    const auto muted = applied(dsp::test::usualState(),
        {mix::SetInputMute{MixerInput::Radio, MuteState::Muted}});
    ASSERT_TRUE(muted);
    EXPECT_NE(onlyAction<dsp::Mute>(*muted), nullptr);
    const auto open = applied(muted->state,
        {mix::SetInputMute{MixerInput::Radio, MuteState::Passing}});
    ASSERT_TRUE(open);
    EXPECT_NE(onlyAction<dsp::Unmute>(*open), nullptr);
}

/// What a strip already has is asked for nothing.
// uses-cert: stamp GOLD E751-F3D1-3E1D-37EA
TEST(MixerRules, TheValueAStripAlreadyHasGivesNoAction)
{
    const auto done = applied(dsp::test::usualState(),
        {mix::SetInputLevel{MixerInput::Radio, dsp::test::kRadioTrim},
         mix::SetInputMute{MixerInput::Radio, MuteState::Passing},
         mix::SetOutputLevel{
             MixerOutput::BtSpeaker, dsp::test::kSpeakerLevel},
         mix::SetOutputMute{MixerOutput::BtSpeaker, MuteState::Passing}});
    ASSERT_TRUE(done);
    EXPECT_TRUE(done->actions.empty());
    EXPECT_EQ(done->state, dsp::test::usualState());
}

/// The mute of another input is only remembered.
// uses-cert: stamp GOLD 1925-2DFD-3957-1FA7
TEST(MixerRules, MuteOfAnotherInputTouchesNothing)
{
    const auto done = applied(dsp::test::usualState(),
        {mix::SetInputMute{MixerInput::Bluetooth, MuteState::Muted}});
    ASSERT_TRUE(done);
    EXPECT_TRUE(done->actions.empty());
    EXPECT_EQ(done->state.input(MixerInput::Bluetooth).mute,
              MuteState::Muted);
}

/// A muted input that becomes the listened one stays silent.
// uses-cert: stamp GOLD B810-6B5B-4DE8-8C6A
TEST(MixerRules, ListeningToAMutedInputKeepsTheSourceClosed)
{
    const auto done = dsp::afterListenedChanged(
        withMuted(MixerInput::Bluetooth), MixerInput::Bluetooth);
    EXPECT_EQ(done.state.listening(), MixerInput::Bluetooth);
    EXPECT_NE(onlyAction<dsp::Mute>(done), nullptr);
    const auto back =
        dsp::afterListenedChanged(done.state, MixerInput::Radio);
    EXPECT_NE(onlyAction<dsp::Unmute>(back), nullptr);
}

/// The speaker level is the master volume.
// uses-cert: stamp GOLD B3C1-2FBF-D1D4-A792
TEST(MixerRules, SpeakerLevelIsTheVolume)
{
    const auto done = applied(dsp::test::usualState(),
        {mix::SetOutputLevel{
            MixerOutput::BtSpeaker, dsp::test::kNewSpeakerLevel}});
    ASSERT_TRUE(done);
    const auto* volume = onlyAction<dsp::SetVolumeDb>(*done);
    ASSERT_NE(volume, nullptr);
    EXPECT_DOUBLE_EQ(volume->db, dsp::test::kNewSpeakerDb);
    EXPECT_EQ(done->state.output(MixerOutput::BtSpeaker).level.value(),
              dsp::test::kNewSpeakerLevel);
}

/// The speaker mute is the output mute.
// uses-cert: stamp GOLD 8CC9-08B7-6F06-4ACC
TEST(MixerRules, SpeakerMuteIsTheOutputMute)
{
    const auto done = applied(dsp::test::usualState(),
        {mix::SetOutputMute{MixerOutput::BtSpeaker, MuteState::Muted}});
    ASSERT_TRUE(done);
    const auto* mute = onlyAction<dsp::SetOutputMute>(*done);
    ASSERT_NE(mute, nullptr);
    EXPECT_EQ(mute->state, MuteState::Muted);
}

/// The line outputs have no level and no mute.
// uses-cert: stamp GOLD CBE6-3BA3-999D-D777
TEST(MixerRules, LineOutputsAreRefused)
{
    for (const auto line : {MixerOutput::Toslink, MixerOutput::Esp32}) {
        EXPECT_EQ(refusalOf({mix::SetOutputLevel{line,
                      dsp::test::kLineLevel}}),
                  MixerRefusal::FixedLevel);
        EXPECT_EQ(refusalOf({mix::SetOutputMute{line, MuteState::Muted}}),
                  MixerRefusal::NoMute);
    }
}

/// There is no command for a line output, whatever a table says.
// uses-cert: stamp GOLD 766B-25A5-D68B-36CD
TEST(MixerRules, NeverPretendsToMoveALineOutput)
{
    auto capabilities = dsp::kProgramV51Mixer;
    capabilities.outputs.back() = dsp::kSpeakerStripV51;
    const dsp::MixerRules rules{capabilities};
    const std::vector<MixerChange> level{mix::SetOutputLevel{
        MixerOutput::Esp32, dsp::test::kLineLevel}};
    const std::vector<MixerChange> mute{
        mix::SetOutputMute{MixerOutput::Esp32, MuteState::Muted}};
    const auto state = dsp::test::usualState();
    EXPECT_EQ(rules.apply(state, level).error(), MixerRefusal::FixedLevel);
    EXPECT_EQ(rules.apply(state, mute).error(), MixerRefusal::NoMute);
}

/// An input that cannot be muted is not.
// uses-cert: stamp GOLD 20CA-5E13-05EE-D138
TEST(MixerRules, RefusesAMuteTheTableDoesNotHave)
{
    auto capabilities = dsp::kProgramV51Mixer;
    capabilities.inputs.front().mute = dsp::MuteKind::Unavailable;
    const dsp::MixerRules rules{capabilities};
    const std::vector<MixerChange> mute{
        mix::SetInputMute{MixerInput::Radio, MuteState::Muted}};
    EXPECT_EQ(rules.apply(dsp::test::usualState(), mute).error(),
              MixerRefusal::NoMute);
}

/// Levels outside the span of the strip are refused.
// uses-cert: stamp GOLD 0648-CDB8-6EDD-F43A
TEST(MixerRules, RefusesLevelsOutOfRange)
{
    for (const auto level :
         {dsp::test::kTrimTooLoud, dsp::test::kTrimTooSoft}) {
        EXPECT_EQ(refusalOf({mix::SetInputLevel{MixerInput::Radio, level}}),
                  MixerRefusal::OutOfRange);
    }
    EXPECT_EQ(refusalOf({mix::SetOutputLevel{
                  MixerOutput::BtSpeaker, dsp::test::kSpeakerTooLoud}}),
              MixerRefusal::OutOfRange);
}

/// Several changes are carried out in the order given.
// uses-cert: stamp GOLD D8EE-57D4-62F1-C292
TEST(MixerRules, KeepsTheOrderOfTheActions)
{
    const auto done = applied(dsp::test::usualState(),
        {mix::SetOutputMute{MixerOutput::BtSpeaker, MuteState::Muted},
         mix::SetInputLevel{MixerInput::Radio, dsp::test::kNewTrim}});
    ASSERT_TRUE(done);
    ASSERT_EQ(done->actions.size(), 2);
    EXPECT_TRUE(std::holds_alternative<dsp::SetOutputMute>(
        done->actions.front()));
    EXPECT_TRUE(std::holds_alternative<dsp::SetSourceTrim>(
        done->actions.back()));
}

/// One refused change refuses the whole list: no state, no action.
// uses-cert: stamp GOLD 1401-5795-D887-3B4D
TEST(MixerRules, AllOrNothing)
{
    const auto done = applied(dsp::test::usualState(),
        {mix::SetInputLevel{MixerInput::Radio, dsp::test::kNewTrim},
         mix::SetOutputMute{MixerOutput::Toslink, MuteState::Muted}});
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), MixerRefusal::NoMute);
}

/// The names of the refusals in the JSON of the app.
// uses-cert: stamp GOLD B66A-E826-11D2-5819
TEST(MixerNames, Refusals)
{
    EXPECT_EQ(dsp::nameOf(MixerRefusal::FixedLevel), "fixed_level");
    EXPECT_EQ(dsp::nameOf(MixerRefusal::NoMute), "no_mute");
    EXPECT_EQ(dsp::nameOf(MixerRefusal::OutOfRange), "out_of_range");
    EXPECT_EQ(dsp::nameOf(MixerRefusal::AnalogOff), "analog_off");
    EXPECT_EQ(dsp::nameOf(MixerRefusal::Busy), "busy");
}

/// The names of the strips and of what they can do.
// uses-cert: stamp GOLD D541-C0E7-8A99-AF6D
TEST(MixerNames, StripsAndKinds)
{
    EXPECT_EQ(dsp::nameOf(MixerInput::Radio), "radio");
    EXPECT_EQ(dsp::nameOf(MixerInput::Bluetooth), "bluetooth");
    EXPECT_EQ(dsp::nameOf(MixerInput::Esp32), "esp32");
    EXPECT_EQ(dsp::nameOf(MixerOutput::BtSpeaker), "bt_speaker");
    EXPECT_EQ(dsp::nameOf(MixerOutput::Toslink), "toslink");
    EXPECT_EQ(dsp::nameOf(MixerOutput::Esp32), "esp32");
    EXPECT_EQ(dsp::nameOf(dsp::LevelKind::Variable), "variable");
    EXPECT_EQ(dsp::nameOf(dsp::LevelKind::Fixed), "fixed");
    EXPECT_EQ(dsp::nameOf(dsp::MuteKind::Ramped), "ramped");
    EXPECT_EQ(dsp::nameOf(dsp::MuteKind::Stored), "stored");
    EXPECT_EQ(dsp::nameOf(dsp::MuteKind::Unavailable), "unavailable");
}
