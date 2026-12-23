// uses-cert: stamp-file GOLD BD27-0694-26D2-5631
/// @file
/// Host tests of the verdict of U3 after the boot, over the real filesystem
/// service on a fake volume.

#include <array>
#include <cstdint>
#include <memory>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "command_key_for_tests.hpp"
#include "diag/diag_registry.hpp"
#include "diag_board/diag_board_constants.hpp"
#include "diag_board/u3_watch.hpp"
#include "diag_fakes.hpp"
#include "diag_board_test_constants.hpp"
#include "expect_reading.hpp"
#include "fake_file_io.hpp"
#include "fake_fs_job_queue.hpp"
#include "fake_fs_volume.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "storage/external_flash_identity.hpp"
#include "storage/fs_service.hpp"
#include "storage/fs_task_constants.hpp"
#include "storage/fs_worker.hpp"
#include "storage_shell/storage_shell_constants.hpp"
#include "svc_shell/services_shell_constants.hpp"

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

/// The chip as its owner answers it.
// uses-cert: stamp GOLD D532-E1D8-0FBE-7412
class FakeIdentity final : public storage::IExternalFlashIdentity {
public:
    // uses-cert: stamp GOLD 9EEA-DC76-F0B7-E355
    [[nodiscard]] platform::PlatformResult<storage::JedecId> readId() override
    {
        count.noteRead();
        return answer;
    }

    platform::PlatformResult<storage::JedecId> answer{diag_test::kGd25q128Id};
    diag_test::ReadCount count;
};

/// What the filesystem service works on.
// uses-cert: stamp GOLD 4B74-015D-6603-E560
struct FakeStorage {
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::FakeFsJobQueue jobs;
};

/// The watch over a service whose volume is a fake.
// uses-cert: stamp GOLD 6C5F-AAB4-3BD9-9333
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

    /// Boots a blank part: the first step hands its format over.
    // uses-cert: stamp GOLD E6E0-D20F-AC06-17BD
    void bootBlank(const storage::U3Look& look)
    {
        makeBlank();
        boot(look);
    }

    /// Makes the mount forget its volume and records the probe again over
    /// a blank one. No path of the service leads from a mounted volume to a
    /// format: this reaches it, to hold the latch in that state too.
    // uses-cert: stamp GOLD 1274-84FA-2AE2-7A55
    void bootAgainBlank(const storage::U3Look& look)
    {
        std::destroy_at(&mount);
        std::construct_at(&mount, fakes.volume);
        makeBlank();
        service.start(look.probe);
        static_cast<void>(service.step());
    }

    /// The volume does not mount and holds nothing.
    // uses-cert: stamp GOLD 24B3-869C-8075-16DD
    void makeBlank()
    {
        fakes.volume.mountResult =
            std::unexpected{platform::PlatformError::Driver};
        fakes.volume.look.result = storage::FsContent::Blank;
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

    /// One round of the fs task.
    // uses-cert: stamp GOLD 16EB-08D2-4A0E-12AB
    void work()
    {
        storage::FsWorker{fakes.jobs, service}.tick(
            core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }

    FakeStorage fakes;
    storage::FsMount mount{fakes.volume};
    storage::FileStore files{fakes.io, fakes.volume};
    storage::FsService service{{.mount = mount, .files = files,
                                .volume = fakes.volume,
                                .io = fakes.io, .ota = fakes.ota,
                                .jobs = fakes.jobs}};
    diag::FlashU3Check flash;
    FakeIdentity identity;
    diag::U3Watch watch{flash, service, identity};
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

// uses-cert: stamp GOLD 19ED-57B6-5992-DD0F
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
    rig.work();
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

// uses-cert: stamp GOLD 9978-F7CE-5D44-20A1
TEST(U3Watch, ReadsTheIdentityAgainBeforeItRenewsThePass)
{
    Rig rig;
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    EXPECT_EQ(rig.identity.count.reads, 0);
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.identity.count.reads, 1);
    expectPassAt(rig, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD B73F-B04F-0D2D-D948
TEST(U3Watch, FailsWhenAnotherIdAnswersAfterTheAttach)
{
    Rig rig;
    rig.boot(goodLook());
    rig.identity.answer = diag_test::kW25q128jvId;
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "identity_changed");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD D551-A71D-0C81-5634
TEST(U3Watch, FailsWhenTheIdentityCannotBeRead)
{
    Rig rig;
    rig.boot(goodLook());
    rig.identity.answer = std::unexpected{platform::PlatformError::Driver};
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "read_failed read_errors=1");
}

// uses-cert: stamp GOLD C655-26D5-64E3-574A
TEST(U3Watch, ReadsAgainAPeriodAfterAFailedRead)
{
    Rig rig;
    rig.boot(goodLook());
    rig.identity.answer = std::unexpected{platform::PlatformError::Driver};
    rig.watch.tick(at(diag_test::kAtRefresh));
    rig.identity.answer = diag_test::kGd25q128Id;
    rig.watch.tick(at(diag_test::kBeforeThird));
    expectReading(rig.flash, Outcome::Failed, "read_failed read_errors=1");
    rig.watch.tick(at(diag_test::kAtThird));
    expectReading(rig.flash, Outcome::Passed, "ok C84018 read_errors=1");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kAtThirdMs);
}

// uses-cert: stamp GOLD E45A-03F8-E987-E598
TEST(U3Watch, CountsEveryFailedRead)
{
    Rig rig;
    rig.boot(goodLook());
    rig.identity.answer = std::unexpected{platform::PlatformError::Driver};
    rig.watch.tick(at(diag_test::kAtRefresh));
    rig.watch.tick(at(diag_test::kAtThird));
    expectReading(rig.flash, Outcome::Failed, "read_failed read_errors=2");
    rig.identity.answer = diag_test::kGd25q128Id;
    rig.watch.tick(at(diag_test::kAtFourth));
    expectReading(rig.flash, Outcome::Passed, "ok C84018 read_errors=2");
}

/// A part that answered another ID once is not trusted again in this boot,
/// so the image cannot confirm in it.
// uses-cert: stamp GOLD A81D-8881-CF51-C48F
TEST(U3Watch, StaysFailedAfterAChangedIdentity)
{
    Rig rig;
    rig.boot(goodLook());
    rig.identity.answer = diag_test::kW25q128jvId;
    rig.watch.tick(at(diag_test::kAtRefresh));
    rig.identity.answer = diag_test::kGd25q128Id;
    rig.watch.tick(at(diag_test::kAtThird));
    rig.watch.tick(at(diag_test::kAtFourth));
    expectReading(rig.flash, Outcome::Failed, "identity_changed");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD 7744-5117-8E83-1A8D
TEST(U3Watch, LeavesTheAgeWhileTheDriverIsBusy)
{
    Rig rig;
    rig.boot(goodLook());
    rig.identity.answer = std::unexpected{platform::PlatformError::Busy};
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kFirstReadMs);
    rig.identity.answer = diag_test::kGd25q128Id;
    rig.watch.tick(at(diag_test::kBeforeThird));
    expectPassAt(rig, diag_test::kBeforeThirdMs);
}

// uses-cert: stamp GOLD 258C-4074-48C5-C12E
TEST(U3Watch, LetsThePassGoStaleWhenBusyLastsTooLong)
{
    Rig rig;
    diag_test::FakeClock clock;
    diag::DiagRegistry registry{clock, diag_test::allExpected()};
    ASSERT_TRUE(registry.add(diag::PeripheralCheck::FlashU3, rig.flash));
    rig.boot(goodLook());
    rig.identity.answer = std::unexpected{platform::PlatformError::Busy};
    clock.uptime = diag_test::kFirstReadMs + diag::kIdentityMaxAgeMs + 1;
    rig.watch.tick(at(core::Delay<core::ms>{clock.uptime}));
    const auto seen = registry.reading(diag::PeripheralCheck::FlashU3);
    EXPECT_EQ(seen.outcome, Outcome::NotRun);
    expectPassAt(rig, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD E379-7127-9F98-FD77
TEST(U3Watch, DoesNotReadWhileAFormatRuns)
{
    Rig rig;
    rig.fakes.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    rig.fakes.volume.duringFormat = [&rig] {
        rig.watch.tick(at(diag_test::kAtThird));
        rig.fakes.volume.mountResult = {};
    };
    EXPECT_TRUE(rig.service.requestFormat(
        platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Ble)));
    EXPECT_TRUE(rig.service.step());
    rig.work();
    EXPECT_EQ(rig.identity.count.reads, 0);
    expectReading(rig.flash, Outcome::NotRun, "formatting");
}

/// The boot pass must not stand, nor be renewed, while the blank part is
/// formatted; the first good read after the format passes again.
// uses-cert: stamp GOLD 9ECE-63B3-3530-FC36
TEST(U3Watch, SaysFormattingUntilTheFirstReadAfterTheFormat)
{
    Rig rig;
    rig.bootBlank(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectReading(rig.flash, Outcome::NotRun, "formatting");
    rig.watch.tick(at(diag_test::kAtThird));
    expectReading(rig.flash, Outcome::NotRun, "formatting");
    EXPECT_EQ(rig.identity.count.reads, 0);
    rig.fakes.volume.mountResult = {};
    rig.work();
    rig.watch.tick(at(diag_test::kAtFourth));
    expectPassAt(rig, diag_test::kAtFourthMs);
    EXPECT_EQ(rig.identity.count.reads, 1);
}

// uses-cert: stamp GOLD 6337-6F5E-A892-F933
TEST(U3Watch, KeepsTheBootFailureWhileFormatting)
{
    Rig rig;
    auto look = goodLook();
    look.outcome = std::unexpected{platform::PlatformError::BadArgument};
    rig.bootBlank(look);
    ASSERT_EQ(rig.service.snapshot().state, storage::FsState::Formatting);
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "unidentified");
}

/// Another ID is seen only on a mounted volume; see bootAgainBlank().
// uses-cert: stamp GOLD 542F-5B42-EEC7-CD30
TEST(U3Watch, KeepsAChangedIdentityWhileFormatting)
{
    Rig rig;
    rig.boot(goodLook());
    rig.identity.answer = diag_test::kW25q128jvId;
    rig.watch.tick(at(diag_test::kAtRefresh));
    rig.bootAgainBlank(goodLook());
    ASSERT_EQ(rig.service.snapshot().state, storage::FsState::Formatting);
    rig.watch.tick(at(diag_test::kAtThird));
    expectReading(rig.flash, Outcome::Failed, "identity_changed");
}

// uses-cert: stamp GOLD 0EE2-A2B9-6944-2687
TEST(U3Watch, DoesNotReadWithoutAVolume)
{
    Rig rig;
    rig.fakes.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.identity.count.reads, 0);
    expectReading(rig.flash, Outcome::Failed, "volume_unavailable");
}

// uses-cert: stamp GOLD 31B1-1227-E21F-DE41
TEST(U3Watch, DoesNotReadAfterAFailedBootLook)
{
    Rig rig;
    rig.boot(badLook());
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.identity.count.reads, 0);
    expectReading(rig.flash, Outcome::Failed, "spi_error");
}

/// One formatting block at its worst, with the period before the next look,
/// stays inside the age the registry gives the pass of U3.
static_assert(diag::kIdentityRefresh.value() +
                  storage_shell::kBlockEraseWorstMs +
                  storage_shell::kFormatYieldMs <
              diag::kIdentityMaxAgeMs);

/// A read of the ID that waits for a sector erase, plus one period of the
/// services loop, stays inside half of the silence the heartbeat monitor
/// allows the Services task.
static_assert(storage_shell::kSectorEraseWorstMs +
                  svc_shell::kServicesPeriod.value() <
              boot::kHeartbeatTimeout.value() / 2);

/// The same for the fs task: one formatting block at its worst, the pause
/// after it, the wait on the queue and the pause between two rounds.
static_assert(storage_shell::kBlockEraseWorstMs +
                  storage_shell::kFormatYieldMs +
                  storage::kFsQueueWait.value() +
                  storage::kFsRoundPause.value() <
              boot::kHeartbeatTimeout.value() / 2);

}  // namespace
