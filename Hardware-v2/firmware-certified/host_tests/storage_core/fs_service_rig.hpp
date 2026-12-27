// uses-cert: stamp-file GOLD C0D8-15F9-4F18-8037
/// @file
/// The filesystem service over fakes, shared by its host tests, with the
/// helpers of a part that does not mount or is blank.
#pragma once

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

namespace fs_service_test {

using platform::CommandSource;
using storage::FileName;
using storage::FsFileError;
using storage::FsRequestError;
using storage::FsState;
using storage::U3Probe;
using storage_test::Content;
using storage_test::FsOp;

/// A command from the source.
// uses-cert: stamp GOLD 2A89-30ED-C299-82EB
inline platform::ExplicitCommand commandFrom(CommandSource source)
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(), source);
}

/// A command a person gave.
inline const platform::ExplicitCommand kPerson =
    commandFrom(CommandSource::Ble);

/// The probe of the part of the BOM.
// uses-cert: stamp GOLD 08A1-5CF9-F519-4F54
inline U3Probe bomProbe()
{
    return U3Probe::read(
        storage::parseJedecId(storage_test::kGd25q128Answer));
}

/// The service over fakes.
// uses-cert: stamp GOLD 2BC3-2A58-85EA-BA1F
struct Rig {
    // uses-cert: stamp GOLD E405-4A41-32AB-8C45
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
    // uses-cert: stamp GOLD 6DDA-C9A9-09F6-E017
    void work()
    {
        storage::FsWorker{jobs, service}.tick(
            core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }

    /// One step of the services loop, then one round of the fs task.
    // uses-cert: stamp GOLD 9FA9-D22D-89C6-7964
    platform::PlatformStatus turn()
    {
        const auto stepped = service.step();
        work();
        return stepped;
    }
};

/// Starts a service whose volume does not mount.
// uses-cert: stamp GOLD 8C97-92D0-460C-E9C9
inline void startMissing(Rig& rig)
{
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.service.start(bomProbe());
    EXPECT_FALSE(rig.service.step());
    rig.volume.mountResult = {};
    rig.volume.calls.clear();
}

/// A rig whose U3 is blank: it mounts only once it has been formatted.
// uses-cert: stamp GOLD 5CD1-B9D6-E045-05C2
inline void startBlank(Rig& rig)
{
    rig.volume.look.result = storage::FsContent::Blank;
    rig.volume.mountResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.volume.duringFormat = [&rig] { rig.volume.mountResult = {}; };
    rig.service.start(bomProbe());
}

/// Expects the calls of one format of its own after a failed mount.
// uses-cert: stamp GOLD 6B22-85E6-8EBA-B403
inline void expectOwnFormat(const Rig& rig)
{
    const std::vector<storage_test::FsCall> wanted{
        {FsOp::Mount, storage::FsTarget::ExternalFlash},
        {FsOp::Format, storage::FsTarget::ExternalFlash},
        {FsOp::Mount, storage::FsTarget::ExternalFlash}};
    EXPECT_EQ(rig.volume.calls, wanted);
}

/// Expects the calls of a format that waited after the failed mount.
// uses-cert: stamp GOLD 1B07-178B-A1C1-43C3
inline void expectLateFormat(const Rig& rig)
{
    const std::vector<storage_test::FsCall> wanted{
        {FsOp::Format, storage::FsTarget::ExternalFlash},
        {FsOp::Mount, storage::FsTarget::ExternalFlash}};
    EXPECT_EQ(rig.volume.calls, wanted);
}

/// Expects a blank part that waits for its format, published as such and
/// not as a failed mount.
// uses-cert: stamp GOLD 09A9-D92D-C427-0DCE
inline void expectBlankWaiting(const Rig& rig)
{
    const auto now = rig.service.snapshot();
    EXPECT_EQ(now.state, FsState::Unavailable);
    EXPECT_EQ(now.diag.reason, storage::FsReason::BlankWaiting);
}

/// Expects a blank part held by the window to wait, published as missing,
/// without a call or a look, and to be formatted once the window opens.
// uses-cert: stamp GOLD 8074-AFF1-5FED-05F5
inline void expectHeldThenFormatted(Rig& rig, storage::FormatHold hold)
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
// uses-cert: stamp GOLD 69A8-88B5-08A6-6054
inline void expectBusyFormatting(Rig& rig)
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

}  // namespace fs_service_test
