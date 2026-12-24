// uses-cert: stamp-file GOLD EB1E-0BF9-2A69-4238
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
// uses-cert: stamp GOLD 9E58-46F9-43F2-D18D
power::FullMarkInputs roundOf(ChargePhase phase,
                              std::uint16_t soc = power_test::kSoc91)
{
    return {.status = {phase, power::InputPower::Good, {},
                       InputSource::Adapter},
            .freshCharge = StateOfCharge{soc},
            .charge = ChargeState::On};
}

/// A mark over a fake store.
// uses-cert: stamp GOLD C32E-657E-E7FD-3A56
struct MarkRig {
    /// Charges, then ends the charge with these inputs.
    // uses-cert: stamp GOLD F02A-4545-8D74-65AB
    void terminate(const power::FullMarkInputs& end)
    {
        mark.observe(roundOf(ChargePhase::FastCharge));
        mark.observe(end);
    }

    power_test::FakeFullChargeStore store;
    power::FullMark mark{store};
};

/// What the app shows at this SOC with the full charge of the mark.
// uses-cert: stamp GOLD 7048-3FF1-1105-C999
std::int32_t shown(const power::FullMark& mark, std::uint16_t soc)
{
    return power::shownCharge(StateOfCharge{soc}, mark.full()).value();
}

/// True when a termination with these inputs records nothing.
// uses-cert: stamp GOLD 4D49-56B6-446E-7F9F
bool recordsNothing(const power::FullMarkInputs& end)
{
    MarkRig rig;
    rig.terminate(end);
    return !rig.mark.full().has_value() && rig.store.writes == 0;
}

}  // namespace

// uses-cert: stamp GOLD 1B85-32ED-42B6-00B4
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

// uses-cert: stamp GOLD FE7D-D203-32BF-EA82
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

// uses-cert: stamp GOLD 2AA7-2CB5-E25E-B3BD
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

// uses-cert: stamp GOLD 8DC7-20CD-E2F1-B8BF
TEST(FullMark, ATerminationWithTheChargeHeldDoesNotCount)
{
    for (const ChargeState held : {ChargeState::Off, ChargeState::Unknown}) {
        auto end = roundOf(ChargePhase::Done);
        end.charge = held;
        EXPECT_TRUE(recordsNothing(end));
    }
}

// uses-cert: stamp GOLD 1132-5312-C8CE-88D0
TEST(FullMark, ATerminationWithoutAnInputDoesNotCount)
{
    for (const InputSource source : {InputSource::None, InputSource::Otg}) {
        auto end = roundOf(ChargePhase::Done);
        end.status.source = source;
        EXPECT_TRUE(recordsNothing(end));
    }
}

// uses-cert: stamp GOLD 3070-E02C-D64B-B797
TEST(FullMark, ATerminationWithoutAFreshGaugeDoesNotCount)
{
    auto end = roundOf(ChargePhase::Done);
    end.freshCharge.reset();
    EXPECT_TRUE(recordsNothing(end));
}

// uses-cert: stamp GOLD CB19-6E6F-17E7-24EB
TEST(FullMark, ATerminationThatStaysCountsOnce)
{
    MarkRig rig;
    rig.terminate(roundOf(ChargePhase::Done));
    rig.mark.observe(roundOf(ChargePhase::Done, power_test::kSocLowestFull));
    EXPECT_EQ(rig.store.writes, 1);
    EXPECT_EQ(rig.mark.full()->soc().value(), power_test::kSoc91);
}

// uses-cert: stamp GOLD 32C6-A726-CA2A-0EA7
TEST(FullMark, ATerminationSeenFirstIsNoChange)
{
    MarkRig rig;
    rig.mark.observe(roundOf(ChargePhase::Done));
    EXPECT_EQ(rig.store.writes, 0);
}

// uses-cert: stamp GOLD F66D-B9FF-A8BB-38E0
TEST(FullMark, TheSameValueIsNotWrittenAgain)
{
    MarkRig rig;
    rig.terminate(roundOf(ChargePhase::Done));
    rig.terminate(roundOf(ChargePhase::Done));
    EXPECT_EQ(rig.store.writes, 1);
}

// uses-cert: stamp GOLD 6332-8906-01EF-7970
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

// uses-cert: stamp GOLD A3C6-1641-0DF4-567C
TEST(FullMark, BeginReadsTheStoredValueAfterARestart)
{
    MarkRig rig;
    rig.terminate(roundOf(ChargePhase::Done));
    power::FullMark next{rig.store};
    EXPECT_FALSE(next.full().has_value());
    next.begin();
    EXPECT_EQ(next.full(), rig.mark.full());
}
