// uses-cert: stamp-file GOLD A4B0-67B9-FCA8-958D
/// @file
/// Host tests of the full mark and of the charge the app shows with it.

#include <gtest/gtest.h>

#include "fake_full_charge_store.hpp"
#include "power/charge_level.hpp"
#include "power/full_mark.hpp"
#include "power/gauge_constants.hpp"
#include "power_core_test_constants.hpp"

namespace {

using power::ChargePhase;
using power::ChargeState;
using power::InputSource;
using power::StateOfCharge;

/// One round: the phase with the charge on, an adapter and this SOC.
// uses-cert: stamp GOLD 5569-9C7E-9777-C410
power::FullMarkInputs roundOf(ChargePhase phase,
                              std::uint16_t soc = power_test::kSoc91)
{
    return {.status = {phase, power::InputPower::Good, {},
                       InputSource::Adapter},
            .freshCharge = StateOfCharge{soc},
            .charge = ChargeState::On};
}

/// A mark over a fake store.
// uses-cert: stamp GOLD 3C7A-956B-EB09-E1BA
struct MarkRig {
    /// Charges, then ends the charge with these inputs.
    // uses-cert: stamp GOLD A2DF-E987-554B-65ED
    void terminate(const power::FullMarkInputs& end)
    {
        mark.observe(roundOf(ChargePhase::FastCharge));
        mark.observe(end);
    }

    power_test::FakeFullChargeStore store;
    power::FullMark mark{store};
};

/// What the app shows at this SOC with the full charge of the mark.
// uses-cert: stamp GOLD 19D0-5D6A-0BE5-0FA8
std::int32_t shown(const power::FullMark& mark, std::uint16_t soc)
{
    return power::shownCharge(StateOfCharge{soc}, mark.full()).value();
}

/// True when a termination with these inputs records nothing.
// uses-cert: stamp GOLD 83B1-ACDD-E742-BD38
bool recordsNothing(const power::FullMarkInputs& end)
{
    MarkRig rig;
    rig.terminate(end);
    return !rig.mark.full().has_value() && rig.store.writes == 0;
}

}  // namespace

// uses-cert: stamp GOLD BC3A-68BF-3A7A-0539
TEST(FullMark, ATerminationBecomesTheHundredOfTheApp)
{
    MarkRig rig;
    rig.terminate(roundOf(ChargePhase::Done));
    ASSERT_TRUE(rig.mark.full().has_value());
    EXPECT_EQ(rig.mark.full()->soc().value(), power_test::kSoc91);
    EXPECT_EQ(shown(rig.mark, power_test::kSoc91),
              power::kFullCharge.value());
    EXPECT_EQ(shown(rig.mark, power_test::kSoc45AndHalf),
              power_test::kHalfOfFull);
    EXPECT_EQ(shown(rig.mark, power_test::kSocHighestFull),
              power::kFullCharge.value());
}

// uses-cert: stamp GOLD 14BD-EC28-0C0E-19DA
TEST(FullMark, WithoutATerminationTheStopScaleStays)
{
    MarkRig rig;
    rig.mark.observe(roundOf(ChargePhase::FastCharge));
    EXPECT_FALSE(rig.mark.full().has_value());
    EXPECT_EQ(shown(rig.mark, power_test::kSocHighestFull),
              power::kFullCharge.value());
    EXPECT_LT(shown(rig.mark, power_test::kSoc91),
              power::kFullCharge.value());
}

// uses-cert: stamp GOLD EAFC-04CC-39C9-09F4
TEST(FullMark, OnlyAPlausibleChargeIsFull)
{
    using power::FullCharge;
    EXPECT_FALSE(FullCharge::make(StateOfCharge{power_test::kSocBelowFull}));
    EXPECT_TRUE(FullCharge::make(StateOfCharge{power_test::kSocLowestFull}));
    EXPECT_TRUE(FullCharge::make(StateOfCharge{power_test::kSocHighestFull}));
    EXPECT_FALSE(FullCharge::make(StateOfCharge{power_test::kSocAboveFull}));
    EXPECT_TRUE(recordsNothing(
        roundOf(ChargePhase::Done, power_test::kSocBelowFull)));
}

// uses-cert: stamp GOLD A817-002E-ABC1-4B85
TEST(FullMark, ATerminationWithTheChargeHeldDoesNotCount)
{
    for (const ChargeState held : {ChargeState::Off, ChargeState::Unknown}) {
        auto end = roundOf(ChargePhase::Done);
        end.charge = held;
        EXPECT_TRUE(recordsNothing(end));
    }
}

// uses-cert: stamp GOLD 032F-5BB1-3409-A6F4
TEST(FullMark, ATerminationWithoutAnInputDoesNotCount)
{
    for (const InputSource source : {InputSource::None, InputSource::Otg}) {
        auto end = roundOf(ChargePhase::Done);
        end.status.source = source;
        EXPECT_TRUE(recordsNothing(end));
    }
}

// uses-cert: stamp GOLD 710B-08BA-6B73-5DB3
TEST(FullMark, ATerminationWithoutAFreshGaugeDoesNotCount)
{
    auto end = roundOf(ChargePhase::Done);
    end.freshCharge.reset();
    EXPECT_TRUE(recordsNothing(end));
}

// uses-cert: stamp GOLD 0314-19E0-DD91-07EF
TEST(FullMark, ATerminationThatStaysCountsOnce)
{
    MarkRig rig;
    rig.terminate(roundOf(ChargePhase::Done));
    rig.mark.observe(roundOf(ChargePhase::Done, power_test::kSocLowestFull));
    EXPECT_EQ(rig.store.writes, 1);
    EXPECT_EQ(rig.mark.full()->soc().value(), power_test::kSoc91);
}

// uses-cert: stamp GOLD 16BE-E3CA-38A4-913B
TEST(FullMark, ATerminationSeenFirstIsNoChange)
{
    MarkRig rig;
    rig.mark.observe(roundOf(ChargePhase::Done));
    EXPECT_EQ(rig.store.writes, 0);
}

// uses-cert: stamp GOLD E96E-1C35-BB98-F81B
TEST(FullMark, TheSameValueIsNotWrittenAgain)
{
    MarkRig rig;
    rig.terminate(roundOf(ChargePhase::Done));
    rig.terminate(roundOf(ChargePhase::Done));
    EXPECT_EQ(rig.store.writes, 1);
}

// uses-cert: stamp GOLD DED3-9C98-E248-B165
TEST(FullMark, AFailedWriteIsTriedAtTheNextTermination)
{
    MarkRig rig;
    rig.store.failing = true;
    rig.terminate(roundOf(ChargePhase::Done));
    EXPECT_FALSE(rig.mark.full().has_value());
    rig.store.failing = false;
    rig.terminate(roundOf(ChargePhase::Done));
    EXPECT_TRUE(rig.mark.full().has_value());
}

// uses-cert: stamp GOLD 7BEA-8138-FE34-54EC
TEST(FullMark, BeginReadsTheStoredValueAfterARestart)
{
    MarkRig rig;
    rig.terminate(roundOf(ChargePhase::Done));
    power::FullMark next{rig.store};
    EXPECT_FALSE(next.full().has_value());
    next.begin();
    EXPECT_EQ(next.full(), rig.mark.full());
}
