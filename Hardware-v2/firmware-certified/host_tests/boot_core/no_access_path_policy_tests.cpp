// uses-cert: stamp-file GOLD 007F-6662-9F71-9A4D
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
// uses-cert: stamp GOLD 9E97-6900-D9BD-A444
struct Looks {
    std::size_t asked = 0;
};

/// Stored ways that the test sets.
// uses-cert: stamp GOLD 99C7-F803-2FF3-D26E
class Stored final : public boot::IStoredWaysIn {
public:
    // uses-cert: stamp GOLD ACCA-6699-AB4D-98DD
    explicit Stored(Looks& looks) : looks_(looks) {}

    WaysIn held = WaysIn::None;

    // uses-cert: stamp GOLD 04B1-B606-FC47-5F82
    [[nodiscard]] WaysIn look() const override
    {
        ++looks_.asked;
        return held;
    }

private:
    Looks& looks_;
};

/// A policy started at instant zero over a board with no way in.
// uses-cert: stamp GOLD C498-74CC-C47B-6D17
class NoAccessPathPolicyTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD F69C-41CC-DE9F-C597
    void observe(NetworkReach reach, core::Delay<core::ms> when)
    {
        policy_.observe(reach, stored_, at(when));
    }

    Looks looks_;
    Stored stored_{looks_};
    boot::NoAccessPathPolicy policy_{at(core::Delay<core::ms>{0})};
};

}  // namespace

// uses-cert: stamp GOLD F272-0F69-5131-A3AF
TEST_F(NoAccessPathPolicyTest, TheDelayIsTwoMinutes)
{
    EXPECT_EQ(boot::kNoAccessPathSafeDelay, kDelay);
}

// uses-cert: stamp GOLD F503-E59C-BF50-AFF8
TEST_F(NoAccessPathPolicyTest, NoWayInGoesToSafeAtTheDelayAndNotBefore)
{
    observe(NetworkReach::Offline, kAlmost);
    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::Stay);
    EXPECT_EQ(looks_.asked, 0U);

    observe(NetworkReach::Offline, kDelay);

    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::GoToSafe);
}

// uses-cert: stamp GOLD 7694-1640-15D6-E478
TEST_F(NoAccessPathPolicyTest, TheDelayCountsFromTheLastTimeOnline)
{
    observe(NetworkReach::Online, kDelay);
    observe(NetworkReach::Offline, kDelay + kAlmost);
    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::Stay);

    observe(NetworkReach::Offline, kDelay + kDelay);

    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::GoToSafe);
}

// uses-cert: stamp GOLD 348E-AB9C-7C34-EFA7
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

// uses-cert: stamp GOLD 4072-8805-646F-3BBC
TEST_F(NoAccessPathPolicyTest, GoToSafeStays)
{
    observe(NetworkReach::Offline, kDelay);

    observe(NetworkReach::Online, kDelay + kDelay);

    EXPECT_EQ(policy_.verdict(), NoAccessVerdict::GoToSafe);
}
