// uses-cert: stamp-file GOLD 8F59-7520-0371-0B47
/// @file
/// Host tests of FM following.

#include <gtest/gtest.h>

#include <algorithm>

#include "fake_follow_log.hpp"
#include "follow_rig.hpp"
#include "radio/fm_following.hpp"

namespace {

using namespace radio_test;
namespace follow = radio::follow;

// uses-cert: stamp GOLD 733B-7E6A-F178-BA42
radio::FmFrequency fm(core::Frequency<core::kHz> khz)
{
    return radio::FmFrequency::make(khz).value();
}

/// A weak station with two alternatives, the user listening to it.
// uses-cert: stamp GOLD 1B57-F01D-3F18-CB28
struct Rig {
    // uses-cert: stamp GOLD 3DB4-DDDC-8309-229E
    Rig()
    {
        chip.base().chip.replies().air().rds = &rds;
        air(kHomeUnits, kWeakLevel, kHomePi);
        EXPECT_TRUE(chip.desk.probe(fm(kHomeFm)));
    }

    /// Puts a station of this strength and PI on the air.
    // uses-cert: stamp GOLD F75F-87EB-F901-1749
    void air(std::uint16_t units, std::uint8_t level, std::uint16_t pi)
    {
        chip.fm.air(units, {level});
        rds.identify(units, pi, kAfBoth);
    }

    /// Turns, one a second, until something is counted or the turns end.
    // uses-cert: stamp GOLD 874A-5D77-1B2E-F137
    void turns(std::size_t count)
    {
        for (std::size_t turn = 0; turn < count; ++turn) {
            chip.base().bench.time.wait(radio::kFollowIdlePeriod);
            EXPECT_TRUE(following.step(chip.desk,
                                       chip.base().bench.time.now()));
        }
    }

    FollowRig chip;
    FakeBandRds rds;
    FakeFollowLog log;
    radio::FmStationReader station;
    radio::FmFollowing following{station, log};
};

// uses-cert: stamp GOLD EEA7-C4DF-7503-6DF1
TEST(FmFollowing, MovesToTheBestAlternativeOfTheSamePi)
{
    Rig rig;
    rig.air(kBetterUnits, kGoodLevel, kHomePi);
    rig.air(kOtherUnits, kBestLevel, kHomePi);
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.fm.tuned(), kOtherUnits);
    ASSERT_EQ(rig.log.count<follow::FmSwitched>(), 1U);
    EXPECT_EQ(rig.log.count<follow::FmHunted>(), 1U);
    EXPECT_EQ(rig.chip.fm.mutes().back(), 0);
}

// uses-cert: stamp GOLD E024-C511-E116-5328
TEST(FmFollowing, NeverTakesAnotherProgramme)
{
    Rig rig;
    rig.air(kBetterUnits, kBestLevel, kForeignPi);
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.fm.tuned(), kHomeUnits);
    EXPECT_EQ(rig.log.count<follow::FmSwitched>(), 0U);
    EXPECT_EQ(rig.chip.fm.mutes().back(), 0);
}

// uses-cert: stamp GOLD A7D4-46EE-E0AB-6B7E
TEST(FmFollowing, AGainBelowTheThresholdChangesNothing)
{
    Rig rig;
    rig.air(kBetterUnits, kSmallGainLevel, kHomePi);
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.fm.tuned(), kHomeUnits);
    EXPECT_EQ(rig.log.count<follow::FmHunted>(), 1U);
}

// uses-cert: stamp GOLD 2D6D-5B45-85B0-9F73
TEST(FmFollowing, AStrongStationIsLeftAlone)
{
    Rig rig;
    rig.air(kHomeUnits, kGoodLevel, kHomePi);
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.log.count<follow::FmHunted>(), 0U);
    EXPECT_EQ(std::ranges::count(rig.chip.fm.mutes(), kMutedValue), 0);
}

// uses-cert: stamp GOLD 6392-EE31-4E1D-EAF2
TEST(FmFollowing, InterruptGoesHomeUnmuted)
{
    Rig rig;
    rig.air(kBetterUnits, kBestLevel, kHomePi);
    while (!rig.following.isHunting()) {
        rig.turns(1);
    }
    rig.turns(1);
    rig.following.interrupt(rig.chip.desk);
    EXPECT_FALSE(rig.following.isHunting());
    EXPECT_EQ(rig.chip.fm.tuned(), kHomeUnits);
    EXPECT_EQ(rig.chip.fm.mutes().back(), 0);
}

// uses-cert: stamp GOLD D55E-BCAF-48B4-6076
TEST(FmFollowPolicy, ThreeWeakMeasuresAfterSettlingAndThenARest)
{
    radio::FmFollowPolicy policy{radio::kFmFollowLimits};
    const core::Instant<core::ms> start{core::Delay<core::ms>{0}};
    const auto later = start + radio::kFmFollowLimits.settle;
    for (std::size_t each = 0; each < radio::kWeakObservations; ++each) {
        EXPECT_EQ(policy.need(later), radio::HuntNeed::None);
        policy.observe({kWeakLevel});
    }
    EXPECT_EQ(policy.need(start), radio::HuntNeed::None);
    EXPECT_EQ(policy.need(later), radio::HuntNeed::Hunt);
    policy.hunted(later);
    for (std::size_t each = 0; each < radio::kWeakObservations; ++each) {
        policy.observe({kWeakLevel});
    }
    EXPECT_EQ(policy.need(later), radio::HuntNeed::None);
    EXPECT_EQ(policy.need(later + radio::kFmFollowLimits.cooldown),
              radio::HuntNeed::Hunt);
}

// uses-cert: stamp GOLD 4E28-4809-6DC6-33D6
TEST(FmHunt, AtMostSixCandidatesAndNeverHome)
{
    radio::AfList list;
    core::Frequency<core::kHz> khz = kHomeFm;
    for (std::size_t each = 0; each <= radio::kAfMaxCandidates + 1; ++each) {
        list.add(khz);
        khz = khz + core::Frequency<core::kHz>{radio::kFmStepKhz * 2};
    }
    const auto places = radio::candidatesOf(list, fm(kHomeFm));
    EXPECT_EQ(places.size(), radio::kAfMaxCandidates);
    EXPECT_NE(places.at(0), fm(kHomeFm));
}

/// A measure of a frequency that carries the given PI.
// uses-cert: stamp GOLD 57CD-7820-62E8-62B7
radio::FmProbe probeOf(std::uint8_t level, std::uint16_t pi)
{
    return {fm(kBetterFm), {level}, radio::SignalValidity::Valid,
            radio::RdsProgramId::make(pi).value()};
}

// uses-cert: stamp GOLD EDC9-AF2C-86A4-8191
TEST(FmFollowing, AStrongerForeignStationDoesNotHideTheRightOne)
{
    Rig rig;
    rig.air(kBetterUnits, kGoodLevel, kHomePi);
    rig.air(kOtherUnits, kBestLevel, kForeignPi);
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.fm.tuned(), kBetterUnits);
    EXPECT_EQ(rig.log.count<follow::FmSwitched>(), 1U);
}

// uses-cert: stamp GOLD 6CA1-75C4-7ACE-E6EB
TEST(FmChooseAf, NeverTakesAStationNotAboveTheMinimum)
{
    radio::FmFollowLimits limits = radio::kFmFollowLimits;
    limits.minimum = {kGoodLevel};
    const auto current = probeOf(kWeakLevel, kHomePi);
    EXPECT_FALSE(
        radio::chooseAf(current, probeOf(kSmallGainLevel, kHomePi), limits));
    EXPECT_FALSE(
        radio::chooseAf(current, probeOf(kGoodLevel, kHomePi), limits));
    EXPECT_TRUE(
        radio::chooseAf(current, probeOf(kBestLevel, kHomePi), limits));
}

/// probeStation() reads the PI of valid stations only, so in a search the
/// validity check of chooseAf() is redundant; it is part of its contract
/// for any other caller, and is tested on the function itself.
// uses-cert: stamp GOLD 1B1E-5F5D-832A-6582
TEST(FmChooseAf, NeverTakesAnInvalidMeasureEvenWithTheRightPi)
{
    auto candidate = probeOf(kBestLevel, kHomePi);
    candidate.validity = radio::SignalValidity::Invalid;
    EXPECT_FALSE(radio::chooseAf(probeOf(kWeakLevel, kHomePi), candidate,
                                 radio::kFmFollowLimits));
}

}  // namespace
