// uses-cert: stamp-file GOLD D145-962B-A2E3-56E7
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
#include "fake_format_window.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "service_layers.hpp"
#include "storage/external_flash_identity.hpp"
#include "storage/fs_service.hpp"
#include "storage/fs_task_constants.hpp"
#include "storage/fs_worker.hpp"
#include "storage_shell/storage_shell_constants.hpp"
#include "svc_shell/services_shell_constants.hpp"
#include "u3_watch_fakes.hpp"

namespace {

using diag::Outcome;
using diag_test::expectReading;
using u3_watch_test::at;
using u3_watch_test::badLook;
using u3_watch_test::FakeIdentity;
using u3_watch_test::goodLook;

/// What the filesystem service works on.
// uses-cert: stamp GOLD 5293-7AC7-CEC3-3F38
struct FakeStorage {
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::FakeFormatWindow window;
    storage_test::FakeFsJobQueue jobs;
};

/// The watch over a service whose volume is a fake.
// uses-cert: stamp GOLD 0D67-0B4C-B6A1-9450
struct Rig {
    // uses-cert: stamp GOLD 441C-D141-20ED-3558
    Rig()
    {
        fakes.volume.usageResult = storage::FsUsage::make(
            diag_test::kVolumeTotal, diag_test::kVolumeUsed).value();
    }

    /// Boots with the look and runs the first step of the service.
    // uses-cert: stamp GOLD A3A5-A299-BB7E-4C8E
    void boot(const storage::U3Look& look)
    {
        service.start(look.probe);
        watch.booted(look, at(diag_test::kFirstReadAt));
        static_cast<void>(service.step());
    }

    /// Boots a blank part: the first step hands its format over.
    // uses-cert: stamp GOLD BC21-6339-62C5-6429
    void bootBlank(const storage::U3Look& look)
    {
        makeBlank();
        boot(look);
    }

    /// Makes the mount forget its volume and records the probe again over
    /// a blank one. No path of the service leads from a mounted volume to a
    /// format: this reaches it, to hold the latch in that state too.
    // uses-cert: stamp GOLD 50D0-43F9-9A73-1C72
    void bootAgainBlank(const storage::U3Look& look)
    {
        std::destroy_at(&layers.mount);
        std::construct_at(&layers.mount, fakes.volume);
        makeBlank();
        service.start(look.probe);
        static_cast<void>(service.step());
    }

    /// The volume does not mount and holds nothing.
    // uses-cert: stamp GOLD 4B69-2109-F2BB-146B
    void makeBlank()
    {
        fakes.volume.mountResult =
            std::unexpected{platform::PlatformError::Driver};
        fakes.volume.look.result = storage::FsContent::Blank;
    }

    /// Writes a file while the volume fails.
    // uses-cert: stamp GOLD 21B5-C280-2DE1-338E
    void failAWrite()
    {
        fakes.io.writeResult = std::unexpected{storage::FsFileError::Io};
        const std::array<std::uint8_t, 1> data{1};
        const auto name = storage::FileName::make("slide");
        EXPECT_FALSE(service.replace(*name, data));
        fakes.io.writeResult = {};
    }

    /// One round of the fs task.
    // uses-cert: stamp GOLD F02A-6C3F-E289-32D5
    void work()
    {
        storage::FsWorker{fakes.jobs, service}.tick(
            core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }

    FakeStorage fakes;
    storage_test::ServiceLayers layers{fakes.volume, fakes.io};
    storage::FsService service{
        {.mount = layers.mount, .files = layers.files,
         .volume = fakes.volume, .io = fakes.io,
         .guards = {.ota = fakes.ota, .window = fakes.window},
         .jobs = fakes.jobs, .access = layers.access}};
    diag::FlashU3Check flash;
    FakeIdentity identity;
    diag::U3Watch watch{flash, service, identity};
};

/// Expects the boot pass, taken at the given uptime.
// uses-cert: stamp GOLD A1E7-C521-FBD5-C1B6
void expectPassAt(const Rig& rig, std::uint32_t ms)
{
    expectReading(rig.flash, Outcome::Passed, "ok C84018");
    EXPECT_EQ(rig.flash.read().takenAtMs, ms);
}

// uses-cert: stamp GOLD EE59-25BE-8022-DDF8
TEST(U3Watch, DoesNothingBeforeTheBoot)
{
    Rig rig;
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD 386C-2479-8E34-58A6
TEST(U3Watch, GivesTheBootIdentityToTheCheck)
{
    Rig rig;
    rig.watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    expectPassAt(rig, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD 5E8F-8503-A1CB-A8D2
TEST(U3Watch, GivesTheDoSampleOfTheLookToTheCheck)
{
    Rig rig;
    storage::U3Look look = goodLook();
    look.outcome = std::unexpected{platform::PlatformError::Nack};
    look.identity = {.part = std::nullopt, .readId = diag_test::kHighId};
    look.idle =
        storage::DoSample{core::PinLevel::High, core::PinLevel::High};
    rig.watch.booted(look, at(diag_test::kFirstReadAt));
    expectReading(rig.flash, Outcome::Failed, "absent ff ff ff do=1/1");
}

// uses-cert: stamp GOLD 715E-A5DC-EF33-7D13
TEST(U3Watch, RepublishesThePassEveryMinuteWhileMounted)
{
    Rig rig;
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectPassAt(rig, diag_test::kFirstReadMs);
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD 4794-FE71-79CB-0807
TEST(U3Watch, DoesNotRefreshBeforeTheVolumeIsKnown)
{
    Rig rig;
    rig.watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD F881-1D77-FBA6-5EF6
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

// uses-cert: stamp GOLD DD64-046D-FAD1-9453
TEST(U3Watch, FailsAtOnceAfterAnIoFailure)
{
    Rig rig;
    rig.boot(goodLook());
    rig.failAWrite();
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_io");
}

// uses-cert: stamp GOLD 635B-699A-C2CF-1F37
TEST(U3Watch, FailsAMountedVolumeThatDoesNotTellItsRoom)
{
    Rig rig;
    rig.fakes.volume.usageResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.boot(goodLook());
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "volume_io");
}

// uses-cert: stamp GOLD 5FA2-A60A-1B5A-9A29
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

// uses-cert: stamp GOLD 8160-A4DF-C08E-CABE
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

// uses-cert: stamp GOLD C115-6F22-12C6-0260
TEST(U3Watch, KeepsTheBootFailureWithNoVolume)
{
    Rig rig;
    rig.boot(badLook());
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "spi_error");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD C0A0-E111-AF69-8CA9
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

// uses-cert: stamp GOLD 2CA3-0669-A364-0817
TEST(U3Watch, FailsWhenAnotherIdAnswersAfterTheAttach)
{
    Rig rig;
    rig.boot(goodLook());
    rig.identity.answer = diag_test::kW25q128jvId;
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "identity_changed");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD CD5D-4E78-DF08-132A
TEST(U3Watch, FailsWhenTheIdentityCannotBeRead)
{
    Rig rig;
    rig.boot(goodLook());
    rig.identity.answer = std::unexpected{platform::PlatformError::Driver};
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "read_failed read_errors=1");
}

// uses-cert: stamp GOLD 05D1-7FF0-6126-2AF9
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

// uses-cert: stamp GOLD B974-0581-66EB-B4B2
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
// uses-cert: stamp GOLD 1772-C7F8-2AF1-F4C0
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

// uses-cert: stamp GOLD 4ECE-FA0F-6F8F-E86F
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

// uses-cert: stamp GOLD 595E-7C17-CAC9-6077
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

// uses-cert: stamp GOLD 5DA7-B97B-702A-47A6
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
// uses-cert: stamp GOLD 043A-E91C-DA21-94CC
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

// uses-cert: stamp GOLD 7EA4-2F89-0F05-6D0D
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
// uses-cert: stamp GOLD 6EA9-B0F8-DA70-B10B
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

// uses-cert: stamp GOLD 3816-CE88-6438-16EE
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

// uses-cert: stamp GOLD 7F16-D0C0-7C28-8F4E
TEST(U3Watch, DoesNotReadAfterAFailedBootLook)
{
    Rig rig;
    rig.boot(badLook());
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.identity.count.reads, 0);
    expectReading(rig.flash, Outcome::Failed, "spi_error");
}

// uses-cert: stamp GOLD 3B53-3423-90E7-60F8
TEST(U3Watch, FollowsAVolumeGivenAfterTheBoot)
{
    Rig owner;
    owner.fakes.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    owner.boot(goodLook());
    diag::FlashU3Check flash;
    diag::U3Watch watch{flash, owner.identity};
    watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    watch.watchVolume(owner.service);
    watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(owner.identity.count.reads, 0);
    expectReading(flash, Outcome::Failed, "volume_unavailable");
}

/// One formatting block at its worst, with the period before the next look,
/// stays inside the age the registry gives the pass of U3.
static_assert(diag::kIdentityRefresh.value() +
                  storage_shell::kBlockEraseWorstMs +
                  storage_shell::kFormatYieldMs <
              diag::kIdentityMaxAgeMs);

/// A known part that is blank and waits for its format, held by the trial
/// of the image, is a sound chip: the boot pass stands and the watch renews
/// it with a new read of the ID. Otherwise the trial never confirms.
// uses-cert: stamp GOLD 3AFA-E93F-482E-D75E
TEST(U3Watch, PassesAKnownBlankPartThatWaitsForItsFormat)
{
    Rig rig;
    rig.fakes.window.hold = storage::FormatHold::ImageOnTrial;
    rig.bootBlank(goodLook());
    ASSERT_EQ(rig.service.snapshot().diag.reason,
              storage::FsReason::BlankWaiting);
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    expectPassAt(rig, diag_test::kFirstReadMs);
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectPassAt(rig, diag_test::kAtRefreshMs);
    EXPECT_EQ(rig.identity.count.reads, 1);
}

/// While it waits, another ID still fails the part.
// uses-cert: stamp GOLD 39E8-7505-5316-13B6
TEST(U3Watch, FailsABlankPartThatWaitsWhenAnotherIdAnswers)
{
    Rig rig;
    rig.fakes.window.hold = storage::FormatHold::ImageOnTrial;
    rig.bootBlank(goodLook());
    rig.identity.answer = diag_test::kW25q128jvId;
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "identity_changed");
}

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
