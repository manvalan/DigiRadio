// uses-cert: stamp-file GOLD A89A-1725-35D0-322A
/// @file
/// Host tests of the rule that moves the station to a stronger node.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "boot/roam_policy.hpp"
#include "boot/wifi_roam_constants.hpp"
#include "roam_test_constants.hpp"

namespace {

using boot::ApCandidate;
using boot::RoamInput;

/// A node seen by a scan.
// uses-cert: stamp GOLD 2253-E132-6822-5D7F
ApCandidate node(const boot::Bssid& bssid, std::int8_t rssi)
{
    return ApCandidate{bssid, rssi, roam_test::kChannel};
}

/// The reading of the weak link at the given time with the given nodes.
// uses-cert: stamp GOLD 0DC2-3B70-81C9-DD88
RoamInput weakAt(std::uint32_t nowMs, const std::vector<ApCandidate>& nodes)
{
    const boot::LinkInfo link{roam_test::kWeak, roam_test::kCurrent,
                              roam_test::kChannel};
    return RoamInput{link, nodes, nowMs, false};
}

/// Feeds the policy as many weak readings as are required, five seconds apart.
// uses-cert: stamp GOLD 10CB-4CFD-B29D-2A18
void feedRequired(boot::RoamPolicy& policy, const std::vector<ApCandidate>& n)
{
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(weakAt(roam_test::kStart + i * roam_test::kStep, n));
    }
}

}  // namespace

/// A strong signal never asks for a move.
// uses-cert: stamp GOLD 003A-CE0B-1D6D-4990
TEST(RoamPolicy, AStrongSignalStays)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    const boot::LinkInfo link{roam_test::kStrong, roam_test::kCurrent,
                              roam_test::kChannel};
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(RoamInput{link, nodes, roam_test::kStart, false});
    }
    EXPECT_FALSE(policy.decision().has_value());
}

/// One weak reading less than required is not enough.
// uses-cert: stamp GOLD 0EDE-173E-85FB-3741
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
// uses-cert: stamp GOLD A115-A1C5-4042-A10E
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
// uses-cert: stamp GOLD 9F56-0274-784C-B374
TEST(RoamPolicy, ANodeShortOfTheHysteresisStays)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kJustShort)};
    feedRequired(policy, nodes);
    EXPECT_FALSE(policy.decision().has_value());
}

/// A node exactly at the hysteresis is worth the move.
// uses-cert: stamp GOLD 5DDE-5B05-9BE4-41AC
TEST(RoamPolicy, ANodeAtTheHysteresisMoves)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kEnough)};
    feedRequired(policy, nodes);
    EXPECT_TRUE(policy.decision().has_value());
}

/// Of two good nodes the stronger one is chosen.
// uses-cert: stamp GOLD C3F5-73D0-1EED-35E3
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
// uses-cert: stamp GOLD 1C8D-BA57-487C-C4DB
TEST(RoamPolicy, TheCurrentNodeIsNeverATarget)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kCurrent,
                                              roam_test::kBest)};
    feedRequired(policy, nodes);
    EXPECT_FALSE(policy.decision().has_value());
}

/// A strong reading in the middle restarts the count of weak readings.
// uses-cert: stamp GOLD 1387-FC8D-9287-D1D4
TEST(RoamPolicy, AStrongReadingRestartsTheCount)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    policy.observe(weakAt(roam_test::kStart, nodes));
    policy.observe(weakAt(roam_test::kStart, nodes));
    const boot::LinkInfo strong{roam_test::kStrong, roam_test::kCurrent,
                                roam_test::kChannel};
    policy.observe(RoamInput{strong, nodes, roam_test::kStart, false});
    policy.observe(weakAt(roam_test::kStart, nodes));
    EXPECT_FALSE(policy.decision().has_value());
}

/// During an update the policy stays, and the weak readings are not lost.
// uses-cert: stamp GOLD 7907-CB4A-23E4-FB42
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
// uses-cert: stamp GOLD 4BAD-4F01-69A7-D483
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
    policy.observe(weakAt(movedAt + boot::kRoamMinIntervalMs
                              + boot::kRoamWeakReadingsRequired
                                    * roam_test::kStep,
                          nodes));
    EXPECT_TRUE(policy.decision().has_value());
}

/// The pause is measured correctly when the 32-bit counter wraps.
// uses-cert: stamp GOLD 32AD-AB0E-CB82-6882
TEST(RoamPolicy, ThePauseSurvivesTheWrapOfTheCounter)
{
    boot::RoamPolicy policy;
    const std::vector<ApCandidate> nodes{node(roam_test::kFirst,
                                              roam_test::kBest)};
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(weakAt(roam_test::kBeforeWrap, nodes));
    }
    ASSERT_TRUE(policy.decision().has_value());
    const std::uint32_t wrapped =
        roam_test::kBeforeWrap + roam_test::kJustUnderPause;
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        policy.observe(weakAt(wrapped, nodes));
    }
    EXPECT_FALSE(policy.decision().has_value());
}
