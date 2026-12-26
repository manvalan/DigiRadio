// uses-cert: stamp-file GOLD 4B7A-62B4-99AE-AD82
/// @file
/// Host tests of the ranged values of the v6 mixer and of the scene ids.

#include <gtest/gtest.h>

#include <variant>

#include "dsp/mix_strips.hpp"
#include "dsp/scene_id.hpp"
#include "mix_scene_test_constants.hpp"

namespace {

using dsp::mixer::ChannelGain;
using dsp::mixer::Headroom;
using dsp::mixer::UserSceneSlot;

}  // namespace

/// A gain goes from the closed level to the highest boost.
// uses-cert: stamp GOLD D943-23A4-0834-2319
TEST(MixChannelGain, AcceptsBothEnds)
{
    EXPECT_TRUE(ChannelGain::make(dsp::test::kGainClosed).has_value());
    EXPECT_TRUE(ChannelGain::make(dsp::test::kGainHighest).has_value());
}

/// Outside the range there is no gain.
// uses-cert: stamp GOLD 8A58-545A-8D7E-B5AB
TEST(MixChannelGain, RefusesOutOfRange)
{
    EXPECT_EQ(ChannelGain::make(dsp::test::kGainTooSoft).error(),
              core::RangeError::BelowMin);
    EXPECT_EQ(ChannelGain::make(dsp::test::kGainTooLoud).error(),
              core::RangeError::AboveMax);
}

/// Only the lowest gain closes a channel.
// uses-cert: stamp GOLD 9D53-379E-A6E7-6226
TEST(MixChannelGain, OnlyTheLowestIsClosed)
{
    EXPECT_EQ(dsp::mixer::kClosedChannel.value(), dsp::test::kGainClosed);
    EXPECT_TRUE(dsp::mixer::isClosed(dsp::mixer::kClosedChannel));
    const auto open = ChannelGain::make(dsp::test::kGainJustOpen).value();
    EXPECT_FALSE(dsp::mixer::isClosed(open));
}

/// The headroom only lowers, down to its floor.
// uses-cert: stamp GOLD 77D0-6976-20AF-7AD1
TEST(MixHeadroom, KeepsItsRange)
{
    EXPECT_TRUE(Headroom::make(dsp::test::kHeadroomLowest).has_value());
    EXPECT_TRUE(Headroom::make(dsp::test::kGainUnity).has_value());
    EXPECT_FALSE(Headroom::make(dsp::test::kHeadroomTooLow).has_value());
    EXPECT_FALSE(Headroom::make(dsp::test::kHeadroomTooHigh).has_value());
}

/// User slots are numbered from one to eight.
// uses-cert: stamp GOLD 762F-E1F6-5168-C8E2
TEST(MixSceneId, UserSlotsAreBounded)
{
    EXPECT_TRUE(UserSceneSlot::make(dsp::test::kFirstUserSlot).has_value());
    EXPECT_TRUE(UserSceneSlot::make(dsp::test::kLastUserSlot).has_value());
    EXPECT_FALSE(UserSceneSlot::make(dsp::test::kSlotBelow).has_value());
    EXPECT_FALSE(UserSceneSlot::make(dsp::test::kSlotAbove).has_value());
}

/// A scene id is a factory scene or a user slot, never both.
// uses-cert: stamp GOLD 229E-E7D2-A365-78C3
TEST(MixSceneId, FactoryAndUserDiffer)
{
    const dsp::mixer::SceneId factory{dsp::mixer::FactoryScene::Radio};
    const dsp::mixer::SceneId user{
        UserSceneSlot::make(dsp::test::kFirstUserSlot).value()};
    EXPECT_TRUE(std::holds_alternative<dsp::mixer::FactoryScene>(factory));
    EXPECT_TRUE(std::holds_alternative<UserSceneSlot>(user));
    EXPECT_NE(factory, user);
}
