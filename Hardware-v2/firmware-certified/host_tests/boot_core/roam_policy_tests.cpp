// uses-cert: stamp-file GOLD 9604-72A1-1BBD-2D2D
/// @file
/// Host tests of the rule that moves the station to a stronger node.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "boot/roam_policy.hpp"
#include "boot/wifi_roam_constants.hpp"
#include "roam_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

using boot::ApCandidate;
using boot::RoamInput;

/// A node seen by a scan.
// uses-cert: stamp GOLD 0A9C-AB3E-4940-AE4C
ApCandidate node(const boot::Bssid& bssid, core::Level<core::dBm> rssi)
{
    return ApCandidate{bssid, rssi, roam_test::kChannel};
}

/// The reading of the weak link at the given time with the given nodes.
// uses-cert: stamp GOLD AC0C-7789-E5F9-AFC5
RoamInput weakAt(core::Delay<core::ms> now,
                 const std::vector<ApCandidate>& nodes)
{
    const boot::LinkInfo link{roam_test::kWeak, roam_test::kCurrent,
                              roam_test::kChannel, roam_test::kSleep};
    return RoamInput{link, nodes, at(now), false};
}

/// Feeds the policy as many weak readings as are required, five seconds apart.
// uses-cert: stamp GOLD 0BF2-C3FB-FFB6-C959
void feedRequired(boot::RoamPolicy& policy, const std::vector<ApCandidate>& n)
{
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(weakAt(roam_test::kStart + roam_test::kStep * i, n));
    }
}

}  // namespace

/// A strong signal never asks for a move.
// uses-cert: stamp GOLD D192-5F5E-E9D2-D6B8
TEST(RoamPolicy, AStrongSignalStays)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    const boot::LinkInfo link{roam_test::kStrong, roam_test::kCurrent,
                              roam_test::kChannel, roam_test::kSleep};
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(RoamInput{link, nodes, at(roam_test::kStart), false});
    }
    EXPECT_FALSE(policy.decision().has_value());
}

/// One weak reading less than required is not enough.
// uses-cert: stamp GOLD 0BA9-CAFD-0322-D01F
TEST(RoamPolicy, TooFewWeakReadingsStay)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    policy.observe(weakAt(roam_test::kStart, nodes));
    policy.observe(weakAt(roam_test::kStart + roam_test::kStep, nodes));
    EXPECT_FALSE(policy.decision().has_value());
}

/// The required weak readings and a much better node make the move.
// uses-cert: stamp GOLD F9D6-656E-528D-1ADF
TEST(RoamPolicy, WeakReadingsAndABetterNodeMove)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    feedRequired(policy, nodes);
    ASSERT_TRUE(policy.decision().has_value());
    EXPECT_EQ(*policy.decision(), roam_test::kFirst);
}

/// A node one dB short of the hysteresis is not worth the move.
// uses-cert: stamp GOLD 525D-D482-2E0E-EE60
TEST(RoamPolicy, ANodeShortOfTheHysteresisStays)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kJustShort)};
    feedRequired(policy, nodes);
    EXPECT_FALSE(policy.decision().has_value());
}

/// A node exactly at the hysteresis is worth the move.
// uses-cert: stamp GOLD BB10-8A5A-D770-06AE
TEST(RoamPolicy, ANodeAtTheHysteresisMoves)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kEnough)};
    feedRequired(policy, nodes);
    EXPECT_TRUE(policy.decision().has_value());
}

/// Of two good nodes the stronger one is chosen.
// uses-cert: stamp GOLD C51A-9DAE-C404-0439
TEST(RoamPolicy, TheStrongerNodeWins)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{
        node(roam_test::kFirst, roam_test::kGood),
        node(roam_test::kSecond, roam_test::kBest)};
    feedRequired(policy, nodes);
    ASSERT_TRUE(policy.decision().has_value());
    EXPECT_EQ(*policy.decision(), roam_test::kSecond);
}

/// The node the station is already joined to is never a target.
// uses-cert: stamp GOLD 6832-3C70-BF4C-2139
TEST(RoamPolicy, TheCurrentNodeIsNeverATarget)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kCurrent,
                                              roam_test::kBest)};
    feedRequired(policy, nodes);
    EXPECT_FALSE(policy.decision().has_value());
}

/// A strong reading in the middle restarts the count of weak readings.
// uses-cert: stamp GOLD 5618-E2DB-C51F-FA9A
TEST(RoamPolicy, AStrongReadingRestartsTheCount)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    policy.observe(weakAt(roam_test::kStart, nodes));
    policy.observe(weakAt(roam_test::kStart, nodes));
    const boot::LinkInfo strong{roam_test::kStrong, roam_test::kCurrent,
                                roam_test::kChannel, roam_test::kSleep};
    policy.observe(RoamInput{strong, nodes, at(roam_test::kStart), false});
    policy.observe(weakAt(roam_test::kStart, nodes));
    EXPECT_FALSE(policy.decision().has_value());
}

/// During an update the policy stays, and the weak readings are not lost.
// uses-cert: stamp GOLD 130D-EB32-B9CA-0C2C
TEST(RoamPolicy, NoMoveDuringAnUpdateAndTheCountIsKept)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    auto busy = weakAt(roam_test::kStart, nodes);
    busy.otaActive = true;
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(busy);
    }
    EXPECT_FALSE(policy.decision().has_value());
    policy.observe(weakAt(roam_test::kStart, nodes));
    EXPECT_TRUE(policy.decision().has_value());
}

/// After a move the next one waits for the pause, then goes ahead.
// uses-cert: stamp GOLD E65E-821F-5F86-5541
TEST(RoamPolicy, TheNextMoveWaitsForThePause)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    feedRequired(policy, nodes);
    const auto movedAt = roam_test::kStart;
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(weakAt(movedAt + roam_test::kJustUnderPause, nodes));
    }
    EXPECT_FALSE(policy.decision().has_value());
    policy.observe(weakAt(movedAt + boot::kRoamMinInterval
                              + roam_test::kStep
                                    * boot::kRoamWeakReadingsRequired,
                          nodes));
    EXPECT_TRUE(policy.decision().has_value());
}

/// The pause is measured across 2^32 ms, where a 32-bit uptime would wrap.
// uses-cert: stamp GOLD F8EC-2EDD-D1A2-AF15
TEST(RoamPolicy, ThePauseHoldsPastThirtyTwoBits)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(weakAt(roam_test::kBeforeWrap, nodes));
    }
    ASSERT_TRUE(policy.decision().has_value());
    const core::Delay<core::ms> wrapped =
        roam_test::kBeforeWrap + roam_test::kJustUnderPause;
    ASSERT_GT(wrapped.value(), roam_test::kThirtyTwoBitRange);
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(weakAt(wrapped, nodes));
    }
    EXPECT_FALSE(policy.decision().has_value());
}
