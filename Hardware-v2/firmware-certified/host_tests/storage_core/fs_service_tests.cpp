// uses-cert: stamp-file GOLD 9846-554D-5B12-CD4F
/// @file
/// Host tests of the filesystem service: what runs on a step, what a
/// format request gets and how files behave meanwhile, also between tasks.

#include <atomic>
#include <thread>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_file_io.hpp"
#include "fake_fs_job_queue.hpp"
#include "fake_fs_volume.hpp"
#include "fake_format_window.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "service_layers.hpp"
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

// uses-cert: stamp GOLD A26F-D568-84B7-9F01
platform::ExplicitCommand commandFrom(CommandSource source)
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(), source);
}

const platform::ExplicitCommand kPerson = commandFrom(CommandSource::Ble);

// uses-cert: stamp GOLD 55D4-DD1B-FDE6-38A5
U3Probe bomProbe()
{
    return U3Probe::read(
        storage::parseJedecId(storage_test::kGd25q128Answer));
}

/// The service over fakes.
// uses-cert: stamp GOLD 20C7-5F83-16E2-2936
struct Rig {
    // uses-cert: stamp GOLD BB42-8E4A-3AD0-5D79
    Rig()
    {
        volume.usageResult = storage::FsUsage::make(
            storage_test::kVolumeTotal, storage_test::kVolumeUsed).value();
    }

    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::FakeFormatWindow window;
    storage_test::FakeFsJobQueue jobs;
    storage_test::ServiceLayers layers{volume, io};
    storage::FsService service{
        {.mount = layers.mount, .files = layers.files,
         .volume = volume, .io = io,
         .guards = {.ota = ota, .window = window}, .jobs = jobs,
         .access = layers.access}};

    /// One round of the fs task.
    // uses-cert: stamp GOLD 5962-4A02-08F8-E3FC
    void work()
    {
        storage::FsWorker{jobs, service}.tick(
            core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }

    /// One step of the services loop, then one round of the fs task.
    // uses-cert: stamp GOLD C2C9-FD83-4D48-17D4
    platform::PlatformStatus turn()
    {
        const auto stepped = service.step();
        work();
        return stepped;
    }
};

/// Starts a service whose volume does not mount.
// uses-cert: stamp GOLD 114E-1BDB-36D0-41F8
void startMissing(Rig& rig)
{
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.service.start(bomProbe());
    EXPECT_FALSE(rig.service.step());
    rig.volume.mountResult = {};
    rig.volume.calls.clear();
}

// uses-cert: stamp GOLD F7A3-9752-7DB9-02D6
TEST(FsService, StartTouchesNoVolume)
{
    Rig rig;
    rig.service.start(bomProbe());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Starting);
}

// uses-cert: stamp GOLD E667-004C-0C7D-80EE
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

// uses-cert: stamp GOLD 1642-8AAC-5494-A2E4
TEST(FsService, AFailedMountStaysMissingAndIsNotFormatted)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Unavailable);
    EXPECT_EQ(rig.io.cleanups, 0);
}

// uses-cert: stamp GOLD 9198-14ED-9D93-58B3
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

// uses-cert: stamp GOLD 59A4-C5F6-CD03-D52D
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

// uses-cert: stamp GOLD 183B-4C5A-A8F4-F093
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

// uses-cert: stamp GOLD FF54-E264-953D-CD09
TEST(FsService, RefusesAFormatOnALowBatteryButNotOnTrial)
{
    Rig rig;
    startMissing(rig);
    rig.window.hold = storage::FormatHold::LowPower;
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::BatteryLow);
    rig.window.hold = storage::FormatHold::ImageOnTrial;
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
}

// uses-cert: stamp GOLD 50AC-8DF5-6EBF-BC87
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

// uses-cert: stamp GOLD 434E-DA54-B95B-44C0
TEST(FsService, RefusesAFormatOfAMountedVolume)
{
    Rig rig;
    rig.service.start(bomProbe());
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::VolumeMounted);
}

// uses-cert: stamp GOLD C3E3-1434-9CFD-145C
TEST(FsService, RefusesASecondRequest)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::AlreadyRunning);
}

// uses-cert: stamp GOLD 21DC-9454-31DC-A2DA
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

// uses-cert: stamp GOLD EDE8-6257-67D1-BFB7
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
// uses-cert: stamp GOLD EB6F-A2ED-3F7F-5E91
void startBlank(Rig& rig)
{
    rig.volume.look.result = storage::FsContent::Blank;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.volume.duringFormat = [&rig] { rig.volume.mountResult = {}; };
    rig.service.start(bomProbe());
}

/// Expects the calls of one format of its own after a failed mount.
// uses-cert: stamp GOLD F7D7-B2E7-A3B9-969C
void expectOwnFormat(const Rig& rig)
{
    const std::vector<storage_test::FsCall> wanted{
        {FsOp::Mount, storage::FsTarget::ExternalFlash},
        {FsOp::Format, storage::FsTarget::ExternalFlash},
        {FsOp::Mount, storage::FsTarget::ExternalFlash}};
    EXPECT_EQ(rig.volume.calls, wanted);
}

/// Expects the calls of a format that waited after the failed mount.
// uses-cert: stamp GOLD A3C6-F5DC-079B-85CB
void expectLateFormat(const Rig& rig)
{
    const std::vector<storage_test::FsCall> wanted{
        {FsOp::Format, storage::FsTarget::ExternalFlash},
        {FsOp::Mount, storage::FsTarget::ExternalFlash}};
    EXPECT_EQ(rig.volume.calls, wanted);
}

/// Expects a blank part that waits for its format, published as such and
/// not as a failed mount.
// uses-cert: stamp GOLD 4A2B-C254-C26C-672C
void expectBlankWaiting(const Rig& rig)
{
    const auto now = rig.service.snapshot();
    EXPECT_EQ(now.state, FsState::Unavailable);
    EXPECT_EQ(now.diag.reason, storage::FsReason::BlankWaiting);
}

/// Expects a blank part held by the window to wait, published as missing,
/// without a call or a look, and to be formatted once the window opens.
// uses-cert: stamp GOLD 8632-AB70-3FE0-D17A
void expectHeldThenFormatted(Rig& rig, storage::FormatHold hold)
{
    rig.window.hold = hold;
    startBlank(rig);
    EXPECT_TRUE(rig.turn());
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.volume.look.seen.size(), 1U);
    expectBlankWaiting(rig);
    rig.window.hold = storage::FormatHold::None;
    EXPECT_TRUE(rig.turn());
    expectLateFormat(rig);
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

/// Expects every file call and request to be turned away at once.
// uses-cert: stamp GOLD 5EDB-887D-C6BC-0776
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

// uses-cert: stamp GOLD 6CFB-4203-D71F-C571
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

// uses-cert: stamp GOLD FF7B-B696-1EEC-AAF4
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

// uses-cert: stamp GOLD 951D-ED07-4C27-8292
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

// uses-cert: stamp GOLD CDBC-0281-91B1-464A
TEST(FsServiceBlank, AnUpdateThatStartsMeanwhileMakesItWait)
{
    Rig rig;
    startBlank(rig);
    rig.volume.look.during = [&rig] { rig.ota.running = true; };
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.volume.calls.size(), 1U);
    expectBlankWaiting(rig);
    rig.ota.running = false;
    rig.volume.look.during = nullptr;
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.turn());
    expectLateFormat(rig);
}

// uses-cert: stamp GOLD AEB4-6FBF-557B-6D10
TEST(FsServiceBlank, ALowBatteryMakesItWait)
{
    Rig rig;
    expectHeldThenFormatted(rig, storage::FormatHold::LowPower);
}

// uses-cert: stamp GOLD 2569-EFF0-D8B2-BB3B
TEST(FsServiceBlank, AnImageOnTrialMakesItWait)
{
    Rig rig;
    expectHeldThenFormatted(rig, storage::FormatHold::ImageOnTrial);
}

// uses-cert: stamp GOLD ED06-A594-93A0-16DD
TEST(FsServiceBlank, APersonsFormatIsNotHeldAndTakesItsPlace)
{
    Rig rig;
    rig.window.hold = storage::FormatHold::ImageOnTrial;
    startBlank(rig);
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.turn());
    expectLateFormat(rig);
    rig.window.hold = storage::FormatHold::None;
    rig.volume.calls.clear();
    EXPECT_TRUE(rig.turn());
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

// uses-cert: stamp GOLD 642E-17D3-CE98-206F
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

// uses-cert: stamp GOLD 738A-2A6F-7DF6-C6B8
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
// uses-cert: stamp GOLD 4597-3380-3D25-0DBE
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

// uses-cert: stamp GOLD 49B3-960C-34CF-393B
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

// uses-cert: stamp GOLD A93B-37BD-7CC9-6AFC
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

// uses-cert: stamp GOLD 4CCE-4961-7DD3-5B69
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

}  // namespace
