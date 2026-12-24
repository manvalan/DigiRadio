// uses-cert: stamp-file GOLD B19E-A5CD-2363-BB64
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
// uses-cert: stamp GOLD 8EAD-9405-C98D-CDE6
class BrownoutTallyTest : public ::testing::Test {
protected:
    /// Records one boot after a reset of the given cause.
    // uses-cert: stamp GOLD 1160-0674-197A-4862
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

// uses-cert: stamp GOLD 5396-D5E7-08DC-5356
TEST_F(BrownoutTallyTest, NothingIsShownBeforeTheBootIsRecorded)
{
    EXPECT_FALSE(tally_.count().has_value());
}

// uses-cert: stamp GOLD BFF1-74D7-D0B9-0922
TEST_F(BrownoutTallyTest, EveryBrownoutBootAddsOne)
{
    for (std::size_t boot = 0; boot < boot_test::kManyBoots; ++boot) {
        bootAfter(boot::ResetKind::Brownout);
    }
    EXPECT_EQ(log_.brownoutCount().value(), boot_test::kManyBoots);
    EXPECT_EQ(tally_.count(), boot_test::kManyBoots);
}

// uses-cert: stamp GOLD 8334-5008-970C-846A
TEST_F(BrownoutTallyTest, OtherResetsShowTheCountAndKeepIt)
{
    bootAfter(boot::ResetKind::Brownout);
    bootAfter(boot::ResetKind::Panic);
    bootAfter(boot::ResetKind::PowerOn);
    EXPECT_EQ(tally_.count(), 1);
}

// uses-cert: stamp GOLD 3439-26B3-0D15-41F0
TEST_F(BrownoutTallyTest, TheCountStopsAtTheLargestValue)
{
    log_.setCount(kFullCount);
    bootAfter(boot::ResetKind::Brownout);
    EXPECT_EQ(tally_.count(), kFullCount);
}

// uses-cert: stamp GOLD 6D6E-7DBE-BBF7-B9FD
TEST_F(BrownoutTallyTest, AnUnreadableCounterShowsNoValue)
{
    log_.failReads();
    bootAfter(boot::ResetKind::Brownout);
    EXPECT_FALSE(tally_.count().has_value());
}

// uses-cert: stamp GOLD 84D4-A7F4-6CED-A574
TEST_F(BrownoutTallyTest, AFailedWriteShowsWhatIsStored)
{
    log_.failWrites();
    bootAfter(boot::ResetKind::Brownout);
    EXPECT_EQ(tally_.count(), 0);
}

/// Fixture: the board of the application tests.
// uses-cert: stamp GOLD C8FE-EFAB-4383-ABD1
class BrownoutStartTest : public ApplicationTest {};

/// The start order counts the brownout that began the boot.
// uses-cert: stamp GOLD E366-9AAA-DD78-7384
TEST_F(BrownoutStartTest, TheStartCountsABrownout)
{
    recovery_.brownouts.resets.setLastReset(boot::ResetKind::Brownout);
    static_cast<void>(application().startOrder());
    EXPECT_EQ(recovery_.brownouts.tally.count(), 1);
}
