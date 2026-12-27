// uses-cert: stamp-file GOLD D29A-CDD1-9D70-193D
/// @file
/// Host tests of the player of the steps of a v6 scene.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "dsp/scene_step_player.hpp"
#include "scene_bench.hpp"
#include "strip_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::MuteState;
using dsp::mixer::OutputPower;
using dsp::mixer::StereoRouting;
namespace scene = dsp::mixer::scene;
namespace v6 = dsp::v6;

/// Power switch that writes into the log of the chip.
// uses-cert: stamp GOLD E570-78DD-8F9E-1488
class FakePowerSwitch : public dsp::mixer::IOutputPowerSwitch {
public:
    // uses-cert: stamp GOLD B2E1-F858-16D4-B030
    explicit FakePowerSwitch(dsp::fakes::CallLog& log) : log_(log) {}

    // uses-cert: stamp GOLD CF29-4695-4F57-A5D7
    std::expected<void, dsp::DspError> set(
        MixerOutput output, OutputPower power) override
    {
        asked.push_back({output, power});
        log_.emplace_back(kLoggedPower);
        return answer;
    }

    std::vector<scene::SwitchOutputPower> asked;
    std::expected<void, dsp::DspError> answer{};

private:
    dsp::fakes::CallLog& log_;
};

// uses-cert: stamp GOLD 72FA-EB5E-A789-2341
class ScenePlayer : public ::testing::Test {
protected:
    StripChip chip_;
    FakeSpeakerLevel speaker_;
    FakePowerSwitch power_{chip_.log};
    dsp::mixer::InputStripWriter inputs_{chip_.safeload, chip_.delay};
    dsp::mixer::OutputStripWriter outputs_{
        {chip_.safeload, chip_.delay, speaker_}};
    scene::SceneStepPlayer player_{{inputs_, outputs_, power_}};

    /// The radio scene with the Bluetooth input open too.
    // uses-cert: stamp GOLD 8750-A120-8453-97E8
    MixScene bothOpen() const
    {
        return radioScene().withInput(MixerInput::Bluetooth,
            {stripGain(kStripUnity), MuteState::Passing});
    }
};

// uses-cert: stamp GOLD 8711-08DF-FBF8-0EED
TEST_F(ScenePlayer, AnInputMoreTakesItsRoomBeforeItRises)
{
    const auto steps = flatSteps(radioScene(), bothOpen());
    ASSERT_TRUE(player_.play(radioScene(), steps));
    const auto loaded = chip_.loaded();
    ASSERT_GT(loaded.size(), 2);
    EXPECT_EQ(loaded.front().cell,
              dsp::addressOf(v6::kCellMixHeadroomRight));
    EXPECT_EQ(loaded.front().word, wordAt(kStripMinus3));
    const auto left = dsp::addressOf(v6::kCellInVolBluetoothLeft);
    EXPECT_EQ(wordsOf(chip_.bus, left).size(), kStepsClosedToUnity);
    EXPECT_EQ(wordsOf(chip_.bus, left).back(), wordAt(kStripUnity));
}

// uses-cert: stamp GOLD 643F-A389-163A-E708
TEST_F(ScenePlayer, PowerStepsGoToThePortAndTheRestToTheCells)
{
    const Steps steps{
        scene::SwitchOutputPower{MixerOutput::Toslink, OutputPower::On},
        scene::WriteOutputRouting{MixerOutput::Toslink,
            dsp::mixer::crossOf(StereoRouting::Mono)},
        scene::WriteOutputMute{MixerOutput::Toslink, MuteState::Passing}};
    ASSERT_TRUE(player_.play(radioScene(), steps));
    EXPECT_EQ(power_.asked, (std::vector{scene::SwitchOutputPower{
        MixerOutput::Toslink, OutputPower::On}}));
    EXPECT_EQ(chip_.log.front(), kLoggedPower);
    EXPECT_EQ(chip_.loaded().back().cell,
              dsp::addressOf(v6::kCellOutMuteToslinkRight));
}

// uses-cert: stamp GOLD F4DE-A038-4F4A-412F
TEST_F(ScenePlayer, AnInputMuteAndTheSpeakerLevelReachTheirWriters)
{
    const Steps steps{
        scene::WriteInputMute{MixerInput::Radio, MuteState::Muted},
        scene::WriteOutputLevel{
            MixerOutput::BtSpeaker, stripGain(kStripMinus6)}};
    ASSERT_TRUE(player_.play(radioScene(), steps));
    EXPECT_EQ(chip_.loaded().front().cell,
              dsp::addressOf(v6::kCellInMuteRadioLeft));
    ASSERT_EQ(speaker_.asked.size(), 1);
    EXPECT_EQ(speaker_.asked.front().value(), kStripMinus6);
}

// uses-cert: stamp GOLD 069F-D8CD-720C-A14E
TEST_F(ScenePlayer, ItStopsAtTheFirstFailureAndNamesTheStep)
{
    power_.answer = std::unexpected(dsp::DspError::NotPowered);
    const scene::SwitchOutputPower second{
        MixerOutput::Toslink, OutputPower::On};
    const Steps steps{
        scene::WriteOutputMute{MixerOutput::Esp32, MuteState::Muted},
        second,
        scene::WriteOutputMute{MixerOutput::Esp32, MuteState::Passing}};
    const auto done = player_.play(radioScene(), steps);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error().step, scene::SceneStep{second});
    EXPECT_EQ(done.error().cause, dsp::DspError::NotPowered);
    EXPECT_EQ(chip_.loaded().size(), 2);
}

// uses-cert: stamp GOLD F9B4-4302-6F90-A62A
TEST_F(ScenePlayer, ABusErrorEndsThePlayAtThatStep)
{
    chip_.bus.failOnCall(1);
    const auto steps = flatSteps(radioScene(), bothOpen());
    const auto done = player_.play(radioScene(), steps);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error().step, steps.front());
    EXPECT_EQ(chip_.bus.writes().size(), 1);
}

// uses-cert: stamp GOLD FE89-48CB-4574-3942
class SceneStepPlayer : public ScenePlayer {
protected:
    /// Plays the one level step with a transfer that fails.
    // uses-cert: stamp GOLD 9FFC-68D5-5E4D-EA71
    std::optional<dsp::mixer::ReachedGain> reachedBy(
        const scene::SceneStep& step, std::size_t transfer)
    {
        chip_.bus.failOnCall(transfer);
        const auto done = player_.play(radioScene(), Steps{step});
        EXPECT_FALSE(done);
        return done ? std::nullopt : done.error().reached;
    }

    /// The last word loaded into that cell.
    // uses-cert: stamp GOLD 2AC4-7933-7E97-8B4C
    std::int32_t lastOf(std::uint16_t cell) const
    {
        return wordsOf(chip_.bus, cell).back();
    }
};

// uses-cert: stamp GOLD 2978-9FBF-9761-312D
TEST_F(SceneStepPlayer, AFailedLevelStepCarriesTheGainReached)
{
    const auto input = reachedBy(
        scene::WriteInputLevel{MixerInput::Radio, stripGain(kStripClosed)},
        (kGlideMiddleStep - 1) * kBusWritesOnePairStep + 1);
    ASSERT_TRUE(input);
    EXPECT_EQ(wordAt(input->lastWritten.value()),
        lastOf(dsp::addressOf(v6::kCellInVolRadioLeft)));
}

// uses-cert: stamp GOLD 5F8D-DE23-46F6-0EC3
TEST_F(SceneStepPlayer, AFailedOutputLevelStepCarriesTheGainReached)
{
    const auto output = reachedBy(
        scene::WriteOutputLevel{MixerOutput::Esp32, stripGain(kStripClosed)},
        (kGlideMiddleStep - 1) * kBusWritesTwoCells + 1);
    ASSERT_TRUE(output);
    EXPECT_EQ(wordAt(output->lastWritten.value()),
        lastOf(dsp::addressOf(v6::kCellOutVolEsp32Left)));
}

// uses-cert: stamp GOLD F165-B5D6-7DD1-FCE6
TEST_F(SceneStepPlayer, AFailedStepThatMovesNoMeasuredGainCarriesNone)
{
    EXPECT_FALSE(reachedBy(
        scene::WriteOutputMute{MixerOutput::Esp32, MuteState::Muted}, 1));
    speaker_.answer = std::unexpected(dsp::DspError::Busy);
    EXPECT_FALSE(reachedBy(scene::WriteOutputLevel{
        MixerOutput::BtSpeaker, stripGain(kStripMinus6)}, 0));
}

}  // namespace
