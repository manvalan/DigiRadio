// uses-cert: stamp-file GOLD 6716-A996-A9EC-3E56
/// @file
/// Host tests of the follow controller.

#include <gtest/gtest.h>

#include "fake_af_store.hpp"
#include "fake_radio_use.hpp"
#include "follow_rig.hpp"
#include "radio/follow_controller.hpp"

namespace {

using namespace radio_test;

// uses-cert: stamp GOLD 5971-C396-46C3-926D
radio::FmFrequency fm(core::Frequency<core::kHz> khz)
{
    return radio::FmFrequency::make(khz).value();
}

/// The DAB channel of an index.
// uses-cert: stamp GOLD 00E4-8E0A-0A65-B9F2
radio::DabChannel dabChannel(std::size_t index)
{
    return radio::DabChannel::fromIndex(index).value();
}

/// The whole follower over one box.
// uses-cert: stamp GOLD 06F2-B319-585F-6151
struct Follower {
    // uses-cert: stamp GOLD 8759-757E-91DA-E8CB
    Follower(radio::AfControlBox& box, FakeRadioUse& use, ServiceRig& base)
        : fm(station, box),
          dab(station, box),
          controller({fm, dab, box, use, base.wires.delay, base.bench.time})
    {
    }

    radio::FmStationReader station;
    radio::FmFollowing fm;
    radio::DabFollowing dab;
    radio::FollowController controller;
};

/// A weak station with two better alternatives, following enabled or not.
// uses-cert: stamp GOLD AC97-34E6-30A1-35F0
struct Rig {
    // uses-cert: stamp GOLD 3FC9-3116-9D27-1E03
    explicit Rig(radio::AfFollow follow)
    {
        EXPECT_TRUE(box.apply({follow, {}}));
        chip.base().chip.replies().air().rds = &rds;
        air(kHomeUnits, kWeakLevel);
        air(kBetterUnits, kGoodLevel);
        air(kOtherUnits, kBestLevel);
        EXPECT_TRUE(chip.desk.probe(fm(kHomeFm)));
    }

    // uses-cert: stamp GOLD 7770-2F68-35C5-D552
    void air(std::uint16_t units, std::uint8_t level)
    {
        chip.fm.air(units, {level});
        rds.identify(units, kHomePi, kAfBoth);
    }

    /// One turn, one idle period after the last.
    // uses-cert: stamp GOLD 0D59-F32E-D21C-4EBE
    void turn()
    {
        chip.base().bench.time.wait(radio::kFollowIdlePeriod);
        EXPECT_TRUE(follower.controller.run(chip.scan.hardware));
    }

    // uses-cert: stamp GOLD 6273-DDD1-0E18-637B
    void turns(std::size_t count)
    {
        for (std::size_t n = 0; n < count; ++n) {
            turn();
        }
    }

    /// Turns until a search runs.
    // uses-cert: stamp GOLD F8F0-5450-86B7-B0B1
    void hunt()
    {
        for (std::size_t n = 0; n < kSearchTurns && !isBusy(); ++n) {
            turn();
        }
        ASSERT_TRUE(isBusy()) << "no search started";
    }

    // uses-cert: stamp GOLD 1B11-BC88-E034-3807
    [[nodiscard]] bool isBusy() const { return follower.controller.isBusy(); }

    FollowRig chip;
    FakeBandRds rds;
    FakeAfStore store;
    FakeRadioUse use;
    radio::AfControlBox box{store};
    Follower follower{box, use, chip.base()};
};

// uses-cert: stamp GOLD D7D0-02C7-08D6-94D6
TEST(FollowController, DisabledNeverUsesTheChip)
{
    Rig rig(radio::AfFollow::Disabled);
    const auto before = rig.chip.base().chip.transfers();
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.base().chip.transfers(), before);
    EXPECT_FALSE(rig.isBusy());
}

// uses-cert: stamp GOLD EAB0-EEF3-A877-AF92
TEST(FollowController, MovesToTheBetterStation)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.fm.tuned(), kOtherUnits);
    EXPECT_FALSE(rig.isBusy());
}

// uses-cert: stamp GOLD 4ED6-7DF0-D126-80C3
TEST(FollowController, AsksForShortTurnsOnlyWhileSearching)
{
    Rig rig(radio::AfFollow::Enabled);
    const auto& unit = rig.follower.controller;
    EXPECT_EQ(unit.period(radio::kFollowIdlePeriod), radio::kFollowIdlePeriod);
    rig.hunt();
    EXPECT_EQ(unit.period(radio::kFollowIdlePeriod), radio::kFollowStepPeriod);
}

// uses-cert: stamp GOLD 91DD-40CF-94C4-5484
TEST(FollowController, AnotherSourceEndsASearchAtHome)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.hunt();
    rig.use.now = radio::RadioUse::OtherSource;
    rig.turn();
    EXPECT_FALSE(rig.isBusy());
    EXPECT_EQ(rig.chip.fm.tuned(), kHomeUnits);
}

// uses-cert: stamp GOLD E4E6-CFE9-83AD-4365
TEST(FollowController, AScanKeepsItFromStarting)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.use.now = radio::RadioUse::Scanning;
    const auto before = rig.chip.base().chip.transfers();
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.base().chip.transfers(), before);
}

// uses-cert: stamp GOLD 126E-6B97-C4BB-694E
TEST(FollowController, ACommandGetsTheStationBackFirst)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.hunt();
    rig.follower.controller.prepareFor(radio::command::Refresh{});
    rig.turn();
    EXPECT_FALSE(rig.isBusy());
    EXPECT_EQ(rig.chip.fm.tuned(), kHomeUnits);
    EXPECT_EQ(rig.chip.fm.mutes().back(), 0);
}

// uses-cert: stamp GOLD 9BB5-BEFB-55ED-6285
TEST(FollowController, ARetuneDropsTheSearchAndOnlyUnmutes)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.hunt();
    rig.follower.controller.prepareFor(
        radio::command::TuneFm{fm(kBetterFm), radio::TuneOrigin::Person});
    rig.turn();
    EXPECT_FALSE(rig.isBusy());
    EXPECT_EQ(rig.chip.fm.mutes().back(), 0);
}

// uses-cert: stamp GOLD 4BE3-E2CF-C7D8-A3CF
TEST(FollowController, NothingPlayingForgetsTheSearch)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.hunt();
    rig.follower.controller.follow(radio::Listening{});
    EXPECT_FALSE(rig.isBusy());
}

/// The user plays a DAB service, following enabled.
// uses-cert: stamp GOLD 5050-BD2A-3743-9B60
struct DabRig {
    // uses-cert: stamp GOLD A7DE-4110-645C-32F3
    explicit DabRig(std::span<const std::uint8_t> linking)
    {
        EXPECT_TRUE(box.apply({radio::AfFollow::Enabled, {}}));
        auto& replies = chip.base().chip.replies();
        replies.air().rds = &rds;
        replies.answerWith(kSeenLinking, linking);
        replies.answerWith(kSeenOeServices, kNoEnsembles);
        replies.answerWith(kSeenFreqInfo, kAwayFrequencies);
        chip.dab.air(kHomeChannel, {kFineFic});
        play();
    }

    /// Plays the home service.
    // uses-cert: stamp GOLD B491-4DB3-9677-76B9
    void play()
    {
        EXPECT_TRUE(chip.desk.startDab(dabChannel(kHomeChannel)));
        EXPECT_TRUE(chip.desk.pollDab());
        EXPECT_TRUE(chip.desk.loadServices());
        EXPECT_TRUE(chip.desk.play(radio::DabServiceId{kHomeSid}));
    }

    /// One turn, one idle period after the last.
    // uses-cert: stamp GOLD C94A-D521-03A5-E3E4
    void turn()
    {
        chip.base().bench.time.wait(radio::kFollowIdlePeriod);
        EXPECT_TRUE(follower.controller.run(chip.scan.hardware));
    }

    /// Listens long enough to read the linking, then loses the signal.
    // uses-cert: stamp GOLD 6F14-28A5-226E-F586
    void lose()
    {
        for (std::size_t n = 0; n < kListenTurns; ++n) {
            turn();
        }
        chip.dab.air(kHomeChannel, {kLostFic});
    }

    FollowRig chip;
    FakeBandRds rds;
    FakeAfStore store;
    FakeRadioUse use;
    radio::AfControlBox box{store};
    Follower follower{box, use, chip.base()};
};

// uses-cert: stamp GOLD 598C-5BF0-581C-5924
TEST(FollowController, ACommandInADabSearchGivesTheEnsembleBack)
{
    DabRig rig{kHomeLinking};
    rig.chip.dab.air(kAwayChannel, {kUsableFic});
    rig.lose();
    const auto away = dabChannel(kAwayChannel);
    for (std::size_t n = 0;
         n < kHuntTurns && rig.chip.desk.listening().dab != away; ++n) {
        rig.turn();
    }
    ASSERT_EQ(rig.chip.desk.listening().dab, away);
    ASSERT_TRUE(rig.follower.controller.isBusy());
    rig.follower.controller.prepareFor(radio::command::Refresh{});
    rig.turn();
    EXPECT_FALSE(rig.follower.controller.isBusy());
    EXPECT_EQ(rig.chip.desk.listening().dab, dabChannel(kHomeChannel));
}

// uses-cert: stamp GOLD 67A4-8A76-9DE5-5CF8
TEST(FollowController, AStationChosenByTheUserEndsTheFallback)
{
    DabRig rig{kFmOnlyLinking};
    rig.chip.fm.air(kBetterUnits, {kGoodLevel});
    rig.rds.identify(kBetterUnits, kHomePi, kAfBoth);
    rig.lose();
    const auto onFm = radio::FallbackState::OnFmFallback;
    for (std::size_t n = 0;
         n < kHuntTurns && rig.box.stats().fallback != onFm; ++n) {
        rig.turn();
    }
    ASSERT_EQ(rig.box.stats().fallback, onFm);
    rig.follower.controller.prepareFor(
        radio::command::TuneFm{fm(kOtherFm), radio::TuneOrigin::Person});
    EXPECT_EQ(rig.box.stats().fallback, radio::FallbackState::OnOrigin);
}

}  // namespace
