// uses-cert: stamp-file GOLD 0667-79F5-BEA0-C85C
/// @file
/// Host tests of the verdict of U3 after the boot, over the real filesystem
/// service on a fake volume.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "diag_board/u3_watch.hpp"
#include "diag_board_test_constants.hpp"
#include "expect_reading.hpp"
#include "fake_file_io.hpp"
#include "fake_fs_volume.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "storage/fs_service.hpp"

namespace {

using diag::Outcome;
using diag_test::expectReading;
using storage::U3Probe;

/// An instant of the clock.
// uses-cert: stamp GOLD 57B4-2891-247D-A900
core::Instant<core::ms> at(core::Delay<core::ms> sinceBoot)
{
    return core::Instant<core::ms>{sinceBoot};
}

/// What the boot found on a good part.
// uses-cert: stamp GOLD EC22-E2FE-B34C-6FB9
storage::U3Look goodLook()
{
    return {.outcome = {},
            .identity = {.part = storage::FlashPart::Gd25q128,
                         .readId = diag_test::kGd25q128Id},
            .probe = U3Probe::read(diag_test::kGd25q128Id)};
}

/// What the boot found when no ID came.
// uses-cert: stamp GOLD 61EE-810C-3095-0E79
storage::U3Look badLook()
{
    return {.outcome = std::unexpected{platform::PlatformError::Driver},
            .identity = {},
            .probe = U3Probe::failed()};
}

/// What the filesystem service works on.
// uses-cert: stamp GOLD B501-FA53-528C-E227
struct FakeStorage {
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
};

/// The watch over a service whose volume is a fake.
// uses-cert: stamp GOLD E29E-8F53-A160-9E47
struct Rig {
    // uses-cert: stamp GOLD 786D-534E-997F-C2F5
    Rig()
    {
        fakes.volume.usageResult = storage::FsUsage::make(
            diag_test::kVolumeTotal, diag_test::kVolumeUsed).value();
    }

    /// Boots with the look and runs the first step of the service.
    // uses-cert: stamp GOLD 5C22-1CF5-DE6D-2F81
    void boot(const storage::U3Look& look)
    {
        service.start(look.probe);
        watch.booted(look, at(diag_test::kFirstReadAt));
        static_cast<void>(service.step());
    }

    /// Writes a file while the volume fails.
    // uses-cert: stamp GOLD 2A12-DB32-C89C-7A2F
    void failAWrite()
    {
        fakes.io.writeResult = std::unexpected{storage::FsFileError::Io};
        const std::array<std::uint8_t, 1> data{1};
        const auto name = storage::FileName::make("slide");
        EXPECT_FALSE(service.replace(*name, data));
        fakes.io.writeResult = {};
    }

    FakeStorage fakes;
    storage::FsMount mount{fakes.volume};
    storage::FileStore files{fakes.io, fakes.volume};
    storage::FsService service{{.mount = mount, .files = files,
                                .volume = fakes.volume,
                                .io = fakes.io, .ota = fakes.ota}};
    diag::FlashU3Check flash;
    diag::U3Watch watch{flash, service};
};

/// Expects the boot pass, taken at the given uptime.
// uses-cert: stamp GOLD AC3A-52E3-351F-9E49
void expectPassAt(const Rig& rig, std::uint32_t ms)
{
    expectReading(rig.flash, Outcome::Passed, "ok C84018");
    EXPECT_EQ(rig.flash.read().takenAtMs, ms);
}

// uses-cert: stamp GOLD DA54-11CE-12A2-C2AE
TEST(U3Watch, DoesNothingBeforeTheBoot)
{
    Rig rig;
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD AFFE-931D-0A9C-9FB1
TEST(U3Watch, GivesTheBootIdentityToTheCheck)
{
    Rig rig;
    rig.watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    expectPassAt(rig, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD 65B3-03B6-173D-3020
TEST(U3Watch, RepublishesThePassEveryMinuteWhileMounted)
{
    Rig rig;
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectPassAt(rig, diag_test::kFirstReadMs);
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD FEA8-8F91-16F6-3BCB
TEST(U3Watch, DoesNotRefreshBeforeTheVolumeIsKnown)
{
    Rig rig;
    rig.watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD 3877-A803-F330-925A
TEST(U3Watch, FailsWhenTheVolumeDoesNotMount)
{
    Rig rig;
    rig.fakes.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_unavailable");
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_unavailable");
}

// uses-cert: stamp GOLD B4AF-184C-AB91-BBBB
TEST(U3Watch, FailsAtOnceAfterAnIoFailure)
{
    Rig rig;
    rig.boot(goodLook());
    rig.failAWrite();
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_io");
}

// uses-cert: stamp GOLD CBA7-DF66-AEF8-42E8
TEST(U3Watch, FailsAMountedVolumeThatDoesNotTellItsRoom)
{
    Rig rig;
    rig.fakes.volume.usageResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_io");
}

// uses-cert: stamp GOLD 4C86-9591-E4FC-6DD4
TEST(U3Watch, PassesAgainOnceACommandedFormatMounts)
{
    Rig rig;
    rig.fakes.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    rig.fakes.volume.mountResult = {};
    EXPECT_TRUE(rig.service.requestFormat(
        platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Ble)));
    EXPECT_TRUE(rig.service.step());
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD FAA1-C00C-2BBA-EDC6
TEST(U3Watch, KeepsTheBootFailureWithAHealthyVolume)
{
    Rig rig;
    auto look = goodLook();
    look.outcome = std::unexpected{platform::PlatformError::BadArgument};
    rig.boot(look);
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "unidentified");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD F9A7-A3A5-9A17-67FF
TEST(U3Watch, KeepsTheBootFailureWithNoVolume)
{
    Rig rig;
    rig.boot(badLook());
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "spi_error");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kFirstReadMs);
}

}  // namespace
