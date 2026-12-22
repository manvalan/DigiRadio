// uses-cert: stamp-file GOLD 62E1-5815-68CF-0137
/// @file
/// Host tests of DAB following and of the return to DAB.

#include <gtest/gtest.h>

#include "fake_follow_log.hpp"
#include "follow_rig.hpp"
#include "radio/dab_following.hpp"
#include "radio/dab_hunt.hpp"

namespace {

using namespace radio_test;
namespace follow = radio::follow;

// uses-cert: stamp GOLD F465-803C-4A03-704E
radio::DabChannel channel(std::size_t index)
{
    return radio::DabChannel::fromIndex(index).value();
}

/// The user plays the first service of channel 5.
// uses-cert: stamp GOLD 016E-75BD-7C0C-B079
struct Rig {
    // uses-cert: stamp GOLD 3E20-C5FE-7BD0-48D3
    explicit Rig(std::span<const std::uint8_t> linking = kHomeLinking)
    {
        auto& replies = chip.base().chip.replies();
        replies.air().rds = &rds;
        replies.answerWith(kSeenLinking, linking);
        replies.answerWith(kSeenOeServices, kNoEnsembles);
        replies.answerWith(kSeenFreqInfo, kAwayFrequencies);
        chip.dab.air(kHomeChannel, {kFineFic});
        play();
    }

    // uses-cert: stamp GOLD 8226-E4BE-ADAB-960B
    void play()
    {
        EXPECT_TRUE(chip.desk.startDab(channel(kHomeChannel)));
        EXPECT_TRUE(chip.desk.pollDab());
        EXPECT_TRUE(chip.desk.loadServices());
        EXPECT_TRUE(chip.desk.play(radio::DabServiceId{kHomeSid}));
    }

    /// Turns, one a second or one a step.
    // uses-cert: stamp GOLD B85C-BCE3-C185-B829
    void turns(std::size_t count,
               core::Delay<core::ms> pause = radio::kFollowIdlePeriod)
    {
        for (std::size_t turn = 0; turn < count; ++turn) {
            chip.base().bench.time.wait(pause);
            EXPECT_TRUE(following.step(
                {chip.desk, chip.base().bench.time.now(), back}));
        }
    }

    /// Listens long enough to read the linking, then loses the signal.
    // uses-cert: stamp GOLD F747-EAA2-5821-DD20
    void lose()
    {
        turns(kListenTurns);
        chip.dab.air(kHomeChannel, {kLostFic});
        while (!following.isHunting()) {
            turns(1);
        }
    }

    // uses-cert: stamp GOLD 9D14-B9A7-6577-1591
    [[nodiscard]] radio::Listening now() { return chip.desk.listening(); }

    /// Puts the FM station of the linked PI on the air.
    // uses-cert: stamp GOLD 7A6D-1F56-8F4B-ACA2
    void airFm()
    {
        chip.fm.air(kBetterUnits, {kGoodLevel});
        rds.identify(kBetterUnits, kHomePi, kAfBoth);
    }

    FollowRig chip;
    FakeBandRds rds;
    FakeFollowLog log;
    radio::FmStationReader station;
    radio::DabReturnInterval back;
    radio::DabFollowing following{station, log};
};

// uses-cert: stamp GOLD 015B-E810-6718-B059
TEST(DabFollowing, TakesTheLinkedServiceOnAnotherEnsemble)
{
    Rig rig;
    rig.chip.dab.air(kAwayChannel, {kUsableFic});
    rig.lose();
    rig.turns(kHuntTurns, radio::kFollowStepPeriod);
    EXPECT_EQ(rig.now().dab, channel(kAwayChannel));
    ASSERT_TRUE(rig.now().service);
    EXPECT_EQ(rig.now().service->serviceId.value(), kLinkedAwaySid);
    EXPECT_EQ(rig.log.count<follow::DabSwitched>(), 1U);
    EXPECT_EQ(rig.chip.fm.mutes().back(), 0);
}

// uses-cert: stamp GOLD C01C-87F4-46AA-948F
TEST(DabFollowing, NothingGoodGivesTheOriginBack)
{
    Rig rig;
    rig.lose();
    rig.turns(kHuntTurns, radio::kFollowStepPeriod);
    EXPECT_FALSE(rig.following.isHunting());
    EXPECT_EQ(rig.now().dab, channel(kHomeChannel));
    EXPECT_EQ(rig.log.count<follow::FellBack>(), 0U);
    EXPECT_EQ(rig.chip.fm.mutes().back(), 0);
}

// uses-cert: stamp GOLD B906-F14E-D90D-7A77
TEST(DabFollowing, FallsBackToFmAndReturnsWhenDabIsGoodAgain)
{
    Rig rig{kFmOnlyLinking};
    rig.airFm();
    rig.lose();
    rig.turns(kHuntTurns, radio::kFollowStepPeriod);
    ASSERT_EQ(rig.now().band, radio::Band::Fm);
    EXPECT_EQ(rig.log.count<follow::FellBack>(), 1U);
    rig.chip.dab.air(kHomeChannel, {kFineFic});
    rig.chip.base().bench.time.wait(rig.back.period());
    rig.turns(kHuntTurns, radio::kFollowStepPeriod);
    EXPECT_EQ(rig.now().dab, channel(kHomeChannel));
    EXPECT_EQ(rig.log.count<follow::Returned>(), 1U);
}

/// A poor ensemble does not bring the radio back; FM stays.
// uses-cert: stamp GOLD C140-CA91-13C6-8C3C
TEST(DabFollowing, APoorDabDoesNotTakeTheRadioBack)
{
    Rig rig{kFmOnlyLinking};
    rig.airFm();
    rig.lose();
    rig.turns(kHuntTurns, radio::kFollowStepPeriod);
    rig.chip.dab.air(kHomeChannel, {kUsableFic});
    rig.chip.base().bench.time.wait(rig.back.period());
    rig.turns(kHuntTurns, radio::kFollowStepPeriod);
    EXPECT_EQ(rig.now().band, radio::Band::Fm);
    EXPECT_EQ(rig.log.count<follow::Returned>(), 0U);
}

// uses-cert: stamp GOLD 1AAA-40A7-4A17-8AC5
TEST(DabFollowing, InterruptGivesTheOriginBack)
{
    Rig rig;
    rig.chip.dab.air(kAwayChannel, {kUsableFic});
    rig.lose();
    rig.turns(1, radio::kFollowStepPeriod);
    rig.following.interrupt(rig.chip.desk);
    EXPECT_FALSE(rig.following.isHunting());
    EXPECT_EQ(rig.now().dab, channel(kHomeChannel));
    EXPECT_TRUE(rig.now().service.has_value());
}

// uses-cert: stamp GOLD 5329-A470-D0E8-AD3E
TEST(DabReturnPolicy, DueAfterTheIntervalAndNeverAtZero)
{
    radio::DabReturnPolicy policy;
    const core::Instant<core::ms> start{core::Delay<core::ms>{0}};
    const auto pi = radio::RdsProgramId::make(kHomePi).value();
    policy.arm({channel(kHomeChannel), radio::DabServiceId{kHomeSid}, pi},
               start);
    const radio::DabReturnInterval usual;
    EXPECT_FALSE(policy.due(start, usual));
    EXPECT_TRUE(policy.due(start + usual.period(), usual));
    const auto never = radio::DabReturnInterval::make(0).value();
    EXPECT_FALSE(policy.due(start + usual.period(), never));
    EXPECT_TRUE(
        radio::DabReturnInterval::make(radio::kDabReturnMaxMinutes));
    EXPECT_FALSE(
        radio::DabReturnInterval::make(radio::kDabReturnMaxMinutes + 1));
}

/// A search with one DAB candidate, started from the home service.
// uses-cert: stamp GOLD 94C1-A332-BA80-C2DE
struct HuntRig {
    // uses-cert: stamp GOLD 540F-62C4-9DA8-F509
    HuntRig() : hunt(playHome(), onlyAway(), radio::kDabWeakFic)
    {
        chip.dab.air(kAwayChannel, {kUsableFic});
    }

    /// Plays the home service; what is then heard.
    // uses-cert: stamp GOLD 69EE-BB4F-286D-D14A
    radio::Listening playHome()
    {
        chip.dab.air(kHomeChannel, {kFineFic});
        EXPECT_TRUE(chip.desk.startDab(channel(kHomeChannel)));
        EXPECT_TRUE(chip.desk.pollDab());
        EXPECT_TRUE(chip.desk.loadServices());
        EXPECT_TRUE(chip.desk.play(radio::DabServiceId{kHomeSid}));
        return chip.desk.listening();
    }

    /// Whether the candidate service plays.
    // uses-cert: stamp GOLD 9800-4D4C-0F1E-7BF0
    [[nodiscard]] bool isPlayingAway()
    {
        const auto now = chip.desk.listening();
        return now.dab == channel(kAwayChannel) && now.service;
    }

    /// The candidate list: the linked service of the away ensemble.
    // uses-cert: stamp GOLD 4231-66A6-C2E2-9627
    static radio::FollowCandidates onlyAway()
    {
        radio::FollowCandidates one;
        static_cast<void>(one.append(radio::DabCandidate{
            channel(kAwayChannel), radio::DabServiceId{kLinkedAwaySid}}));
        return one;
    }

    /// One step of the search.
    // uses-cert: stamp GOLD 7637-5DB4-14A9-E713
    radio::HuntState turn()
    {
        chip.base().bench.time.wait(radio::kFollowStepPeriod);
        const auto state = hunt.advance(chip.desk, station);
        EXPECT_TRUE(state);
        return state.value_or(radio::HuntState::Restored);
    }

    FollowRig chip;
    radio::FmStationReader station;
    radio::DabHunt hunt;
};

// uses-cert: stamp GOLD 93E9-AC02-133B-D48D
TEST(DabHunt, GivesUpATuneThatNeverEndsAndUnmutes)
{
    HuntRig rig;
    rig.chip.base().chip.replies().withholdStc();
    std::size_t searching = 0;
    while (searching <= radio::kDabTuneLooks + 1 &&
           rig.turn() == radio::HuntState::Searching) {
        ++searching;
    }
    EXPECT_EQ(searching, radio::kDabTuneLooks + 1);
    EXPECT_EQ(rig.chip.fm.mutes().back(), 0);
}

// uses-cert: stamp GOLD D8BC-0B4A-35F5-FD88
TEST(DabHunt, AServiceLostOnceItPlaysIsNotTaken)
{
    HuntRig rig;
    for (std::size_t n = 0; n < kHuntTurns && !rig.isPlayingAway(); ++n) {
        ASSERT_EQ(rig.turn(), radio::HuntState::Searching);
    }
    ASSERT_TRUE(rig.isPlayingAway());
    rig.chip.dab.air(kAwayChannel, {kLostFic});
    EXPECT_EQ(rig.turn(), radio::HuntState::Searching);
    EXPECT_EQ(rig.turn(), radio::HuntState::Restored);
    EXPECT_FALSE(rig.hunt.taken());
}

// uses-cert: stamp GOLD 881E-A822-A097-174E
TEST(DabReturnPolicy, CountsTheIntervalFromTheFallNotFromBoot)
{
    radio::DabReturnPolicy policy;
    const radio::DabReturnInterval usual;
    const auto fell = core::Instant<core::ms>{core::Delay<core::ms>{0}} +
                      usual.period();
    const auto pi = radio::RdsProgramId::make(kHomePi).value();
    policy.arm({channel(kHomeChannel), radio::DabServiceId{kHomeSid}, pi},
               fell);
    EXPECT_FALSE(policy.due(fell, usual));
    EXPECT_TRUE(policy.due(fell + usual.period(), usual));
}

}  // namespace
