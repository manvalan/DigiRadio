// uses-cert: stamp-file GOLD BF33-D4DC-A40C-766E
/// @file
/// Host tests of the stored bytes of a shutdown trace.

#include <gtest/gtest.h>

#include "power/ship_mode.hpp"
#include "power_core_test_constants.hpp"

namespace {

using power::ShipBits;
using power::ShipReason;
using power::ShipState;
using power::ShipStep;
using power::ShutdownTrace;
using Seconds = core::Delay<core::s>;

/// A trace with a value in every part.
// uses-cert: stamp GOLD 57AF-39E4-2CDA-F867
ShutdownTrace fullTrace()
{
    return {.reason = ShipReason::Storage,
            .step = ShipStep::Retry,
            .state = ShipState::Refused,
            .before = ShipBits{power_test::kShipBitsBefore},
            .after = ShipBits{power_test::kShipBitsAfter},
            .vbus = power::VbusPresence::Present,
            .sinceBoot = Seconds{power_test::kTraceSeconds}};
}

// uses-cert: stamp GOLD F9BC-80FE-D002-634A
TEST(ShutdownTrace, EncodesAndDecodesEightBytes)
{
    const ShutdownTrace trace = fullTrace();
    const power::ShutdownTraceBlob blob = power::encodeTrace(trace);
    EXPECT_EQ(blob, power_test::kFullTraceBlob);
    const auto back = power::decodeTrace(blob);
    ASSERT_TRUE(back.has_value());
    EXPECT_EQ(*back, trace);
}

// uses-cert: stamp GOLD 5788-EBDB-284E-2239
TEST(ShutdownTrace, ALongTimeIsStoredAsTheLargest)
{
    ShutdownTrace trace = fullTrace();
    trace.sinceBoot = Seconds{power_test::kTraceSecondsBeyond};
    const auto back = power::decodeTrace(power::encodeTrace(trace));
    ASSERT_TRUE(back.has_value());
    EXPECT_EQ(back->sinceBoot.value(), power::kTraceSecondsMax);
}

// uses-cert: stamp GOLD 587A-F012-5442-30B8
TEST(ShutdownTrace, AByteThatNamesNoValueGivesNothing)
{
    for (const std::size_t place : power_test::kTraceEnumPlaces) {
        power::ShutdownTraceBlob blob = power::encodeTrace(fullTrace());
        blob.at(place) = power_test::kNoEnumByte;
        EXPECT_FALSE(power::decodeTrace(blob).has_value()) << place;
    }
}

// uses-cert: stamp GOLD D221-CE9B-0D84-8E26
TEST(ShutdownTrace, TheByteJustPastTheLastValueGivesNothing)
{
    for (std::size_t index = 0; index < power_test::kTraceEnumPlaces.size();
         ++index) {
        power::ShutdownTraceBlob blob = power::encodeTrace(fullTrace());
        blob.at(power_test::kTraceEnumPlaces.at(index)) =
            power_test::kTraceOnePastTheLast.at(index);
        EXPECT_FALSE(power::decodeTrace(blob).has_value()) << index;
    }
}

// uses-cert: stamp GOLD 0267-7799-64ED-351C
TEST(ShutdownTrace, AnErasedBlobGivesNothing)
{
    power::ShutdownTraceBlob erased{};
    erased.fill(power_test::kErasedTraceByte);
    EXPECT_FALSE(power::decodeTrace(erased).has_value());
}

}  // namespace
