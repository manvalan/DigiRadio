// uses-cert: stamp-file GOLD CD22-2086-1495-15C2
/// @file
/// Host tests of the follow controller.

#include <gtest/gtest.h>

#include "fake_af_store.hpp"
#include "fake_radio_use.hpp"
#include "follow_rig.hpp"
#include "radio/follow_controller.hpp"

namespace {

using namespace radio_test;

// uses-cert: stamp GOLD 351B-C2BF-53C9-4D05
radio::FmFrequency fm(core::Frequency<core::kHz> khz)
{
    return radio::FmFrequency::make(khz).value();
}

/// The DAB channel of an index.
// uses-cert: stamp GOLD 44FA-DF67-A2B6-C8A2
radio::DabChannel dabChannel(std::size_t index)
{
    return radio::DabChannel::fromIndex(index).value();
}

/// The whole follower over one box.
// uses-cert: stamp GOLD DB16-70E6-6E85-DD51
struct Follower {
    // uses-cert: stamp GOLD 6C95-4A84-F480-FB79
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
// uses-cert: stamp GOLD 26FA-0C66-76C0-287A
struct Rig {
    // uses-cert: stamp GOLD 55AA-5611-0F71-2664
    explicit Rig(radio::AfFollow follow)
    {
        EXPECT_TRUE(box.apply({follow, {}}));
        chip.base().chip.replies().air().rds = &rds;
        air(kHomeUnits, kWeakLevel);
        air(kBetterUnits, kGoodLevel);
        air(kOtherUnits, kBestLevel);
        EXPECT_TRUE(chip.desk.probe(fm(kHomeFm)));
    }

    // uses-cert: stamp GOLD 97DA-E57F-8D34-B497
    void air(std::uint16_t units, std::uint8_t level)
    {
        chip.fm.air(units, {level});
        rds.identify(units, kHomePi, kAfBoth);
    }

    /// One turn, one idle period after the last.
    // uses-cert: stamp GOLD 32F9-7E85-CF29-C8F6
    void turn()
    {
        chip.base().bench.time.wait(radio::kFollowIdlePeriod);
        EXPECT_TRUE(follower.controller.run(chip.scan.hardware));
    }

    // uses-cert: stamp GOLD 0FD1-21F3-A90D-13C7
    void turns(std::size_t count)
    {
        for (std::size_t n = 0; n < count; ++n) {
            turn();
        }
    }

    /// Turns until a search runs.
    // uses-cert: stamp GOLD F0F2-85C1-D7DF-EB7E
    void hunt()
    {
        for (std::size_t n = 0; n < kSearchTurns && !isBusy(); ++n) {
            turn();
        }
        ASSERT_TRUE(isBusy()) << "no search started";
    }

    // uses-cert: stamp GOLD D1A7-0B36-B109-11FA
    [[nodiscard]] bool isBusy() const { return follower.controller.isBusy(); }

    FollowRig chip;
    FakeBandRds rds;
    FakeAfStore store;
    FakeRadioUse use;
    radio::AfControlBox box{store};
    Follower follower{box, use, chip.base()};
};

// uses-cert: stamp GOLD E87E-0B21-7E1B-9800
TEST(FollowController, DisabledNeverUsesTheChip)
{
    Rig rig(radio::AfFollow::Disabled);
    const auto before = rig.chip.base().chip.transfers();
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.base().chip.transfers(), before);
    EXPECT_FALSE(rig.isBusy());
}

// uses-cert: stamp GOLD 4C4A-9976-14A9-1ADE
TEST(FollowController, MovesToTheBetterStation)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.fm.tuned(), kOtherUnits);
    EXPECT_FALSE(rig.isBusy());
}

// uses-cert: stamp GOLD 648A-B5EB-AA3F-1FD5
TEST(FollowController, AsksForShortTurnsOnlyWhileSearching)
{
    Rig rig(radio::AfFollow::Enabled);
    const auto& unit = rig.follower.controller;
    EXPECT_EQ(unit.period(radio::kFollowIdlePeriod), radio::kFollowIdlePeriod);
    rig.hunt();
    EXPECT_EQ(unit.period(radio::kFollowIdlePeriod), radio::kFollowStepPeriod);
}

// uses-cert: stamp GOLD 4A7B-9D5D-0DB9-1A31
TEST(FollowController, AnotherSourceEndsASearchAtHome)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.hunt();
    rig.use.now = radio::RadioUse::OtherSource;
    rig.turn();
    EXPECT_FALSE(rig.isBusy());
    EXPECT_EQ(rig.chip.fm.tuned(), kHomeUnits);
}

// uses-cert: stamp GOLD 01C1-E7C8-D0F4-EC89
TEST(FollowController, AScanKeepsItFromStarting)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.use.now = radio::RadioUse::Scanning;
    const auto before = rig.chip.base().chip.transfers();
    rig.turns(kSearchTurns);
    EXPECT_EQ(rig.chip.base().chip.transfers(), before);
}

// uses-cert: stamp GOLD 2E3E-8861-E90E-9467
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

// uses-cert: stamp GOLD F9C9-5D3C-6897-7076
TEST(FollowController, ARetuneDropsTheSearchAndOnlyUnmutes)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.hunt();
    rig.follower.controller.prepareFor(
        radio::command::TuneFm{fm(kBetterFm)});
    rig.turn();
    EXPECT_FALSE(rig.isBusy());
    EXPECT_EQ(rig.chip.fm.mutes().back(), 0);
}

// uses-cert: stamp GOLD 1F12-D0A5-203D-6FEE
TEST(FollowController, NothingPlayingForgetsTheSearch)
{
    Rig rig(radio::AfFollow::Enabled);
    rig.hunt();
    rig.follower.controller.follow(radio::Listening{});
    EXPECT_FALSE(rig.isBusy());
}

/// The user plays a DAB service, following enabled.
// uses-cert: stamp GOLD 1F2F-2570-D3BC-A239
struct DabRig {
    // uses-cert: stamp GOLD 4E0D-1516-7386-F96A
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
    // uses-cert: stamp GOLD B036-DACC-CA45-5627
    void play()
    {
        EXPECT_TRUE(chip.desk.startDab(dabChannel(kHomeChannel)));
        EXPECT_TRUE(chip.desk.pollDab());
        EXPECT_TRUE(chip.desk.loadServices());
        EXPECT_TRUE(chip.desk.play(radio::DabServiceId{kHomeSid}));
    }

    /// One turn, one idle period after the last.
    // uses-cert: stamp GOLD 07E1-1509-5622-7E2B
    void turn()
    {
        chip.base().bench.time.wait(radio::kFollowIdlePeriod);
        EXPECT_TRUE(follower.controller.run(chip.scan.hardware));
    }

    /// Listens long enough to read the linking, then loses the signal.
    // uses-cert: stamp GOLD 30C1-B935-72A0-A6C5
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

// uses-cert: stamp GOLD 36E2-8638-29FC-0A1B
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

// uses-cert: stamp GOLD 8846-4DEC-64EA-26FD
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
        radio::command::TuneFm{fm(kOtherFm)});
    EXPECT_EQ(rig.box.stats().fallback, radio::FallbackState::OnOrigin);
}

}  // namespace
