// uses-cert: stamp-file GOLD 82D1-CBD6-73C3-3F8A
/// @file
/// The unattended format of a blank U3 while the installer of the recovery
/// image holds the flash: the real filesystem service over the real busy
/// flash and lock of the installer, composed as main/ composes them.

#include <gtest/gtest.h>

#include <algorithm>

#include "../storage_core/fs_service_rig.hpp"
#include "recovery_shell/flash_busy_state.hpp"
#include "recovery_shell/slot_claim.hpp"
#include "storage_health/boot_ota_state.hpp"

namespace {

using fs_service_test::bomProbe;
using recovery_shell::FlashUser;
using storage::FsState;

/// No upload of the firmware runs.
// uses-cert: stamp GOLD 1166-071E-0DD7-3621
class NoUpload final : public boot::IOtaState {
public:
    // uses-cert: stamp GOLD 6F81-7FC5-1F9E-DE30
    [[nodiscard]] bool inProgress() const override { return false; }
};

/// The busy flash as the filesystem asks it.
// uses-cert: stamp GOLD EC32-925F-8E14-9C6D
struct BusyFlash {
    NoUpload upload;
    recovery_shell::SlotClaim claim;
    recovery_shell::FlashBusyState busy{upload, claim};
    storage_health::BootOtaState ota{busy};
};

/// The service whose update guard is the busy flash of the firmware.
// uses-cert: stamp GOLD 3CE0-2DAE-D851-3887
struct BusyRig {
    // uses-cert: stamp GOLD 3642-6A3F-2539-A9A5
    BusyRig()
    {
        volume.usageResult = storage::FsUsage::make(
            storage_test::kVolumeTotal, storage_test::kVolumeUsed).value();
    }

    BusyFlash flash;
    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage_test::FakeFormatWindow window;
    storage_test::FakeFsJobQueue jobs;
    storage_test::ServiceLayers layers{volume, io};
    storage::FsService service{
        {.mount = layers.mount, .files = layers.files,
         .volume = volume, .io = io,
         .guards = {.ota = flash.ota, .window = window}, .jobs = jobs,
         .access = layers.access}};

    /// One step of the services loop, then one round of the fs task.
    // uses-cert: stamp GOLD 1530-6A33-BF98-483F
    void turn()
    {
        EXPECT_TRUE(service.step());
        storage::FsWorker{jobs, service}.tick(
            core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }

    /// Starts on a blank part that mounts once formatted.
    // uses-cert: stamp GOLD FED5-077A-730A-DBAC
    void startBlank()
    {
        volume.look.result = storage::FsContent::Blank;
        volume.mountResult =
            std::unexpected{platform::PlatformError::Driver};
        volume.duringFormat = [this] { volume.mountResult = {}; };
        service.start(bomProbe());
    }

    /// Whether a format was asked of the part.
    // uses-cert: stamp GOLD 52B2-EC80-1678-81F7
    [[nodiscard]] bool formatted() const
    {
        return std::ranges::any_of(volume.calls, [](const auto& call) {
            return call.op == storage_test::FsOp::Format;
        });
    }
};

}  // namespace

/// While the installer holds the flash a blank U3 waits; once it lets go
/// the format runs by itself and the volume mounts.
// uses-cert: stamp GOLD 3ED9-524A-AB7F-16D3
TEST(FsFormatBusyFlash, ABlankPartWaitsWhileTheInstallerHoldsTheFlash)
{
    BusyRig rig;
    ASSERT_TRUE(rig.flash.claim.claim(FlashUser::Installer));
    rig.startBlank();
    rig.turn();
    rig.turn();
    EXPECT_FALSE(rig.formatted());

    rig.flash.claim.release(FlashUser::Installer);
    rig.turn();
    EXPECT_TRUE(rig.formatted());
    EXPECT_EQ(rig.service.snapshot().state, FsState::Mounted);
}

/// An installer only announced already holds the format back.
// uses-cert: stamp GOLD 0851-F25D-749D-4A12
TEST(FsFormatBusyFlash, AnAnnouncedInstallerHoldsTheFormatBack)
{
    BusyRig rig;
    rig.flash.claim.announceInstaller();
    rig.startBlank();
    rig.turn();
    EXPECT_FALSE(rig.formatted());

    rig.flash.claim.withdrawInstaller();
    rig.turn();
    EXPECT_TRUE(rig.formatted());
}
