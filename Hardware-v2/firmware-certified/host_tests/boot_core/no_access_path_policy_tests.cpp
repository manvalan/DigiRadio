// uses-cert: stamp-file GOLD 8CB9-A1A3-10DA-2708
/// @file
/// Tests of the rule of the board that nobody could reach.
#include <cstddef>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/no_access_path_policy.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using boot::NetworkReach;
using boot::NoAccessVerdict;
using boot::WaysIn;
using test_time::at;

/// Delay the rule must wait, and one millisecond less.
constexpr core::Delay<core::ms> kDelay = boot_test::kExpectedNoAccessDelay;
constexpr core::Delay<core::ms> kAlmost = kDelay - core::Delay<core::ms>{1};

/// Counts the looks of the policy.
// uses-cert: stamp GOLD D7EE-E94F-4CE9-F74D
struct Looks {
    std::size_t asked = 0;
};

/// Stored ways that the test sets.
// uses-cert: stamp GOLD 03AB-FF2F-AB35-181D
class Stored final : public boot::IStoredWaysIn {
public:
    // uses-cert: stamp GOLD 4B33-5E9C-EDE9-07E2
    explicit Stored(Looks& looks) : looks_(looks) {}

    WaysIn held = WaysIn::None;

    // uses-cert: stamp GOLD ECCE-5239-7BD7-07B6
    [[nodiscard]] WaysIn look() const override
    {
        ++looks_.asked;
        return held;
    }

private:
    Looks& looks_;
};

/// A policy started at instant zero over a board with no way in.
// uses-cert: stamp GOLD 38D5-D4DB-8092-1EBB
class NoAccessPathPolicyTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD D862-2EED-5BFB-B665
    void observe(NetworkReach reach, core::Delay<core::ms> when)
    {
        policy_.observe(reach, stored_, at(when));
    }

    Looks looks_;
    Stored stored_{looks_};
    boot::NoAccessPathPolicy policy_{at(core::Delay<core::ms>{0})};
};

}  // namespace

// uses-cert: stamp GOLD 4F65-453B-FFEF-7BA3
TEST_F(NoAccessPathPolicyTest, TheDelayIsTwoMinutes)
{
    EXPECT_EQ(boot::kNoAccessPathSafeDelay, kDelay);
}

// uses-cert: stamp GOLD A9BE-3622-75D3-4A9C
TEST_F(NoAccessPathPolicyTest, NoWayInGoesToSafeAtTheDelayAndNotBefore)
{
    observe(NetworkReach::Offline, kAlmost);
    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::Stay);
    EXPECT_EQ(looks_.asked, 0U);

    observe(NetworkReach::Offline, kDelay);

    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::GoToSafe);
}

// uses-cert: stamp GOLD 8B17-1C06-C3BB-EC67
TEST_F(NoAccessPathPolicyTest, TheDelayCountsFromTheLastTimeOnline)
{
    observe(NetworkReach::Online, kDelay);
    observe(NetworkReach::Offline, kDelay + kAlmost);
    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::Stay);

    observe(NetworkReach::Offline, kDelay + kDelay);

    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::GoToSafe);
}

// uses-cert: stamp GOLD F4B1-EB64-0410-049E
TEST_F(NoAccessPathPolicyTest, AWayInIsAskedForOncePerDelay)
{
    stored_.held = WaysIn::Some;

    observe(NetworkReach::Offline, kDelay);
    observe(NetworkReach::Offline, kDelay + kAlmost);

    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::Stay);
    EXPECT_EQ(looks_.asked, 1U);
    observe(NetworkReach::Offline, kDelay + kDelay);
    EXPECT_EQ(looks_.asked, 2U);
}

// uses-cert: stamp GOLD 023D-76CA-FFD6-38A6
TEST_F(NoAccessPathPolicyTest, GoToSafeStays)
{
    observe(NetworkReach::Offline, kDelay);

    observe(NetworkReach::Online, kDelay + kDelay);

    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::GoToSafe);
}
