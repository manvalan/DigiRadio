// uses-cert: stamp-file GOLD B456-FECA-F19E-943D
/// @file
/// The copy of the images on U3 while the installer of the recovery image
/// holds the flash: the real mirror over the real stream writer, the real
/// busy flash and the real lock of the installer.

#include <gtest/gtest.h>

#include <functional>

#include "../boot_core/fake_update_power.hpp"
#include "../radio_core/fake_flash_reader.hpp"
#include "../storage_core/fake_file_io.hpp"
#include "../storage_core/fake_fs_volume.hpp"
#include "../storage_core/fake_temp_file.hpp"
#include "gate_rig.hpp"
#include "image_mirror_busy_test_constants.hpp"
#include "radio_shell/image_mirror.hpp"
#include "radio_shell/u3_image_constants.hpp"
#include "recovery_shell/flash_busy_state.hpp"
#include "recovery_shell/install_lock.hpp"
#include "storage/fs_file_reader.hpp"
#include "storage/fs_file_writer.hpp"
#include "storage/mounted_hook.hpp"
#include "storage_health/boot_ota_state.hpp"

namespace {

using radio_shell::MirrorOutcome;
using storage::FsFileError;

/// No upload of the firmware runs.
// uses-cert: stamp GOLD CD52-FD1D-4DE8-A90C
class NoUpload final : public boot::IOtaState {
public:
    // uses-cert: stamp GOLD E25F-DCDC-96F7-B1C5
    bool inProgress() const override { return false; }
};

/// The temporary file on U3, counting every byte that reaches it.
// uses-cert: stamp GOLD C4CF-8634-63EC-E51B
class CountedTemp final : public storage::ITempFile {
public:
    // uses-cert: stamp GOLD B8B0-FF35-010D-3BE7
    explicit CountedTemp(storage_test::FakeFileIo& files) : inner_(files) {}

    // uses-cert: stamp GOLD F9AC-D650-F360-C5D8
    std::expected<void, FsFileError> begin(
        const storage::FileName& name) override
    {
        ++opened;
        return inner_.begin(name);
    }

    // uses-cert: stamp GOLD 2D83-DC3A-4960-F665
    std::expected<void, FsFileError> append(
        std::span<const std::uint8_t> data) override
    {
        written += data.size();
        const auto added = inner_.append(data);
        if (afterAppend) {
            afterAppend();
        }
        return added;
    }

    // uses-cert: stamp GOLD 0630-4CD5-B866-648B
    std::expected<void, FsFileError> sync() override { return inner_.sync(); }

    // uses-cert: stamp GOLD 5DAE-4DC4-FCF4-14DF
    std::expected<core::Size<core::bytes>, FsFileError> readAt(
        core::Size<core::bytes> offset,
        std::span<std::uint8_t> out) const override
    {
        return inner_.readAt(offset, out);
    }

    // uses-cert: stamp GOLD B27A-DAE9-9620-FA3E
    std::expected<void, FsFileError> commit() override
    {
        return inner_.commit();
    }

    // uses-cert: stamp GOLD C9AB-A027-865E-41BF
    void abort() noexcept override { inner_.abort(); }

    /// Files opened and bytes appended.
    int opened = 0;
    std::size_t written = 0;
    /// Runs after each block, when set.
    std::function<void()> afterAppend;

private:
    storage_test::FakeTempFile inner_;
};

/// The installer and the busy flash as the filesystem asks it.
// uses-cert: stamp GOLD FE14-327F-D9FC-F531
struct Installer {
    platform_test::FakePowerDomain power;
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{power.gate, claim};
    NoUpload upload;
    recovery_shell::FlashBusyState busy{upload, claim};
    storage_health::BootOtaState ota{busy};
};

/// The fake U3, mounted and empty.
// uses-cert: stamp GOLD 5D6A-C834-AA1E-0D5A
struct U3 {
    // uses-cert: stamp GOLD 74F8-CAA0-B5DC-6692
    U3()
    {
        storage::FsSnapshot now;
        now.state = storage::FsState::Mounted;
        access.box().publish(now);
        volume.usageResult =
            storage::FsUsage::make(core::Size<core::bytes>{kRoom},
                                   core::Size<core::bytes>{0})
                .value();
    }

    /// Room for the image and its temporary file.
    static constexpr auto kRoom = storage_test_room::kBytes;

    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    CountedTemp temp{io};
    storage::FsAccess access;
    storage::FsFileReader reader{access, io};
};

/// The mirror over the writer that the fs side builds.
// uses-cert: stamp GOLD E236-0C0E-CF25-AB31
struct Rig {
    Installer installer;
    U3 u3;
    storage::FsFileWriter writer{
        {.access = u3.access, .temp = u3.temp, .ota = installer.ota,
         .room = {.io = u3.io, .volume = u3.volume}}};
    radio_test::FakeFlashReader internal;
    fakes::FakeUpdatePower power;
    radio_shell::ImageMirror mirror{internal, power};

    // uses-cert: stamp GOLD BFB2-0AF6-4BB4-BE67
    MirrorOutcome run() { return mirror.run(writer, u3.reader); }

    /// Nothing was opened, appended or committed on U3.
    // uses-cert: stamp GOLD B65E-0B03-3869-03D5
    void expectUntouched() const
    {
        EXPECT_EQ(u3.temp.opened, 0);
        EXPECT_EQ(u3.temp.written, 0U);
        EXPECT_TRUE(u3.io.files.empty());
    }

    // uses-cert: stamp GOLD E16B-9FBB-BCA3-2007
    [[nodiscard]] bool copied() const
    {
        return u3.io.files.contains(radio_shell::kU3ImageFileName);
    }
};

}  // namespace

// uses-cert: stamp GOLD DAB2-90D6-D9D4-9D62
TEST(ImageMirrorBusyFlash, WritesNoByteWhileTheInstallerHoldsTheSlot)
{
    Rig rig;
    rig.installer.lock.take();
    EXPECT_EQ(rig.run(), MirrorOutcome::OtaRunning);
    rig.expectUntouched();
}

// uses-cert: stamp GOLD 358D-8EEA-9279-1B70
TEST(ImageMirrorBusyFlash, WritesNoByteWhileTheInstallerDownloads)
{
    Rig rig;
    rig.installer.lock.announce();
    EXPECT_EQ(rig.run(), MirrorOutcome::OtaRunning);
    rig.expectUntouched();
}

// uses-cert: stamp GOLD CD02-240E-4FFF-DCA8
TEST(ImageMirrorBusyFlash, CompletesARunAfterTheClaimIsFree)
{
    Rig rig;
    rig.installer.lock.take();
    ASSERT_EQ(rig.run(), MirrorOutcome::OtaRunning);
    rig.installer.lock.release();
    EXPECT_EQ(rig.run(), MirrorOutcome::Copied);
    EXPECT_TRUE(rig.copied());
}

/// The block under way is the last one; the file is dropped.
// uses-cert: stamp GOLD 4F5E-4BE9-C0B5-8FBA
TEST(ImageMirrorBusyFlash, StopsAtTheNextBlockWhenTheInstallerStarts)
{
    Rig rig;
    std::size_t atClaim = 0;
    rig.u3.temp.afterAppend = [&] {
        if (atClaim == 0) {
            atClaim = rig.u3.temp.written;
            rig.installer.lock.take();
        }
    };
    EXPECT_EQ(rig.run(), MirrorOutcome::OtaRunning);
    EXPECT_GT(atClaim, 0U);
    EXPECT_EQ(rig.u3.temp.written, atClaim);
    EXPECT_FALSE(rig.copied());
}

/// What the fs task does in one boot: its hook runs once, so a run refused
/// by the installer is not tried again before the next boot.
// uses-cert: stamp GOLD E9C3-B878-4A81-CD5F
TEST(ImageMirrorBusyFlash, IsNotRunAgainByTheHookInTheSameBoot)
{
    Rig rig;
    storage::MountedHookRunner boot{rig.u3.access, rig.mirror,
                                    {rig.writer, rig.u3.reader}};
    rig.installer.lock.take();
    boot.tick(core::Instant<core::ms>{core::Delay<core::ms>{0}});
    rig.installer.lock.release();
    boot.tick(core::Instant<core::ms>{core::Delay<core::ms>{0}});
    EXPECT_EQ(rig.mirror.outcome(), MirrorOutcome::OtaRunning);
    rig.expectUntouched();
}
