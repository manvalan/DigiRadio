// uses-cert: stamp-file GOLD A69A-03BC-DBB3-5963
/// @file
/// Host tests of failed boots and of booting again.

#include <algorithm>

#include <gtest/gtest.h>

#include "boot_rig.hpp"

namespace {

using radio_test::Step;

/// RSTB pulled low.
constexpr radio_test::Event kHeld = {Step::Rstb, 0};

/// Times the journal shows this command.
// uses-cert: stamp GOLD B20F-4D54-D1FC-3900
std::ptrdiff_t timesSent(const radio_test::Journal& journal,
                         std::uint8_t opcode)
{
    return std::ranges::count(journal,
                              radio_test::Event{Step::Command, opcode});
}

/// Boots FM and expects this error, the chip held and the state Failed.
// uses-cert: stamp GOLD A2EB-2E30-A72F-CA40
void expectFailure(radio_test::LoaderRig& rig, radio::RadioError error)
{
    const auto result = rig.loader.boot(radio::Band::Fm);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), error);
    EXPECT_EQ(rig.loader.state().phase(), radio::BootPhase::Failed);
    EXPECT_EQ(rig.loader.state().error(), error);
    EXPECT_EQ(rig.bench.journal.back(), kHeld);
}

}  // namespace

/// A mute chip is never booted.
// uses-cert: stamp GOLD AB4B-9955-036A-F94E
TEST(BootFailure, MuteChip)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().mute = true;
    expectFailure(rig, radio::RadioError::ChipMute);
    EXPECT_EQ(timesSent(rig.bench.journal, radio_test::kSeenLoadInit), 0);
}

/// A chip that falls silent at GET_PART_INFO is fatal too.
// uses-cert: stamp GOLD 2CA1-96B9-DADE-8456
TEST(BootFailure, ChipFallsMuteAtPartInfo)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().muteFrom = radio_test::kSeenPartInfo;
    expectFailure(rig, radio::RadioError::ChipMute);
    EXPECT_EQ(timesSent(rig.bench.journal, radio_test::kSeenLoadInit), 0);
}

/// ERR_CMD on BOOT rejects the boot.
// uses-cert: stamp GOLD 1247-0186-0C1C-5C83
TEST(BootFailure, RefusedBoot)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenBoot;
    expectFailure(rig, radio::RadioError::CommandRejected);
}

/// The bootloader still running means the chip did not boot.
// uses-cert: stamp GOLD 1499-19A6-B2B7-CC28
TEST(BootFailure, BootloaderStillRunning)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().image = radio_test::kRunsBootloader;
    expectFailure(rig, radio::RadioError::NotBooted);
}

/// The application of the other band is refused.
// uses-cert: stamp GOLD 01F5-A718-5353-8485
TEST(BootFailure, ApplicationOfTheOtherBand)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().image = radio_test::kRunsDab;
    expectFailure(rig, radio::RadioError::WrongBand);
}

/// A boot that exceeds the total limit times out.
// uses-cert: stamp GOLD 70A2-1835-EB26-0DCF
TEST(BootFailure, WholeBootTooLong)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().writeMs = radio_test::kSlowTransferMs;
    expectFailure(rig, radio::RadioError::Timeout);
    EXPECT_EQ(timesSent(rig.bench.journal, radio_test::kSeenBoot), 0);
}

/// A reset line that cannot be driven is a GPIO error.
// uses-cert: stamp GOLD 461C-0749-52AE-A821
TEST(BootFailure, BrokenResetLine)
{
    radio_test::LoaderRig rig;
    rig.wires.pin.breakPin();
    expectFailure(rig, radio::RadioError::Gpio);
}

/// Refusing GET_PART_INFO does not stop the boot.
// uses-cert: stamp GOLD D2DA-22A5-6CF9-9CE4
TEST(BootFailure, PartInfoIsNotFatal)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenPartInfo;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_FALSE(rig.loader.report().partInfo.has_value());
}

/// After a failure, a new boot resets the chip and works.
// uses-cert: stamp GOLD F6AF-28DF-6602-6346
TEST(BootFailure, CanRetry)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenBoot;
    ASSERT_FALSE(rig.loader.boot(radio::Band::Fm).has_value());
    rig.bench.chip.script().refused.reset();
    rig.bench.journal.clear();
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_EQ(rig.bench.journal.front(), kHeld);
    EXPECT_TRUE(rig.loader.state().isBooted(radio::Band::Fm));
}

/// Booting the running band again does nothing.
// uses-cert: stamp GOLD 4D6A-39EE-6FE3-F5EC
TEST(BootAgain, SameBandBootsOnce)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    rig.bench.journal.clear();
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_TRUE(rig.bench.journal.empty());
}

/// The other band needs a full reboot.
// uses-cert: stamp GOLD BDB0-80AA-EA85-6CF4
TEST(BootAgain, OtherBandReboots)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    rig.bench.journal.clear();
    rig.bench.chip.script().image = radio_test::kRunsDab;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Dab).has_value());
    EXPECT_EQ(rig.bench.journal.front(), kHeld);
    EXPECT_TRUE(rig.loader.state().isBooted(radio::Band::Dab));
}

/// A bad image for the other band leaves the running chip alone.
// uses-cert: stamp GOLD CA69-FFFF-9236-6435
TEST(BootAgain, BadImageKeepsTheRunningBand)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    rig.bench.journal.clear();
    rig.images.dab.corrupt();
    const auto result = rig.loader.boot(radio::Band::Dab);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ImageCorrupt);
    EXPECT_TRUE(rig.bench.journal.empty());
    EXPECT_TRUE(rig.loader.state().isBooted(radio::Band::Fm));
}

/// Shutting down holds the chip in reset and forgets the boot.
// uses-cert: stamp GOLD 7D47-DB9D-2CDD-A364
TEST(BootLoaderShutdown, HoldsTheChipAndTurnsOff)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    ASSERT_TRUE(rig.loader.shutdown().has_value());
    EXPECT_EQ(rig.bench.journal.back(), kHeld);
    EXPECT_EQ(rig.loader.state().phase(), radio::BootPhase::Off);
}

/// A broken RSTB line is reported; the state is Off all the same.
// uses-cert: stamp GOLD EA74-6DF7-2E8B-CE85
TEST(BootLoaderShutdown, ReportsABrokenResetLine)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    rig.wires.pin.breakPin();
    const auto result = rig.loader.shutdown();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Gpio);
    EXPECT_EQ(rig.loader.state().phase(), radio::BootPhase::Off);
}
