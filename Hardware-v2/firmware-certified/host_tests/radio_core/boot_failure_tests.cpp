// uses-cert: stamp-file GOLD 3A6E-257C-E7D8-3FAF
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
// uses-cert: stamp GOLD 0B7E-575B-C599-C78F
std::ptrdiff_t timesSent(const radio_test::Journal& journal,
                         std::uint8_t opcode)
{
    return std::ranges::count(journal,
                              radio_test::Event{Step::Command, opcode});
}

/// Boots FM and expects this error, the chip held and the state Failed.
// uses-cert: stamp GOLD 0846-AB27-C6C7-6C96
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
// uses-cert: stamp GOLD ED13-7D0F-B95A-BA92
TEST(BootFailure, MuteChip)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().mute = true;
    expectFailure(rig, radio::RadioError::ChipMute);
    EXPECT_EQ(timesSent(rig.bench.journal, radio_test::kSeenLoadInit), 0);
}

/// A chip that falls silent at GET_PART_INFO is fatal too.
// uses-cert: stamp GOLD 3B16-844D-827F-E62A
TEST(BootFailure, ChipFallsMuteAtPartInfo)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().muteFrom = radio_test::kSeenPartInfo;
    expectFailure(rig, radio::RadioError::ChipMute);
    EXPECT_EQ(timesSent(rig.bench.journal, radio_test::kSeenLoadInit), 0);
}

/// ERR_CMD on BOOT rejects the boot.
// uses-cert: stamp GOLD 3914-F0E4-5F2F-031D
TEST(BootFailure, RefusedBoot)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenBoot;
    expectFailure(rig, radio::RadioError::CommandRejected);
}

/// The bootloader still running means the chip did not boot.
// uses-cert: stamp GOLD 8527-2D5B-F2F6-45E7
TEST(BootFailure, BootloaderStillRunning)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().image = radio_test::kRunsBootloader;
    expectFailure(rig, radio::RadioError::NotBooted);
}

/// The application of the other band is refused.
// uses-cert: stamp GOLD 980A-415D-3ABA-3F70
TEST(BootFailure, ApplicationOfTheOtherBand)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().image = radio_test::kRunsDab;
    expectFailure(rig, radio::RadioError::WrongBand);
}

/// A boot that exceeds the total limit times out.
// uses-cert: stamp GOLD F0EF-7627-6028-94F2
TEST(BootFailure, WholeBootTooLong)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().writeMs = radio_test::kSlowTransferMs;
    expectFailure(rig, radio::RadioError::Timeout);
    EXPECT_EQ(timesSent(rig.bench.journal, radio_test::kSeenBoot), 0);
}

/// A reset line that cannot be driven is a GPIO error.
// uses-cert: stamp GOLD A592-4548-7618-D37C
TEST(BootFailure, BrokenResetLine)
{
    radio_test::LoaderRig rig;
    rig.wires.pin.breakPin();
    expectFailure(rig, radio::RadioError::Gpio);
}

/// Refusing GET_PART_INFO does not stop the boot.
// uses-cert: stamp GOLD B8E0-0E8E-87D1-41E0
TEST(BootFailure, PartInfoIsNotFatal)
{
    radio_test::LoaderRig rig;
    rig.bench.chip.script().refused = radio_test::kSeenPartInfo;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_FALSE(rig.loader.report().partInfo.has_value());
}

/// After a failure, a new boot resets the chip and works.
// uses-cert: stamp GOLD 04CB-1CF1-F214-3EDE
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
// uses-cert: stamp GOLD E379-7E5F-70A8-2779
TEST(BootAgain, SameBandBootsOnce)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    rig.bench.journal.clear();
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    EXPECT_TRUE(rig.bench.journal.empty());
}

/// The other band needs a full reboot.
// uses-cert: stamp GOLD 1ED3-2F35-9AC4-00B9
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
// uses-cert: stamp GOLD 0215-51F3-7BBB-9E1A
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
// uses-cert: stamp GOLD 5B68-574A-DCBC-D4A7
TEST(BootLoaderShutdown, HoldsTheChipAndTurnsOff)
{
    radio_test::LoaderRig rig;
    ASSERT_TRUE(rig.loader.boot(radio::Band::Fm).has_value());
    ASSERT_TRUE(rig.loader.shutdown().has_value());
    EXPECT_EQ(rig.bench.journal.back(), kHeld);
    EXPECT_EQ(rig.loader.state().phase(), radio::BootPhase::Off);
}

/// A broken RSTB line is reported; the state is Off all the same.
// uses-cert: stamp GOLD 2418-E449-5E9E-9EB8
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
