// uses-cert: stamp-file GOLD F6A7-D71B-4460-8F6B
/// @file
/// Host tests of the volume over fakes of the attach and of the library.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "external_flash_test_constants.hpp"
#include "fake_littlefs_api.hpp"
#include "storage_core/fake_ota_state.hpp"
#include "storage_core/fs_timing_test_constants.hpp"
#include "storage_core/stepped_clock.hpp"
#include "storage_shell/littlefs_volume.hpp"

namespace {

using platform::PlatformError;
using storage::FsTarget;
using storage::U3Probe;
using storage_test::kProbed;
using Log = std::vector<std::string>;

/// A volume over fakes.
// uses-cert: stamp GOLD A32E-1E67-3291-E782
struct Rig {
    storage_test::FakeAttach attach;
    storage_test::FakeLittleFs library;
    storage_test::LoggingYield yield{library.log};
    storage_test::FakeOtaState ota;
    storage_test::Timing timing;
    storage_test::LoggingHeartbeat heart{library.log};
    storage_shell::LittleFsVolume volume;

    // uses-cert: stamp GOLD C37A-AC60-916F-AA3A
    explicit Rig(const U3Probe& probe = U3Probe::read(kProbed))
        : volume{{attach, library, yield, ota, heart, timing.recorder}, probe}
    {
    }
};

/// The log of a format of the given number of blocks.
// uses-cert: stamp GOLD EAAF-A7EE-4DEB-8AE9
Log formatLog(std::size_t blocks)
{
    Log log;
    for (std::size_t block = 0; block < blocks; ++block) {
        log.push_back("erase");
        log.push_back("beat");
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

// uses-cert: stamp GOLD 307D-4B05-2908-194F
TEST(LittleFsVolumeContent, AnErasedPartIsBlankAndOnlyRead)
{
    Rig rig;
    EXPECT_EQ(rig.volume.content(FsTarget::ExternalFlash),
              storage::FsContent::Blank);
    EXPECT_EQ(rig.attach.ids, std::vector<storage::JedecId>{kProbed});
    EXPECT_FALSE(rig.library.reading.offsets.empty());
    EXPECT_EQ(rig.library.log, Log{});
}

// uses-cert: stamp GOLD 4DB5-E33E-340C-B9D6
TEST(LittleFsVolumeContent, StoredBytesAreContent)
{
    Rig rig;
    rig.library.reading.fill = 0;
    EXPECT_EQ(rig.volume.content(FsTarget::ExternalFlash),
              storage::FsContent::Written);
}

// uses-cert: stamp GOLD DEFB-033E-01DE-A041
TEST(LittleFsVolumeContent, ReportsAFailedRead)
{
    Rig rig;
    rig.library.reading.result = std::unexpected{PlatformError::Timeout};
    EXPECT_EQ(rig.volume.content(FsTarget::ExternalFlash).error(),
              PlatformError::Timeout);
}

// uses-cert: stamp GOLD C31E-C314-15F7-3D85
TEST(LittleFsVolumeContent, ReadsNothingWithoutAnAttachedPart)
{
    Rig rig{U3Probe::failed()};
    EXPECT_EQ(rig.volume.content(FsTarget::ExternalFlash).error(),
              PlatformError::NotPowered);
    EXPECT_TRUE(rig.library.reading.offsets.empty());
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

// uses-cert: stamp GOLD E898-E221-EC56-2488
TEST(LittleFsVolumeFormat, YieldsAfterEveryBlockThenFormats)
{
    Rig rig;
    EXPECT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.library.log, formatLog(storage_test::kBlocksOfU3));
    EXPECT_GT(rig.yield.shortest, 0U);
    expectWholeRegion(rig.library.erases.blocks);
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

// uses-cert: stamp GOLD 7103-FE9B-9600-EC49
TEST(LittleFsVolumeFormat, StopsWhenAnUpdateStarts)
{
    Rig rig;
    rig.library.erases.after = [&rig] {
        rig.ota.running =
            rig.library.erases.blocks.size() ==
            storage_test::kBlocksBeforeUpdate;
    };
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::OtaInProgress);
    EXPECT_EQ(rig.library.erases.blocks.size(),
              storage_test::kBlocksBeforeUpdate);
    EXPECT_EQ(rig.library.log.back(), "yield");
}

// uses-cert: stamp GOLD 7666-8C1D-D522-F4CA
TEST(LittleFsVolumeFormat, BeatsOnceAfterEveryBlockItErases)
{
    Rig rig;
    ASSERT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    const auto blocks = rig.library.erases.blocks.size();
    EXPECT_GT(blocks, 1U);
    EXPECT_EQ(std::ranges::count(rig.library.log, "beat"),
              static_cast<std::ptrdiff_t>(blocks));
}

// uses-cert: stamp GOLD B09E-8F6D-C794-080B
TEST(LittleFsVolumeFormat, StopsAtAFailedErase)
{
    Rig rig;
    rig.library.erases.result = std::unexpected{PlatformError::Driver};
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

// uses-cert: stamp GOLD 0C4C-A49C-2690-4713
TEST(LittleFsVolume, SaysItErasesWhileAFormatRuns)
{
    Rig rig;
    std::vector<storage::U3Activity> seen;
    rig.library.erases.after = [&] {
        seen.push_back(rig.volume.activity());
    };
    EXPECT_EQ(rig.volume.activity(), storage::U3Activity::Idle);
    ASSERT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    ASSERT_FALSE(seen.empty());
    EXPECT_EQ(std::ranges::count(seen, storage::U3Activity::Erasing),
              std::ssize(seen));
    EXPECT_EQ(rig.volume.activity(), storage::U3Activity::Idle);
}

// uses-cert: stamp GOLD 9DCD-B44A-4101-F10C
TEST(LittleFsVolume, IsIdleAgainAfterAFailedFormat)
{
    Rig rig;
    rig.library.erases.result = std::unexpected{PlatformError::Timeout};
    EXPECT_FALSE(rig.volume.format(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.volume.activity(), storage::U3Activity::Idle);
}

/// A format whose blocks take the given times, the third one the slowest.
// uses-cert: stamp GOLD AC0F-E4A0-F91E-0079
void formatAtSpeed(Rig& rig)
{
    rig.library.erases.after = [&rig] {
        const auto done = rig.library.erases.blocks.size();
        rig.timing.clock.at += done == storage_test::kSlowBlockAt
                            ? storage_test::kSlowBlockMs
                            : storage_test::kShortBlockMs;
    };
    rig.library.during.formatting = [&rig] {
        rig.timing.clock.at += storage_test::kEmptyFsMs;
    };
    ASSERT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
}

// uses-cert: stamp GOLD E332-3471-A6B1-E76B
TEST(LittleFsVolumeTimings, MeasuresTheWholeFormatAndItsSlowestBlock)
{
    Rig rig;
    formatAtSpeed(rig);
    const auto blocks = rig.library.erases.blocks.size();
    const auto erasing =
        static_cast<std::uint32_t>(blocks - 1) * storage_test::kShortBlockMs +
        storage_test::kSlowBlockMs;
    EXPECT_EQ(rig.timing.recorder.read().format,
              core::Delay<core::ms>{erasing + storage_test::kEmptyFsMs});
    EXPECT_EQ(rig.timing.recorder.read().blockMax,
              core::Delay<core::ms>{storage_test::kSlowBlockMs});
}

// uses-cert: stamp GOLD 798C-C055-4F93-539B
TEST(LittleFsVolumeTimings, ARefusedFormatMeasuresNothing)
{
    Rig rig;
    rig.ota.running = true;
    EXPECT_FALSE(rig.volume.format(FsTarget::ExternalFlash));
    EXPECT_FALSE(rig.timing.recorder.read().format);
    EXPECT_FALSE(rig.timing.recorder.read().blockMax);
}

// uses-cert: stamp GOLD 970A-803E-1DD7-3AB1
TEST(LittleFsVolumeTimings, MeasuresTheMountAlsoWhenItFails)
{
    Rig rig;
    rig.library.during.mounting = [&rig] {
        rig.timing.clock.at += storage_test::kMountMs;
    };
    rig.library.mountResult = std::unexpected{PlatformError::Driver};
    EXPECT_FALSE(rig.volume.mount(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.timing.recorder.read().mount,
              core::Delay<core::ms>{storage_test::kMountMs});
}

}  // namespace
