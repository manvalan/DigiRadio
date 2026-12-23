// uses-cert: stamp-file GOLD FE23-499B-8A9F-D73D
/// @file
/// Host tests of the filesystem service: what runs on a step, what a
/// format request gets and how files behave meanwhile, also between tasks.

#include <atomic>
#include <thread>

#include <gtest/gtest.h>

#include "stepped_clock.hpp"
#include "command_key_for_tests.hpp"
#include "fake_file_io.hpp"
#include "fake_fs_job_queue.hpp"
#include "fake_fs_volume.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "fs_timing_test_constants.hpp"
#include "storage/fs_service.hpp"
#include "storage/fs_worker.hpp"
#include "storage_test_constants.hpp"

namespace {

using platform::CommandSource;
using storage::FileName;
using storage::FsFileError;
using storage::FsRequestError;
using storage::FsState;
using storage::U3Probe;
using storage_test::Content;
using storage_test::FsOp;

// uses-cert: stamp GOLD B4B6-2FE9-BA9F-177B
platform::ExplicitCommand commandFrom(CommandSource source)
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(), source);
}

const platform::ExplicitCommand kPerson = commandFrom(CommandSource::Ble);

// uses-cert: stamp GOLD C5FE-DA09-AD09-CCAD
U3Probe bomProbe()
{
    return U3Probe::read(
        storage::parseJedecId(storage_test::kGd25q128Answer));
}

/// The fakes under the service.
// uses-cert: stamp GOLD 8291-C326-A0C8-983C
struct Fakes {
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::Timing timing;
    storage_test::FakeFsJobQueue jobs;
};

/// The service over fakes.
// uses-cert: stamp GOLD D9CB-3757-70C4-1A32
struct Rig : Fakes {
    // uses-cert: stamp GOLD B8B4-8E6D-5E2B-BB5F
    Rig()
    {
        volume.usageResult = storage::FsUsage::make(
            storage_test::kVolumeTotal, storage_test::kVolumeUsed).value();
    }

    storage::FsMount mount{volume};
    storage::FileStore files{io, volume};
    storage::FsService service{{.mount = mount, .files = files,
                                .volume = volume, .io = io, .ota = ota,
                                .jobs = jobs,
                                .timing = timing.recorder}};

    /// One round of the fs task.
    // uses-cert: stamp GOLD 559C-0CC0-BA71-4706
    void work()
    {
        storage::FsWorker{jobs, service}.tick(
            core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }

    /// One step of the services loop, then one round of the fs task.
    // uses-cert: stamp GOLD 8527-B3C9-95A5-37BA
    platform::PlatformStatus turn()
    {
        const auto stepped = service.step();
        work();
        return stepped;
    }
};

/// Starts a service whose volume does not mount.
// uses-cert: stamp GOLD E389-E675-5BDC-63D3
void startMissing(Rig& rig)
{
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.service.start(bomProbe());
    EXPECT_FALSE(rig.service.step());
    rig.volume.mountResult = {};
    rig.volume.calls.clear();
}

// uses-cert: stamp GOLD D8FE-5DEE-7964-D84B
TEST(FsService, StartTouchesNoVolume)
{
    Rig rig;
    rig.service.start(bomProbe());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Starting);
}

// uses-cert: stamp GOLD FA00-2B82-0CC4-B8F9
TEST(FsService, TheFirstStepMountsAndRemovesLeftovers)
{
    Rig rig;
    rig.service.start(bomProbe());
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.volume.calls.size(), 1U);
    EXPECT_EQ(rig.io.cleanups, 1);
    const auto now = rig.service.snapshot();
    EXPECT_EQ(now.state, FsState::Mounted);
    ASSERT_TRUE(now.usage.has_value());
    EXPECT_EQ(now.usage->total(), storage_test::kVolumeTotal);
}

// uses-cert: stamp GOLD F67A-B641-8881-88D5
TEST(FsService, AFailedMountStaysMissingAndIsNotFormatted)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Unavailable);
    EXPECT_EQ(rig.io.cleanups, 0);
}

// uses-cert: stamp GOLD 3DCC-3A7A-0D96-6BE4
TEST(FsService, NothingMountsDuringAnOta)
{
    Rig rig;
    rig.ota.running = true;
    rig.service.start(bomProbe());
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    rig.ota.running = false;
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

// uses-cert: stamp GOLD BCDC-930A-13A8-49E1
TEST(FsService, APersonsRequestFormatsOnTheNextStep)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_TRUE(rig.turn());
    ASSERT_EQ(rig.volume.calls.size(), 2U);
    EXPECT_EQ(rig.volume.calls.front().op, FsOp::Format);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

// uses-cert: stamp GOLD 5C66-8E82-AC69-2AA0
TEST(FsService, RefusesARequestThatIsNotAPersons)
{
    Rig rig;
    startMissing(rig);
    for (const auto source : {CommandSource::UserPreset,
                              CommandSource::Alarm}) {
        EXPECT_EQ(rig.service.requestFormat(commandFrom(source)).error(),
                  FsRequestError::NotAPerson);
    }
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
}

// uses-cert: stamp GOLD FB55-A4BA-D23F-776A
TEST(FsService, RefusesAFormatWithoutAKnownPart)
{
    Rig rig;
    rig.service.start(U3Probe::read(
        storage::parseJedecId(storage_test::kStrangerAnswer)));
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::NoTarget);
    EXPECT_FALSE(rig.service.step());
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::NoTarget);
    EXPECT_TRUE(rig.volume.calls.empty());
}

// uses-cert: stamp GOLD 56D3-B0D6-B419-2E60
TEST(FsService, RefusesAFormatOfAMountedVolume)
{
    Rig rig;
    rig.service.start(bomProbe());
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::VolumeMounted);
}

// uses-cert: stamp GOLD CBBF-00CD-3B87-A630
TEST(FsService, RefusesASecondRequest)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::AlreadyRunning);
}

// uses-cert: stamp GOLD 69C0-28B6-00CD-B770
TEST(FsService, AnOtaRefusesTheRequestAndHoldsAnAcceptedOne)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    rig.ota.running = true;
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::OtaInProgress);
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.volume.calls.empty());
    rig.ota.running = false;
    EXPECT_TRUE(rig.turn());
    EXPECT_FALSE(rig.volume.calls.empty());
}

// uses-cert: stamp GOLD E0C0-3CB0-5FE7-D9EF
TEST(FsService, ServesFilesOnlyWhileMounted)
{
    Rig rig;
    const auto name = FileName::make("a").value();
    const Content data(storage_test::kSmallFile, storage_test::kFill);
    Content out(storage_test::kSmallFile);
    rig.volume.usageResult =
        std::unexpected{platform::PlatformError::NotPowered};
    EXPECT_EQ(rig.service.replace(name, data).error(),
              FsFileError::NotMounted);
    Rig mounted;
    mounted.service.start(bomProbe());
    EXPECT_TRUE(mounted.service.step());
    EXPECT_TRUE(mounted.service.replace(name, data));
    EXPECT_TRUE(mounted.service.read(name, out));
    EXPECT_TRUE(mounted.service.remove(name));
}

/// A rig whose U3 is blank: it mounts only once it has been formatted.
// uses-cert: stamp GOLD 1801-1C90-6F2B-026C
void startBlank(Rig& rig)
{
    rig.volume.look.result = storage::FsContent::Blank;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.volume.duringFormat = [&rig] { rig.volume.mountResult = {}; };
    rig.service.start(bomProbe());
}

/// Expects the calls of one format of its own after a failed mount.
// uses-cert: stamp GOLD F86C-D42E-16A5-D3CB
void expectOwnFormat(const Rig& rig)
{
    const std::vector<storage_test::FsCall> wanted{
        {FsOp::Mount, storage::FsTarget::ExternalFlash},
        {FsOp::Format, storage::FsTarget::ExternalFlash},
        {FsOp::Mount, storage::FsTarget::ExternalFlash}};
    EXPECT_EQ(rig.volume.calls, wanted);
}

/// Expects every file call and request to be turned away at once.
// uses-cert: stamp GOLD 05F3-F0FA-FDB0-3AC1
void expectBusyFormatting(Rig& rig)
{
    const auto name = FileName::make("a").value();
    Content out(storage_test::kSmallFile);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Formatting);
    EXPECT_EQ(rig.service.replace(name, out).error(),
              FsFileError::NotMounted);
    EXPECT_EQ(rig.service.read(name, out).error(), FsFileError::NotMounted);
    EXPECT_EQ(rig.service.remove(name).error(), FsFileError::NotMounted);
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::AlreadyRunning);
}

// uses-cert: stamp GOLD FE95-EEA4-9A81-FD39
TEST(FsServiceBlank, TheFirstStepFormatsABlankPartOnceAndMounts)
{
    Rig rig;
    startBlank(rig);
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.turn());
    expectOwnFormat(rig);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
    EXPECT_EQ(rig.io.cleanups, 1);
}

// uses-cert: stamp GOLD ADD1-073A-902D-5B64
TEST(FsServiceBlank, APartWithContentIsNotFormatted)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    const auto now = rig.service.snapshot();
    EXPECT_EQ(now.state, FsState::Unavailable);
    EXPECT_EQ(now.diag.reason, storage::FsReason::MountFailed);
}

// uses-cert: stamp GOLD 1E54-6F97-573C-5BC0
TEST(FsServiceBlank, NothingIsAskedOfAnAbsentOrUnknownPart)
{
    for (const auto& answer : {storage_test::kHighAnswer,
                               storage_test::kStrangerAnswer}) {
        Rig rig;
        rig.volume.look.result = storage::FsContent::Blank;
        rig.service.start(U3Probe::read(storage::parseJedecId(answer)));
        EXPECT_FALSE(rig.service.step());
        EXPECT_TRUE(rig.service.step());
        EXPECT_TRUE(rig.volume.calls.empty());
        EXPECT_TRUE(rig.volume.look.seen.empty());
        EXPECT_EQ(rig.service.snapshot().state, FsState::Unavailable);
    }
}

// uses-cert: stamp GOLD 8FB2-5286-D80E-7595
TEST(FsServiceBlank, AnUpdateThatStartsMeanwhileMakesItWait)
{
    Rig rig;
    startBlank(rig);
    rig.volume.look.during = [&rig] { rig.ota.running = true; };
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.volume.calls.size(), 1U);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Starting);
    rig.ota.running = false;
    rig.volume.look.during = nullptr;
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.turn());
    expectOwnFormat(rig);
}

// uses-cert: stamp GOLD FD50-F2D9-37C9-2DA7
TEST(FsServiceBlank, SaysFormattingAndRefusesFilesMeanwhile)
{
    Rig rig;
    startBlank(rig);
    rig.volume.duringFormat = [&rig] {
        rig.volume.mountResult = {};
        expectBusyFormatting(rig);
    };
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

// uses-cert: stamp GOLD 3F06-47BA-B62B-1923
TEST(FsServiceBlank, AFailedFormatIsNotTriedAgainButAPersonMay)
{
    Rig rig;
    startBlank(rig);
    rig.volume.formatResult =
        std::unexpected{platform::PlatformError::Driver};
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Unavailable);
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.service.snapshot().diag.reason,
              storage::FsReason::FormatFailed);
    rig.volume.formatResult = {};
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

/// A volume that lets the test look at the service while it formats.
// uses-cert: stamp GOLD AD48-3C11-4F66-1CCE
TEST(FsService, SaysFormattingAndRefusesFilesMeanwhile)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    const auto name = FileName::make("a").value();
    rig.volume.duringFormat = [&] {
        EXPECT_EQ(rig.service.snapshot().state, FsState::Formatting);
        EXPECT_EQ(rig.service.remove(name).error(), FsFileError::NotMounted);
        EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
                  FsRequestError::AlreadyRunning);
    };
    EXPECT_TRUE(rig.turn());
}

// uses-cert: stamp GOLD 9E10-7B34-7EC8-D02C
TEST(FsService, StandsConcurrentTasks)
{
    Rig rig;
    startMissing(rig);
    std::atomic<bool> stop{false};
    std::thread client{[&] {
        const auto name = FileName::make("a").value();
        Content out(storage_test::kSmallFile);
        while (!stop) {
            (void)rig.service.requestFormat(kPerson);
            (void)rig.service.replace(name, out);
            (void)rig.service.read(name, out);
            (void)rig.service.snapshot();
        }
    }};
    while (rig.service.snapshot().state != FsState::Mounted) {
        (void)rig.turn();
    }
    stop = true;
    client.join();
}

// uses-cert: stamp GOLD 9BEB-EEFB-7BB3-16B3
TEST(FsService, AFailedWriteMarksTheVolumeForTheRestOfTheBoot)
{
    Rig rig;
    rig.service.start(bomProbe());
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.service.snapshot().io, storage::VolumeIo::Sound);
    const Content data{1, 2};
    const auto name = FileName::make("slide");
    rig.io.writeResult = std::unexpected{FsFileError::Io};
    EXPECT_FALSE(rig.service.replace(*name, data));
    EXPECT_EQ(rig.service.snapshot().io, storage::VolumeIo::Failed);
    rig.io.writeResult = {};
    EXPECT_TRUE(rig.service.replace(*name, data));
    EXPECT_EQ(rig.service.snapshot().io, storage::VolumeIo::Failed);
}

// uses-cert: stamp GOLD 7EF8-B098-953D-1B85
TEST(FsService, AMissingFileIsNotAFailureOfTheVolume)
{
    Rig rig;
    rig.service.start(bomProbe());
    EXPECT_TRUE(rig.service.step());
    const auto name = FileName::make("slide");
    Content out(1);
    EXPECT_FALSE(rig.service.read(*name, out));
    EXPECT_FALSE(rig.service.remove(*name));
    EXPECT_EQ(rig.service.snapshot().io, storage::VolumeIo::Sound);
}

// uses-cert: stamp GOLD 504B-1E4C-E598-0D11
TEST(FsServiceTimings, TheTailEndsOnceTheResultIsPublished)
{
    Rig rig;
    startMissing(rig);
    EXPECT_FALSE(rig.service.snapshot().timings.tail);
    ASSERT_TRUE(rig.service.requestFormat(kPerson));
    rig.volume.duringFormat = [&rig] {
        rig.timing.recorder.blockErased(rig.timing.recorder.mark());
        rig.timing.clock.at += storage_test::kMountMs;
    };
    rig.io.duringCleanup = [&rig] {
        rig.timing.clock.at += storage_test::kLeftoversMs;
    };
    ASSERT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().timings.tail,
              core::Delay<core::ms>{storage_test::kMountMs +
                                    storage_test::kLeftoversMs});
}

}  // namespace
