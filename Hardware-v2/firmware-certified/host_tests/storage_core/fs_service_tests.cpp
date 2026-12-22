// uses-cert: stamp-file GOLD 140A-C2D7-9C14-0BC8
/// @file
/// Host tests of the filesystem service: what runs on a step, what a
/// format request gets and how files behave meanwhile, also between tasks.

#include <atomic>
#include <thread>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_file_io.hpp"
#include "fake_fs_volume.hpp"
#include "fake_ota_state.hpp"
#include "file_store_test_constants.hpp"
#include "storage/fs_service.hpp"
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

/// The service over fakes.
// uses-cert: stamp GOLD E3F5-AA48-9BDB-8F8F
struct Rig {
    // uses-cert: stamp GOLD B8B4-8E6D-5E2B-BB5F
    Rig()
    {
        volume.usageResult = storage::FsUsage::make(
            storage_test::kVolumeTotal, storage_test::kVolumeUsed).value();
    }

    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage::FsMount mount{volume};
    storage::FileStore files{io, volume};
    storage::FsService service{{.mount = mount, .files = files,
                                .volume = volume, .io = io, .ota = ota}};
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

// uses-cert: stamp GOLD 7227-1C0E-04EF-9CCD
TEST(FsService, APersonsRequestFormatsOnTheNextStep)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    EXPECT_TRUE(rig.volume.calls.empty());
    EXPECT_TRUE(rig.service.step());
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

// uses-cert: stamp GOLD 6CCD-322D-6E05-40A0
TEST(FsService, AnOtaRefusesTheRequestAndHoldsAnAcceptedOne)
{
    Rig rig;
    startMissing(rig);
    EXPECT_TRUE(rig.service.requestFormat(kPerson));
    rig.ota.running = true;
    EXPECT_EQ(rig.service.requestFormat(kPerson).error(),
              FsRequestError::OtaInProgress);
    EXPECT_TRUE(rig.service.step());
    EXPECT_TRUE(rig.volume.calls.empty());
    rig.ota.running = false;
    EXPECT_TRUE(rig.service.step());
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

/// A volume that lets the test look at the service while it formats.
// uses-cert: stamp GOLD F16B-5781-5C48-7B0E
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
    EXPECT_TRUE(rig.service.step());
}

// uses-cert: stamp GOLD 62C7-E2E1-650C-E7A8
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
        (void)rig.service.step();
    }
    stop = true;
    client.join();
}

}  // namespace
