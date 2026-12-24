// uses-cert: stamp-file GOLD BB68-F7A5-2786-5DCE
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
// uses-cert: stamp GOLD A622-9DE8-2684-02D0
ChargeHoldReason after(power::FaultHold& hold, FaultPresence presence,
                       core::Instant<core::ms> now)
{
    hold.observe(presence, now);
    return hold.holdAt(now);
}

/// Presence of a reading whose present answer is this byte.
// uses-cert: stamp GOLD B941-ECAD-64C9-E16B
FaultPresence presenceOf(std::uint8_t present)
{
    return power::chargeFaultPresence(power::FaultReading{
        {}, power::FaultSet{power::ChargerByte{present}}});
}

using power_test::kTick;
}  // namespace

// uses-cert: stamp GOLD DF28-54C8-AD26-3C8A
TEST(ChargeFaultPresence, CountsThePresentFaultsThatForbidTheCharge)
{
    for (const std::uint8_t raw : power_test::kForbiddingFaultBytes) {
        EXPECT_EQ(presenceOf(raw), FaultPresence::Present) << int{raw};
    }
}

// uses-cert: stamp GOLD 1BCC-ABDF-C157-EC15
TEST(ChargeFaultPresence, IgnoresInputAndBoostFaultsAndCleanReadings)
{
    for (const std::uint8_t raw : power_test::kAllowedFaultBytes) {
        EXPECT_EQ(presenceOf(raw), FaultPresence::Absent) << int{raw};
    }
}

// uses-cert: stamp GOLD B1DF-D2F4-E948-FB01
TEST(ChargeFaultPresence, IgnoresFaultsThatWereOnlyLatched)
{
    const power::FaultReading latched{
        power::FaultSet{power::kBatteryFaultBit}, {}};
    EXPECT_EQ(power::chargeFaultPresence(latched), FaultPresence::Absent);
}

// uses-cert: stamp GOLD 175C-12E5-03BE-1633
TEST(ChargeFaultPresence, TakesNoReadingAsAFault)
{
    EXPECT_EQ(power::chargeFaultPresence(std::nullopt),
              FaultPresence::Present);
}

// uses-cert: stamp GOLD 3C31-2E20-D23C-7B5F
TEST(FaultHold, HoldsNothingWithoutAFault)
{
    power::FaultHold hold;
    EXPECT_EQ(after(hold, FaultPresence::Absent, kStart),
              ChargeHoldReason::None);
}

// uses-cert: stamp GOLD A8E2-79C8-54FC-5617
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

// uses-cert: stamp GOLD DA26-7E38-358A-686E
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

// uses-cert: stamp GOLD 4B08-224E-C924-B4E0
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
