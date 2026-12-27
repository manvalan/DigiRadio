// uses-cert: stamp-file GOLD 53F8-8BF4-2270-242E
/// @file
/// The watch of U3 over the real filesystem service on a fake volume, shared
/// by its host tests.
#pragma once

#include <cstdint>
#include <memory>

#include <gtest/gtest.h>

#include "diag/diag_registry.hpp"
#include "diag_board/u3_watch.hpp"
#include "diag_board_test_constants.hpp"
#include "expect_reading.hpp"
#include "fake_file_io.hpp"
#include "fake_fs_job_queue.hpp"
#include "fake_fs_volume.hpp"
#include "fake_format_window.hpp"
#include "fake_ota_state.hpp"
#include "service_layers.hpp"
#include "storage/fs_service.hpp"
#include "storage/fs_worker.hpp"
#include "u3_watch_fakes.hpp"

namespace u3_watch_test {

/// What the filesystem service works on.
// uses-cert: stamp GOLD 63AC-2BDA-CAF5-2933
struct FakeStorage {
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeOtaState ota;
    storage_test::FakeFormatWindow window;
    storage_test::FakeFsJobQueue jobs;
};

/// The watch over a service whose volume is a fake.
// uses-cert: stamp GOLD AC13-E3B5-837C-8B47
struct Rig {
    // uses-cert: stamp GOLD 9830-49B6-AA6D-01F5
    Rig()
    {
        fakes.volume.usageResult = storage::FsUsage::make(
            diag_test::kVolumeTotal, diag_test::kVolumeUsed).value();
    }

    /// Boots with the look and runs the first step of the service.
    // uses-cert: stamp GOLD DDEC-9A73-D9B1-7C8C
    void boot(const storage::U3Look& look)
    {
        service.start(look.probe);
        watch.booted(look, at(diag_test::kFirstReadAt));
        static_cast<void>(service.step());
    }

    /// Boots a blank part: the first step hands its format over.
    // uses-cert: stamp GOLD 97E3-57C9-44BF-280F
    void bootBlank(const storage::U3Look& look)
    {
        makeBlank();
        boot(look);
    }

    /// Makes the mount forget its volume and records the probe again over
    /// a blank one. No path of the service leads from a mounted volume to a
    /// format: this reaches it, to hold the latch in that state too.
    // uses-cert: stamp GOLD 1D0D-38E9-00C5-E217
    void bootAgainBlank(const storage::U3Look& look)
    {
        std::destroy_at(&layers.mount);
        std::construct_at(&layers.mount, fakes.volume);
        makeBlank();
        service.start(look.probe);
        static_cast<void>(service.step());
    }

    /// The volume does not mount and holds nothing.
    // uses-cert: stamp GOLD 4788-449B-39C2-F2EA
    void makeBlank()
    {
        fakes.volume.mountResult =
            std::unexpected{platform::PlatformError::Driver};
        fakes.volume.look.result = storage::FsContent::Blank;
    }

    /// Writes a file while the volume fails.
    // uses-cert: stamp GOLD D809-BACC-A01E-CC19
    void failAWrite()
    {
        fakes.io.writeResult = std::unexpected{storage::FsFileError::Io};
        const std::array<std::uint8_t, 1> data{1};
        const auto name = storage::FileName::make("slide");
        EXPECT_FALSE(service.replace(*name, data));
        fakes.io.writeResult = {};
    }

    /// One round of the fs task.
    // uses-cert: stamp GOLD 005B-2AF6-C504-C006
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
// uses-cert: stamp GOLD 87A3-A130-2ECE-92E7
inline void expectPassAt(const Rig& rig, std::uint32_t ms)
{
    diag_test::expectReading(rig.flash, diag::Outcome::Passed, "ok C84018");
    EXPECT_EQ(rig.flash.read().takenAtMs, ms);
}

}  // namespace u3_watch_test
