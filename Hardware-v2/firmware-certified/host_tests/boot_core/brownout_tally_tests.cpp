// uses-cert: stamp-file GOLD 33CC-7DC5-B963-B7F8
/// @file
/// Host tests of the brownout count and of its place in the start order.

#include <cstddef>
#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "application_fixtures.hpp"
#include "boot/brownout_tally.hpp"
#include "brownout_fakes.hpp"
#include "fakes.hpp"
#include "test_constants.hpp"

namespace {

/// Most brownouts the counter holds.
constexpr std::uint8_t kFullCount =
    std::numeric_limits<std::uint8_t>::max();

}  // namespace

/// Fixture with an empty counter and a chosen reset cause.
// uses-cert: stamp GOLD A3C6-31F7-3476-4348
class BrownoutTallyTest : public ::testing::Test {
protected:
    /// Records one boot after a reset of the given cause.
    // uses-cert: stamp GOLD 2704-46FE-F473-3B55
    void bootAfter(boot::ResetKind kind)
    {
        resets_.setLastReset(kind);
        tally_.recordBoot(resets_, log_);
    }

    fakes::CallLog calls_;
    fakes::FakeResetHistory resets_{calls_};
    fakes::FakeBrownoutLog log_;
    boot::BrownoutTally tally_;
};

// uses-cert: stamp GOLD B733-34AA-F8DE-800A
TEST_F(BrownoutTallyTest, NothingIsShownBeforeTheBootIsRecorded)
{
    EXPECT_FALSE(tally_.count().has_value());
}

// uses-cert: stamp GOLD 3191-2217-CB45-0007
TEST_F(BrownoutTallyTest, EveryBrownoutBootAddsOne)
{
    for (std::size_t boot = 0; boot < boot_test::kManyBoots; ++boot) {
        bootAfter(boot::ResetKind::Brownout);
    }
    EXPECT_EQ(log_.brownoutCount().value(), boot_test::kManyBoots);
    EXPECT_EQ(tally_.count(), boot_test::kManyBoots);
}

// uses-cert: stamp GOLD B1EE-3ED2-B82A-2732
TEST_F(BrownoutTallyTest, OtherResetsShowTheCountAndKeepIt)
{
    bootAfter(boot::ResetKind::Brownout);
    bootAfter(boot::ResetKind::Panic);
    bootAfter(boot::ResetKind::PowerOn);
    EXPECT_EQ(tally_.count(), 1);
}

// uses-cert: stamp GOLD A208-80DD-1724-1F7A
TEST_F(BrownoutTallyTest, TheCountStopsAtTheLargestValue)
{
    log_.setCount(kFullCount);
    bootAfter(boot::ResetKind::Brownout);
    EXPECT_EQ(tally_.count(), kFullCount);
}

// uses-cert: stamp GOLD 6144-AB37-C724-CF42
TEST_F(BrownoutTallyTest, AnUnreadableCounterShowsNoValue)
{
    log_.failReads();
    bootAfter(boot::ResetKind::Brownout);
    EXPECT_FALSE(tally_.count().has_value());
}

// uses-cert: stamp GOLD 82DE-EDEA-A5F4-EB6E
TEST_F(BrownoutTallyTest, AFailedWriteShowsWhatIsStored)
{
    log_.failWrites();
    bootAfter(boot::ResetKind::Brownout);
    EXPECT_EQ(tally_.count(), 0);
}

/// Fixture: the board of the application tests.
// uses-cert: stamp GOLD 3C54-6D87-107C-FED3
class BrownoutStartTest : public ApplicationTest {};

/// The start order counts the brownout that began the boot.
// uses-cert: stamp GOLD 40F9-F820-0BDA-C0FC
TEST_F(BrownoutStartTest, TheStartCountsABrownout)
{
    recovery_.brownouts.resets.setLastReset(boot::ResetKind::Brownout);
    static_cast<void>(application().startOrder());
    EXPECT_EQ(recovery_.brownouts.tally.count(), 1);
}
