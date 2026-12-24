// uses-cert: stamp-file GOLD 2B6E-A41D-0630-C7E3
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

// uses-cert: stamp GOLD 9849-2D8C-3410-0B76
radio::DabChannel channel(std::size_t index)
{
    return radio::DabChannel::fromIndex(index).value();
}

/// The user plays the first service of channel 5.
// uses-cert: stamp GOLD 44AE-1372-FC54-521E
struct Rig {
    // uses-cert: stamp GOLD 89D4-4C9F-FFAB-2E08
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

    // uses-cert: stamp GOLD 20A5-2D00-785C-4216
    void play()
    {
        EXPECT_TRUE(chip.desk.startDab(channel(kHomeChannel)));
        EXPECT_TRUE(chip.desk.pollDab());
        EXPECT_TRUE(chip.desk.loadServices());
        EXPECT_TRUE(chip.desk.play(radio::DabServiceId{kHomeSid}));
    }

    /// Turns, one a second or one a step.
    // uses-cert: stamp GOLD 9BAC-960B-BD7C-68A2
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
    // uses-cert: stamp GOLD 0E1D-532F-7D71-5084
    void lose()
    {
        turns(kListenTurns);
        chip.dab.air(kHomeChannel, {kLostFic});
        while (!following.isHunting()) {
            turns(1);
        }
    }

    // uses-cert: stamp GOLD CC08-C3AD-B9D0-D8F1
    [[nodiscard]] radio::Listening now() { return chip.desk.listening(); }

    /// Puts the FM station of the linked PI on the air.
    // uses-cert: stamp GOLD 1A50-D48C-7A1B-1CBC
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

// uses-cert: stamp GOLD 68D8-9B48-7E39-E3D3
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

// uses-cert: stamp GOLD 330A-0CEB-442E-8C02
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

// uses-cert: stamp GOLD F60D-13A0-3776-788D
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
// uses-cert: stamp GOLD 9576-A8AA-6D64-B4CC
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

// uses-cert: stamp GOLD 82C0-D372-3A1A-E735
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

// uses-cert: stamp GOLD 06D8-DD31-E513-8577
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
// uses-cert: stamp GOLD 97F3-029C-3039-223D
struct HuntRig {
    // uses-cert: stamp GOLD 2A0E-D737-9502-E517
    HuntRig() : hunt(playHome(), onlyAway(), radio::kDabWeakFic)
    {
        chip.dab.air(kAwayChannel, {kUsableFic});
    }

    /// Plays the home service; what is then heard.
    // uses-cert: stamp GOLD F74F-BB51-B0A1-69BB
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
    // uses-cert: stamp GOLD 6693-1CB6-54B4-DCF4
    [[nodiscard]] bool isPlayingAway()
    {
        const auto now = chip.desk.listening();
        return now.dab == channel(kAwayChannel) && now.service;
    }

    /// The candidate list: the linked service of the away ensemble.
    // uses-cert: stamp GOLD 7DFA-02D9-0355-4DF6
    static radio::FollowCandidates onlyAway()
    {
        radio::FollowCandidates one;
        static_cast<void>(one.append(radio::DabCandidate{
            channel(kAwayChannel), radio::DabServiceId{kLinkedAwaySid}}));
        return one;
    }

    /// One step of the search.
    // uses-cert: stamp GOLD 5DDE-1414-096B-9B59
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

// uses-cert: stamp GOLD 8B4E-7EE7-FA9C-9116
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

// uses-cert: stamp GOLD 4F01-6166-BD18-3D6E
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

// uses-cert: stamp GOLD D397-CFE4-D910-83C7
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
