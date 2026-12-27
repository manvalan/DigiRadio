// uses-cert: stamp-file GOLD A52E-48E4-0C74-B419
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
// uses-cert: stamp GOLD 8CA1-8810-1A24-E1FF
radio::RadioCommand tuneFm()
{
    return radio::command::TuneFm{
        *radio_test::fmAt(radio_test::kMidKhz), radio::TuneOrigin::Person};
}

/// The command failed for this reason and left no booted chip behind.
// uses-cert: stamp GOLD 0DC3-7B6B-BFFB-8778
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
// uses-cert: stamp GOLD 2DD8-C24B-3F99-7934
void expectRebootOnNextTune(ServiceRig& rig)
{
    rig.bench.journal.clear();
    ASSERT_TRUE(rig.service.handle(tuneFm()).outcome.has_value());
    EXPECT_EQ(std::ranges::count(rig.opcodes(), radio_test::kSeenPowerUp),
              1);
}

/// Writes of the reset line that hold the chip in reset.
// uses-cert: stamp GOLD A642-F40B-97C7-BE26
std::ptrdiff_t assertions(const radio_test::Journal& journal)
{
    return std::ranges::count(
        journal, radio_test::Event{radio_test::Step::Rstb, 0});
}

}  // namespace

/// A mute chip is held in reset; the next command boots it again.
// uses-cert: stamp GOLD FE44-8265-92DC-A8A9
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
// uses-cert: stamp GOLD 1111-C79C-59DB-3F61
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
// uses-cert: stamp GOLD B286-3AA1-34B7-92F6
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

/// A boot that failed on a mute chip keeps the band it was asked for and
/// gets no second reset from the service; the next command boots again.
// uses-cert: stamp GOLD 4C8F-C3C3-7F9C-17A1
TEST(RadioServiceFault, AFailedBootKeepsTheAskedBand)
{
    ServiceRig rig;
    rig.bench.chip.script().mute = true;
    const auto status = rig.service.handle(tuneFm());
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::ChipMute);
    EXPECT_EQ(status.health.chip.run, radio::ChipRun::NotBooted);
    EXPECT_EQ(status.health.chip.band, radio::Band::Fm);
    EXPECT_EQ(assertions(rig.bench.journal), 2);
    rig.bench.chip.script().mute = false;
    expectRebootOnNextTune(rig);
}
