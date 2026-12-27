// uses-cert: stamp-file GOLD E53A-08AD-81B6-617B
/// @file
/// Host tests of the filesystem service: what runs on a step, what a
/// format request gets and how files behave meanwhile, also between tasks.

#include <atomic>
#include <thread>

#include <gtest/gtest.h>

#include "fs_service_rig.hpp"

namespace {

using namespace fs_service_test;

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

/// Without the fs task nothing mounts: the state says so for the rest of
/// the boot, also after a step that publishes again.
// uses-cert: stamp GOLD AE2B-362D-8819-CDA0
TEST(FsService, ATaskThatDidNotStartStaysFailed)
{
    Rig rig;
    rig.service.start(bomProbe());
    rig.layers.access.markTaskFailed();
    EXPECT_EQ(rig.service.snapshot().state, FsState::TaskFailed);
    EXPECT_TRUE(rig.service.step());
    EXPECT_EQ(rig.service.snapshot().state, FsState::TaskFailed);
}

/// The error of a failed format stays for the rest of the boot.
// uses-cert: stamp GOLD CC4C-507B-52C8-162B
TEST(FsService, AFailedFormatKeepsItsError)
{
    Rig rig;
    startMissing(rig);
    EXPECT_FALSE(rig.service.snapshot().formatError.has_value());
    rig.volume.formatResult =
        std::unexpected{platform::PlatformError::OtaInProgress};
    ASSERT_TRUE(rig.service.requestFormat(kPerson));
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().formatError,
              platform::PlatformError::OtaInProgress);
    EXPECT_TRUE(rig.turn());
    EXPECT_EQ(rig.service.snapshot().formatError,
              platform::PlatformError::OtaInProgress);
}

}  // namespace
