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
core::Instant<core::ms> at(core::Delay<core::ms> sinceBoot)
{
    return core::Instant<core::ms>{sinceBoot};
}

/// What the boot found on a good part.
storage::U3Look goodLook()
{
    return {.outcome = {},
            .identity = {.part = storage::FlashPart::Gd25q128,
                         .readId = diag_test::kGd25q128Id},
            .probe = U3Probe::read(diag_test::kGd25q128Id)};
}

/// What the boot found when no ID came.
storage::U3Look badLook()
{
    return {.outcome = std::unexpected{platform::PlatformError::Driver},
            .identity = {},
            .probe = U3Probe::failed()};
}

/// The watch over a service whose volume is a fake.
struct Rig {
    Rig()
    {
        volume.usageResult = storage::FsUsage::make(
            diag_test::kVolumeTotal, diag_test::kVolumeUsed).value();
    }

    /// Boots with the look and runs the first step of the service.
    void boot(const storage::U3Look& look)
    {
        service.start(look.probe);
        watch.booted(look, at(diag_test::kFirstReadAt));
        static_cast<void>(service.step());
    }

    /// Writes a file while the volume fails.
    void failAWrite()
    {
        io.writeResult = std::unexpected{storage::FsFileError::Io};
        const std::array<std::uint8_t, 1> data{1};
        const auto name = storage::FileName::make("slide");
        EXPECT_FALSE(service.replace(*name, data));
        io.writeResult = {};
    }

    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage::FsMount mount{volume};
    storage::FileStore files{io, volume};
    storage::FsService service{{.mount = mount, .files = files,
                                .volume = volume, .io = io, .ota = ota}};
    diag::FlashU3Check flash;
    diag::U3Watch watch{flash, service};
};

/// Expects the boot pass, taken at the given uptime.
void expectPassAt(const Rig& rig, std::uint32_t ms)
{
    expectReading(rig.flash, Outcome::Passed, "ok C84018");
    EXPECT_EQ(rig.flash.read().takenAtMs, ms);
}

TEST(U3Watch, DoesNothingBeforeTheBoot)
{
    Rig rig;
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::NotRun, "not_read");
}

TEST(U3Watch, GivesTheBootIdentityToTheCheck)
{
    Rig rig;
    rig.watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    expectPassAt(rig, diag_test::kFirstReadMs);
}

TEST(U3Watch, RepublishesThePassEveryMinuteWhileMounted)
{
    Rig rig;
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectPassAt(rig, diag_test::kFirstReadMs);
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kAtRefreshMs);
}

TEST(U3Watch, DoesNotRefreshBeforeTheVolumeIsKnown)
{
    Rig rig;
    rig.watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kFirstReadMs);
}

TEST(U3Watch, FailsWhenTheVolumeDoesNotMount)
{
    Rig rig;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_unavailable");
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_unavailable");
}

TEST(U3Watch, FailsAtOnceAfterAnIoFailure)
{
    Rig rig;
    rig.boot(goodLook());
    rig.failAWrite();
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_io");
}

TEST(U3Watch, FailsAMountedVolumeThatDoesNotTellItsRoom)
{
    Rig rig;
    rig.volume.usageResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_io");
}

TEST(U3Watch, PassesAgainOnceACommandedFormatMounts)
{
    Rig rig;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    rig.volume.mountResult = {};
    EXPECT_TRUE(rig.service.requestFormat(
        platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Ble)));
    EXPECT_TRUE(rig.service.step());
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kAtRefreshMs);
}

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

TEST(U3Watch, KeepsTheBootFailureWithNoVolume)
{
    Rig rig;
    rig.boot(badLook());
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "spi_error");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kFirstReadMs);
}

}  // namespace
