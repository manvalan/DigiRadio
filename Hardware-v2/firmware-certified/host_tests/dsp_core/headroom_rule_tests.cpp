// uses-cert: stamp-file GOLD 18FB-1734-5032-170A
/// @file
/// Host tests of the headroom kept ahead of the sum of the v6 mixer.

#include <gtest/gtest.h>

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

/// Only the boost above the free one asks for room.
// uses-cert: stamp GOLD 52F8-0394-C2DD-62DE
TEST(MixHeadroomRule, RoomForAStrongBoost)
{
    const auto one = dsp::test::kOneOpenInput;
    EXPECT_EQ(roomFor(one, dsp::test::kBoostFree),
              room(dsp::test::kRoomNone));
    EXPECT_EQ(roomFor(one, dsp::test::kBoostJustOver),
              room(dsp::test::kRoomJustOver));
    EXPECT_EQ(roomFor(one, dsp::test::kBoostStrong),
              room(dsp::test::kRoomOneCause));
    EXPECT_EQ(roomFor(one, dsp::test::kBoostHighest),
              room(dsp::test::kRoomTwoCauses));
}

/// The two causes add.
// uses-cert: stamp GOLD B0EF-F73B-0413-27E6
TEST(MixHeadroomRule, CausesAdd)
{
    EXPECT_EQ(roomFor(dsp::test::kTwoOpenInputs, dsp::test::kBoostStrong),
              room(dsp::test::kRoomTwoCauses));
    EXPECT_EQ(roomFor(dsp::test::kThreeOpenInputs, dsp::test::kBoostStrong),
              room(dsp::test::kRoomTwoAndStrong));
}

/// The worst case is the lowest headroom there is.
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
