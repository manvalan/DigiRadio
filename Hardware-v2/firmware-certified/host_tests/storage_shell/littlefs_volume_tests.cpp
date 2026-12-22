// uses-cert: stamp-file GOLD D897-DACD-2CF1-ADF6
/// @file
/// Host tests of the volume over fakes of the attach and of the library.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "external_flash_test_constants.hpp"
#include "fake_littlefs_api.hpp"
#include "storage_core/fake_ota_state.hpp"
#include "storage_shell/littlefs_volume.hpp"

namespace {

using platform::PlatformError;
using storage::FsTarget;
using storage::U3Probe;
using storage_test::kProbed;
using Log = std::vector<std::string>;

/// A volume over fakes.
// uses-cert: stamp GOLD 80BE-5F0D-3378-58AF
struct Rig {
    storage_test::FakeAttach attach;
    storage_test::FakeLittleFs library;
    storage_test::LoggingYield yield{library.log};
    storage_test::FakeOtaState ota;
    storage_shell::LittleFsVolume volume;

    // uses-cert: stamp GOLD F5A8-7A00-33FE-E62D
    explicit Rig(const U3Probe& probe = U3Probe::read(kProbed))
        : volume{{attach, library, yield, ota}, probe}
    {
    }
};

/// The log of a format of the given number of blocks.
// uses-cert: stamp GOLD A191-7C61-6101-14E7
Log formatLog(std::size_t blocks)
{
    Log log;
    for (std::size_t block = 0; block < blocks; ++block) {
        log.push_back("erase");
        log.push_back("yield");
    }
    log.push_back("format");
    return log;
}

/// Expects the erased blocks to cover the region of U3 in order.
// uses-cert: stamp GOLD F741-C02C-A3C9-9B69
void expectWholeRegion(const std::vector<core::FlashRegion>& erased)
{
    core::FlashOffset next = storage::kU3FsRegion.start();
    for (const core::FlashRegion& block : erased) {
        EXPECT_EQ(block.start(), next);
        next = block.end();
    }
    EXPECT_EQ(next, storage::kU3FsRegion.end());
}

// uses-cert: stamp GOLD A637-8F66-01D7-CFB4
TEST(LittleFsVolumeMount, AttachesWithTheProbedIdAndNeverFormats)
{
    Rig rig;
    EXPECT_TRUE(rig.volume.mount(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.attach.ids, std::vector<storage::JedecId>{kProbed});
    EXPECT_EQ(rig.library.log, Log{"mount"});
}

// uses-cert: stamp GOLD 60D3-4430-D0E9-4416
TEST(LittleFsVolumeMount, ReportsAFailedMountAndStaysUnmounted)
{
    Rig rig;
    rig.library.mountResult = std::unexpected{PlatformError::Driver};
    EXPECT_EQ(rig.volume.mount(FsTarget::ExternalFlash).error(),
              PlatformError::Driver);
    EXPECT_EQ(rig.library.log, Log{"mount"});
    EXPECT_FALSE(rig.volume.usage());
}

// uses-cert: stamp GOLD C498-97A6-2684-42EE
TEST(LittleFsVolumeMount, ReportsAFailedAttach)
{
    Rig rig;
    rig.attach.handle = std::unexpected{PlatformError::WrongDevice};
    EXPECT_EQ(rig.volume.mount(FsTarget::ExternalFlash).error(),
              PlatformError::WrongDevice);
    EXPECT_EQ(rig.library.log, Log{});
}

// uses-cert: stamp GOLD 4B64-D4D6-723E-26E5
TEST(LittleFsVolumeMount, RefusesNoTarget)
{
    Rig rig;
    EXPECT_EQ(rig.volume.mount(FsTarget::None).error(),
              PlatformError::BadArgument);
    EXPECT_TRUE(rig.attach.ids.empty());
}

// uses-cert: stamp GOLD DA2A-6541-974B-63E0
TEST(LittleFsVolumeMount, AttachesNothingWithoutAnIdFromAnIdlePart)
{
    for (const U3Probe& probe :
         {U3Probe::failed(), U3Probe::busy(kProbed)}) {
        Rig rig{probe};
        EXPECT_EQ(rig.volume.mount(FsTarget::ExternalFlash).error(),
                  PlatformError::NotPowered);
        EXPECT_TRUE(rig.attach.ids.empty());
    }
}

// uses-cert: stamp GOLD BF63-1394-EDC2-E468
TEST(LittleFsVolumeMount, RefusesASecondMount)
{
    Rig rig;
    ASSERT_TRUE(rig.volume.mount(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.volume.mount(FsTarget::ExternalFlash).error(),
              PlatformError::Busy);
}

// uses-cert: stamp GOLD 5F4E-DD1C-B4FB-719C
TEST(LittleFsVolumeUsage, FailsUntilMounted)
{
    Rig rig;
    EXPECT_EQ(rig.volume.usage().error(), PlatformError::NotPowered);
    ASSERT_TRUE(rig.volume.mount(FsTarget::ExternalFlash));
    ASSERT_TRUE(rig.volume.usage());
    EXPECT_EQ(rig.volume.usage()->used(), storage_test::kUsedBytes);
}

// uses-cert: stamp GOLD 647B-0297-F443-87EC
TEST(LittleFsVolumeFormat, YieldsAfterEveryBlockThenFormats)
{
    Rig rig;
    EXPECT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.library.log, formatLog(storage_test::kBlocksOfU3));
    EXPECT_GT(rig.yield.shortest, 0U);
    expectWholeRegion(rig.library.erased);
}

// uses-cert: stamp GOLD 83C5-E73B-9183-0AE4
TEST(LittleFsVolumeFormat, LeavesAMountedVolumeUnmounted)
{
    Rig rig;
    ASSERT_TRUE(rig.volume.mount(FsTarget::ExternalFlash));
    ASSERT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.library.log[1], "unmount");
    EXPECT_FALSE(rig.volume.usage());
}

// uses-cert: stamp GOLD 3721-9BF3-12C0-954E
TEST(LittleFsVolumeFormat, ErasesNothingPastTheRegionOfU3)
{
    Rig rig;
    rig.library.region = storage_test::kPastU3;
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::Denied);
    EXPECT_EQ(rig.library.log, Log{});
}

// uses-cert: stamp GOLD 7A4D-A343-865C-387A
TEST(LittleFsVolumeFormat, ErasesNothingOfTheFlashOfTheChip)
{
    Rig rig;
    rig.library.region = std::unexpected{PlatformError::Denied};
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::Denied);
    EXPECT_EQ(rig.library.log, Log{});
}

// uses-cert: stamp GOLD 5539-F23C-03C7-27D8
TEST(LittleFsVolumeFormat, IsRefusedDuringAnUpdate)
{
    Rig rig;
    rig.ota.running = true;
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::OtaInProgress);
    EXPECT_EQ(rig.library.log, Log{});
    EXPECT_TRUE(rig.attach.ids.empty());
}

// uses-cert: stamp GOLD AB5F-D03C-3DAB-B025
TEST(LittleFsVolumeFormat, StopsWhenAnUpdateStarts)
{
    Rig rig;
    rig.library.afterErase = [&rig] {
        rig.ota.running =
            rig.library.erased.size() == storage_test::kBlocksBeforeUpdate;
    };
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::OtaInProgress);
    EXPECT_EQ(rig.library.erased.size(), storage_test::kBlocksBeforeUpdate);
    EXPECT_EQ(rig.library.log.back(), "yield");
}

// uses-cert: stamp GOLD 03B5-92DA-C282-ED0B
TEST(LittleFsVolumeFormat, StopsAtAFailedErase)
{
    Rig rig;
    rig.library.eraseResult = std::unexpected{PlatformError::Driver};
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::Driver);
    EXPECT_EQ(rig.library.log, Log{"erase"});
}

// uses-cert: stamp GOLD 6CC3-D663-C2CD-636A
TEST(LittleFsVolumeFormat, ReportsAFailedFormat)
{
    Rig rig;
    rig.library.formatResult = std::unexpected{PlatformError::Driver};
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::Driver);
}

}  // namespace
