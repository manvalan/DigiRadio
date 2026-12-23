// uses-cert: stamp-file GOLD FD0E-3C5C-55DC-88B2
/// @file
/// Host tests of the hold of the charge after a fault.

#include <gtest/gtest.h>

#include "power/fault_hold.hpp"
#include "power/power_constants.hpp"
#include "power_core_test_constants.hpp"
#include "power_chapter_test_constants.hpp"

namespace {

using power::ChargeHoldReason;
using power::FaultPresence;
using power_test::kStart;

/// Feeds one reading and says what holds at that time.
// uses-cert: stamp GOLD A769-9940-74B6-9CBB
ChargeHoldReason after(power::FaultHold& hold, FaultPresence presence,
                       core::Instant<core::ms> now)
{
    hold.observe(presence, now);
    return hold.holdAt(now);
}

/// Presence of a reading whose present answer is this byte.
// uses-cert: stamp GOLD BDDF-E908-879F-3CCA
FaultPresence presenceOf(std::uint8_t present)
{
    return power::chargeFaultPresence(power::FaultReading{
        {}, power::FaultSet{power::ChargerByte{present}}});
}

using power_test::kTick;
}  // namespace

// uses-cert: stamp GOLD 7BEF-D8BC-5961-D8BD
TEST(ChargeFaultPresence, CountsThePresentFaultsThatForbidTheCharge)
{
    for (const std::uint8_t raw : power_test::kForbiddingFaultBytes) {
        EXPECT_EQ(presenceOf(raw), FaultPresence::Present) << int{raw};
    }
}

// uses-cert: stamp GOLD 18A9-E61D-A014-DA85
TEST(ChargeFaultPresence, IgnoresInputAndBoostFaultsAndCleanReadings)
{
    for (const std::uint8_t raw : power_test::kAllowedFaultBytes) {
        EXPECT_EQ(presenceOf(raw), FaultPresence::Absent) << int{raw};
    }
}

// uses-cert: stamp GOLD 4251-996B-6A65-ADEA
TEST(ChargeFaultPresence, IgnoresFaultsThatWereOnlyLatched)
{
    const power::FaultReading latched{
        power::FaultSet{power::kBatteryFaultBit}, {}};
    EXPECT_EQ(power::chargeFaultPresence(latched), FaultPresence::Absent);
}

// uses-cert: stamp GOLD 9E0F-8C89-C29A-5E2D
TEST(ChargeFaultPresence, TakesNoReadingAsAFault)
{
    EXPECT_EQ(power::chargeFaultPresence(std::nullopt),
              FaultPresence::Present);
}

// uses-cert: stamp GOLD 9529-CC23-529B-7B0A
TEST(FaultHold, HoldsNothingWithoutAFault)
{
    power::FaultHold hold;
    EXPECT_EQ(after(hold, FaultPresence::Absent, kStart),
              ChargeHoldReason::None);
}

// uses-cert: stamp GOLD A0E7-2754-D6F6-4ACC
TEST(FaultHold, CoolsForTheWholeTimeAfterTheFaultCleared)
{
    power::FaultHold hold;
    EXPECT_EQ(after(hold, FaultPresence::Present, kStart),
              ChargeHoldReason::Fault);
    const auto cleared = kStart + power::kFaultCooling;
    EXPECT_EQ(after(hold, FaultPresence::Absent, cleared),
              ChargeHoldReason::FaultCooling);
    const auto end = cleared + power::kFaultCooling;
    EXPECT_EQ(after(hold, FaultPresence::Absent, end - kTick),
              ChargeHoldReason::FaultCooling);
    EXPECT_EQ(after(hold, FaultPresence::Absent, end),
              ChargeHoldReason::None);
}

// uses-cert: stamp GOLD 7123-1FF1-2887-57B3
TEST(FaultHold, StartsTheCoolingAgainAfterANewFault)
{
    power::FaultHold hold;
    hold.observe(FaultPresence::Present, kStart);
    hold.observe(FaultPresence::Absent, kStart + kTick);
    hold.observe(FaultPresence::Present, kStart + kTick + kTick);
    const auto cleared = kStart + power::kFaultCooling;
    hold.observe(FaultPresence::Absent, cleared);
    EXPECT_EQ(after(hold, FaultPresence::Absent,
                    cleared + power::kFaultCooling - kTick),
              ChargeHoldReason::FaultCooling);
}

// uses-cert: stamp GOLD F905-609F-4F34-7B06
TEST(FaultHold, StartsTheCoolingAgainWhenTheClockGoesBack)
{
    power::FaultHold hold;
    const auto late = kStart + power::kFaultCooling;
    hold.observe(FaultPresence::Present, late);
    hold.observe(FaultPresence::Absent, late);
    EXPECT_EQ(after(hold, FaultPresence::Absent, kStart),
              ChargeHoldReason::FaultCooling);
    EXPECT_EQ(
        after(hold, FaultPresence::Absent, kStart + power::kFaultCooling),
        ChargeHoldReason::None);
}
