// uses-cert: stamp-file GOLD 279D-50C1-A8EC-47EB
/// @file
/// Host tests of the longest time of each kind of command.

#include <gtest/gtest.h>

#include <chrono>
#include <vector>

#include "command_clock_test_constants.hpp"
#include "dsp/command_clock.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "fakes.hpp"

namespace {

using dsp::CommandKind;
using std::chrono::milliseconds;
using Ms = core::Delay<core::ms>;

/// A command clock over a fake time.
// uses-cert: stamp GOLD 8E95-9EB1-C20E-D9D7
struct Timed {
    dsp::fakes::FakeDspClock time;
    dsp::CommandClock clock{time};

    /// One command of the kind taking this long.
    // uses-cert: stamp GOLD FE2F-3A31-CEDA-967F
    void serve(CommandKind kind, milliseconds took)
    {
        const auto started = clock.start();
        time.advance(took);
        clock.finish(kind, started);
    }

    /// The longest of the kind.
    // uses-cert: stamp GOLD F476-DEDA-422A-D253
    [[nodiscard]] Ms longest(CommandKind kind) const
    {
        return clock.longest().of(kind);
    }
};

/// A command and the kind it must have.
// uses-cert: stamp GOLD 4DA7-5904-79F5-1854
struct Named {
    dsp::AudioCommand command;
    CommandKind kind;
};

/// The level trim of an input, a change of the paths.
// uses-cert: stamp GOLD B0E0-054C-CFE1-C736
dsp::SetSourceTrim someTrim()
{
    return {dsp::TrimInput::Radio, dsp::TrimGain::make(0).value()};
}

/// The delay of the optical output, a change of the paths.
// uses-cert: stamp GOLD 901A-38D2-7EEA-781F
dsp::SetToslinkDelay someDelay()
{
    return {dsp::ToslinkDelay::make(milliseconds{0}).value()};
}

/// The commands of the mixer, each under its own wait.
// uses-cert: stamp GOLD 71A8-B78A-601F-372F
std::vector<Named> mixNamed()
{
    using dsp::mixer::MixCommand;
    const auto radio = dsp::mixer::FactoryScene::Radio;
    return {
        {MixCommand{dsp::mixer::EditScene{}}, CommandKind::Scene},
        {MixCommand{dsp::mixer::RecallScene{dsp::mixer::SceneId{radio},
             dsp::mixer::factoryScene(radio)}},
         CommandKind::Scene},
        {MixCommand{dsp::mixer::ShapeEq{
             dsp::factoryCurve(dsp::FactoryPreset::Rock), {}}},
         CommandKind::Curve},
        {MixCommand{dsp::mixer::LoadCorrection{
             dsp::SpeakerCorrection::flat(dsp::MixerOutput::Esp32)}},
         CommandKind::Correction}};
}

/// Every command some adapter sends under a declared wait, but the mixer's.
// uses-cert: stamp GOLD A1C3-D284-AE52-C89F
std::vector<Named> waitedNamed()
{
    return {{dsp::SetVolumeDb{}, CommandKind::Volume},
        {dsp::Mute{}, CommandKind::Switch},
        {dsp::Unmute{}, CommandKind::Switch},
        {dsp::SetSourceIndex{}, CommandKind::Route},
        {dsp::PathCommand{dsp::SetOutputMute{}}, CommandKind::Sound},
        {dsp::PathCommand{someTrim()}, CommandKind::Sound},
        {dsp::PathCommand{someDelay()}, CommandKind::Sound},
        {dsp::ChangeFeature{dsp::ProfileBands{}}, CommandKind::Curve},
        {dsp::ApplySourceSound{{}, someTrim(), {}}, CommandKind::Profile}};
}

/// The commands no adapter sends: they have no wait to be named after.
// uses-cert: stamp GOLD 747E-739C-ADBD-BC1E
std::vector<dsp::AudioCommand> unwaited()
{
    const auto level = dsp::EnhanceLevel::make(0).value();
    const dsp::MatrixSetting matrix{dsp::Balance::make(0).value(),
        dsp::StereoWidth::make(1).value(), dsp::MonoMode::Off};
    return {dsp::SoundCommand{dsp::SetLoudness{}},
        dsp::SoundCommand{dsp::SetBassBoost{level}},
        dsp::SoundCommand{dsp::SetSpread{level}},
        dsp::SoundCommand{dsp::SetMatrix{matrix}},
        dsp::SoundCommand{dsp::LoadCompressor{}},
        dsp::PathCommand{dsp::SetDucking{
            dsp::DuckState::Off, dsp::DuckDepth::make(0).value()}},
        dsp::PathCommand{dsp::SelectTestSignal{}}};
}

/// Each command of the list has its kind.
// uses-cert: stamp GOLD E2BD-BDF4-639C-12F0
void expectKinds(const std::vector<Named>& named)
{
    for (std::size_t at = 0; at < named.size(); ++at) {
        EXPECT_EQ(dsp::kindOf(named[at].command), named[at].kind) << at;
    }
}

}  // namespace

// uses-cert: stamp GOLD 94E9-CC15-9B05-9E2B
TEST(CommandClock, EveryKindStartsAtZero)
{
    const Timed timed;
    for (auto kind : {CommandKind::Curve, CommandKind::Scene,
                      CommandKind::Route, CommandKind::Volume,
                      CommandKind::Correction, CommandKind::Switch,
                      CommandKind::Sound, CommandKind::Profile,
                      CommandKind::Other}) {
        EXPECT_EQ(timed.longest(kind), Ms{0});
    }
}

// uses-cert: stamp GOLD 9523-F7E6-FABF-7A86
TEST(CommandClock, KeepsTheLongestOfAKind)
{
    Timed timed;
    timed.serve(CommandKind::Curve, dsp::test::kQuickCommand);
    timed.serve(CommandKind::Curve, dsp::test::kSlowCommand);
    EXPECT_EQ(timed.longest(CommandKind::Curve),
              core::fromChrono<core::ms>(dsp::test::kSlowCommand));
}

// uses-cert: stamp GOLD E2DF-1570-E5DD-FB62
TEST(CommandClock, AShorterLaterCommandDoesNotLowerIt)
{
    Timed timed;
    timed.serve(CommandKind::Volume, dsp::test::kSlowCommand);
    timed.serve(CommandKind::Volume, dsp::test::kQuickCommand);
    EXPECT_EQ(timed.longest(CommandKind::Volume),
              core::fromChrono<core::ms>(dsp::test::kSlowCommand));
}

// uses-cert: stamp GOLD 5BA0-7A2C-A053-6A45
TEST(CommandClock, KindsDoNotMix)
{
    Timed timed;
    timed.serve(CommandKind::Scene, dsp::test::kSlowCommand);
    timed.serve(CommandKind::Route, dsp::test::kQuickCommand);
    EXPECT_EQ(timed.longest(CommandKind::Route),
              core::fromChrono<core::ms>(dsp::test::kQuickCommand));
    EXPECT_EQ(timed.longest(CommandKind::Curve), Ms{0});
    EXPECT_EQ(timed.longest(CommandKind::Correction), Ms{0});
}

// uses-cert: stamp GOLD 8771-2CC2-D074-3720
TEST(CommandClock, EveryCommandWithAWaitIsNamedAfterIt)
{
    expectKinds(waitedNamed());
    expectKinds(mixNamed());
}

// uses-cert: stamp GOLD B8DD-47F9-7F07-0226
TEST(CommandClock, OnlyCommandsNoAdapterSendsAreOther)
{
    const auto commands = unwaited();
    for (std::size_t at = 0; at < commands.size(); ++at) {
        EXPECT_EQ(dsp::kindOf(commands[at]), CommandKind::Other) << at;
    }
}
