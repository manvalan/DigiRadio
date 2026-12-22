// uses-cert: stamp-file GOLD FA63-2410-78AF-F16B
/// @file
/// Host tests of the radio service when the chip can no longer be talked
/// to.

#include <algorithm>

#include <gtest/gtest.h>

#include "fm_test_values.hpp"
#include "service_rig.hpp"

namespace {

using radio_test::ServiceRig;

/// The FM command of the tests.
// uses-cert: stamp GOLD 8C50-D94C-5082-C5A8
radio::RadioCommand tuneFm()
{
    return radio::command::TuneFm{
        *radio_test::fmAt(radio_test::kMidKhz)};
}

/// The command failed for this reason and left no booted chip behind.
// uses-cert: stamp GOLD 675C-1CF1-81AA-1CE3
void expectForgotten(const radio::CommandStatus& status,
                     radio::RadioError error)
{
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), error);
    EXPECT_EQ(status.health.lastError, error);
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::NotBooted);
    EXPECT_FALSE(status.health.fm.has_value());
}

/// The next tune works and powers the chip up again, once.
// uses-cert: stamp GOLD 27A0-C913-68A0-D64C
void expectRebootOnNextTune(ServiceRig& rig)
{
    rig.bench.journal.clear();
    ASSERT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
    EXPECT_EQ(std::ranges::count(rig.opcodes(), radio_test::kSeenPowerUp),
              1);
}

}  // namespace

/// A mute chip is held in reset; the next command boots it again.
// uses-cert: stamp GOLD 12F4-DEC7-F529-958A
TEST(RadioServiceFault, AMuteChipIsBootedAgain)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
    // Mute once the tune is written: earlier reads are dressed by the fake.
    rig.bench.chip.script().muteFrom = radio_test::kSeenFmTune;
    expectForgotten(rig.service.handle(tuneFm()),
                    radio::RadioError::ChipMute);
    EXPECT_EQ(rig.bench.journal.back(),
              (radio_test::Event{radio_test::Step::Rstb, 0}));
    rig.bench.chip.script().muteFrom.reset();
    rig.bench.chip.script().mute = false;
    expectRebootOnNextTune(rig);
}

/// The same after a failed bus.
// uses-cert: stamp GOLD 9C63-CF63-EE94-0813
TEST(RadioServiceFault, ABusFailureBootsTheChipAgain)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
    rig.chip.breakBus();
    expectForgotten(rig.service.handle(tuneFm()), radio::RadioError::Bus);
    rig.chip.repairBus();
    expectRebootOnNextTune(rig);
}

/// Without a command nothing boots the chip again.
// uses-cert: stamp GOLD 539F-A915-C0AF-A08E
TEST(RadioServiceFault, ARefreshDoesNotBootTheForgottenChip)
{
    ServiceRig rig;
    ASSERT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
    rig.chip.breakBus();
    ASSERT_FALSE(rig.service.handle(tuneFm()).outcome.has_value());
    rig.chip.repairBus();
    rig.bench.journal.clear();
    const auto status = rig.service.handle(radio::command::Refresh{});
    EXPECT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.health.lastError, radio::RadioError::Bus);
    EXPECT_TRUE(rig.bench.journal.empty());
}
