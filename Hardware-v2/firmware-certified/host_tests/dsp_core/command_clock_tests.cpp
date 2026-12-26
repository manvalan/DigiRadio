// uses-cert: stamp-file GOLD 3169-195B-1C76-2814
/// @file
/// Host tests of the longest time of each kind of command.

#include <gtest/gtest.h>

#include <chrono>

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

/// Every mixer command with the kind it must have.
// uses-cert: stamp GOLD 5100-4CC5-7185-13DD
void expectMixKinds()
{
    using dsp::mixer::MixCommand;
    const auto radio = dsp::mixer::FactoryScene::Radio;
    EXPECT_EQ(dsp::kindOf(MixCommand{dsp::mixer::EditScene{}}),
              CommandKind::Scene);
    EXPECT_EQ(dsp::kindOf(MixCommand{dsp::mixer::RecallScene{
                  dsp::mixer::SceneId{radio},
                  dsp::mixer::factoryScene(radio)}}),
              CommandKind::Scene);
    EXPECT_EQ(dsp::kindOf(MixCommand{dsp::mixer::ShapeEq{
                  dsp::factoryCurve(dsp::FactoryPreset::Rock), {}}}),
              CommandKind::Curve);
    EXPECT_EQ(dsp::kindOf(MixCommand{dsp::mixer::LoadCorrection{
                  dsp::SpeakerCorrection::flat(dsp::MixerOutput::Esp32)}}),
              CommandKind::Correction);
}

}  // namespace

// uses-cert: stamp GOLD 37B0-6B03-21F3-7AA1
TEST(CommandClock, EveryKindStartsAtZero)
{
    const Timed timed;
    for (auto kind : {CommandKind::Curve, CommandKind::Scene,
                      CommandKind::Route, CommandKind::Volume,
                      CommandKind::Correction, CommandKind::Other}) {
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

// uses-cert: stamp GOLD F0D4-2C01-5F71-3DA5
TEST(CommandClock, EveryCommandTypeHasItsKind)
{
    EXPECT_EQ(dsp::kindOf(dsp::SetVolumeDb{}), CommandKind::Volume);
    EXPECT_EQ(dsp::kindOf(dsp::Mute{}), CommandKind::Other);
    EXPECT_EQ(dsp::kindOf(dsp::Unmute{}), CommandKind::Other);
    EXPECT_EQ(dsp::kindOf(dsp::SetSourceIndex{}), CommandKind::Route);
    EXPECT_EQ(dsp::kindOf(dsp::ChangeFeature{dsp::ProfileBands{}}),
              CommandKind::Curve);
    expectMixKinds();
}
