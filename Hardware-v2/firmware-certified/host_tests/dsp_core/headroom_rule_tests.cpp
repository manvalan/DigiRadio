// uses-cert: stamp-file GOLD 38F5-1285-DC5D-27D3
/// @file
/// Host tests of the headroom kept ahead of the sum of the v6 mixer.

#include <gtest/gtest.h>

#include "dsp/curve_boost.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/headroom_rule.hpp"
#include "headroom_test_constants.hpp"
#include "mix_scene_test_constants.hpp"

namespace {

using dsp::mixer::EqBoost;
using dsp::mixer::Headroom;
using dsp::mixer::HeadroomOrder;
using dsp::mixer::OpenInputCount;

/// The headroom for that many open inputs and that boost.
// uses-cert: stamp GOLD 4783-00A3-C0A4-25CD
Headroom roomFor(std::size_t open, core::Level<core::ddB> boost)
{
    const auto count =
        OpenInputCount::make(static_cast<std::uint8_t>(open));
    return dsp::mixer::headroomFor(count.value(),
                                   EqBoost::make(boost).value());
}

/// The headroom of that level.
// uses-cert: stamp GOLD 830D-16AD-B9AC-F46F
Headroom room(core::Level<core::ddB> level)
{
    return Headroom::make(level).value();
}

}  // namespace

/// A boost is between none and the highest one of a band.
// uses-cert: stamp GOLD 69E3-CCB3-6DFA-1C84
TEST(MixEqBoost, RefusesOutOfRange)
{
    EXPECT_FALSE(EqBoost::make(dsp::test::kBoostTooLow).has_value());
    EXPECT_FALSE(EqBoost::make(dsp::test::kBoostTooHigh).has_value());
    EXPECT_TRUE(EqBoost::make(dsp::test::kBoostHighest).has_value());
}

/// One input or none needs no room.
// uses-cert: stamp GOLD 0A4A-C8BD-5B7A-F72B
TEST(MixHeadroomRule, NoRoomUpToOneOpenInput)
{
    const Headroom none = room(dsp::test::kRoomNone);
    EXPECT_EQ(roomFor(dsp::test::kNoOpenInput, dsp::test::kNoBoost), none);
    EXPECT_EQ(roomFor(dsp::test::kOneOpenInput, dsp::test::kNoBoost), none);
}

/// Each open input beyond the first asks for the same room.
// uses-cert: stamp GOLD 081B-925B-CD92-5722
TEST(MixHeadroomRule, RoomForEachFurtherInput)
{
    EXPECT_EQ(roomFor(dsp::test::kTwoOpenInputs, dsp::test::kNoBoost),
              room(dsp::test::kRoomOneCause));
    EXPECT_EQ(roomFor(dsp::test::kThreeOpenInputs, dsp::test::kNoBoost),
              room(dsp::test::kRoomTwoCauses));
}

/// Only the part of a boost above the free one asks for room: it starts
/// from nothing, without a step.
// uses-cert: stamp GOLD 2C0B-FAAF-AEE6-C31F
TEST(MixHeadroomRule, RoomForTheBoostAboveTheFreeOne)
{
    const auto one = dsp::test::kOneOpenInput;
    EXPECT_EQ(roomFor(one, dsp::test::kBoostFree),
              room(dsp::test::kRoomNone));
    EXPECT_EQ(roomFor(one, dsp::test::kBoostJustOver),
              room(dsp::test::kRoomJustOver));
    EXPECT_EQ(roomFor(one, dsp::test::kBoostSix),
              room(dsp::test::kRoomOneCause));
    EXPECT_EQ(roomFor(one, dsp::test::kBoostEightAndFifth),
              room(dsp::test::kRoomEightAndFifth));
    EXPECT_EQ(roomFor(one, dsp::test::kBoostStrong),
              room(dsp::test::kRoomTwoCauses));
    EXPECT_EQ(roomFor(one, dsp::test::kBoostHighest),
              room(dsp::test::kRoomThreeCauses));
}

/// The room of the strongest factory curves, with one input open.
// uses-cert: stamp GOLD 4888-BB35-7EFC-1C45
TEST(MixHeadroomRule, RoomForTheFactoryCurves)
{
    const auto roomOfPreset = [](dsp::FactoryPreset preset) {
        const auto boost = dsp::largestBoost(dsp::factoryCurve(preset));
        return roomFor(dsp::test::kOneOpenInput, boost.value());
    };

    EXPECT_EQ(roomOfPreset(dsp::FactoryPreset::Pop),
              room(dsp::test::kRoomPop));
    EXPECT_EQ(roomOfPreset(dsp::FactoryPreset::Bass),
              room(dsp::test::kRoomBass));
    EXPECT_EQ(roomOfPreset(dsp::FactoryPreset::Live),
              room(dsp::test::kRoomLive));
}

/// The two causes add.
// uses-cert: stamp GOLD 2076-943E-4287-D7A4
TEST(MixHeadroomRule, CausesAdd)
{
    EXPECT_EQ(roomFor(dsp::test::kTwoOpenInputs, dsp::test::kBoostStrong),
              room(dsp::test::kRoomThreeCauses));
    EXPECT_EQ(roomFor(dsp::test::kThreeOpenInputs, dsp::test::kBoostStrong),
              room(dsp::test::kRoomMost));
}

/// What the two causes ask beyond the lowest headroom is not given.
// uses-cert: stamp GOLD 6367-63A6-8A7B-460F
TEST(MixHeadroomRule, StopsAtTheMostRoom)
{
    EXPECT_EQ(
        roomFor(dsp::test::kThreeOpenInputs, dsp::test::kBoostHighest),
        room(dsp::test::kRoomMost));
}

/// More room is made before the strips change, less after.
// uses-cert: stamp GOLD BB07-51B9-0371-D077
TEST(MixHeadroomRule, OrdersTheWrite)
{
    const Headroom none = room(dsp::test::kRoomNone);
    const Headroom some = room(dsp::test::kRoomOneCause);
    EXPECT_EQ(dsp::mixer::headroomOrder(none, some),
              HeadroomOrder::BeforeStrips);
    EXPECT_EQ(dsp::mixer::headroomOrder(some, none),
              HeadroomOrder::AfterStrips);
    EXPECT_EQ(dsp::mixer::headroomOrder(some, some),
              HeadroomOrder::Unchanged);
}
