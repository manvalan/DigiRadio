// uses-cert: stamp-file GOLD C4BF-4B25-D397-4C8D
/// @file
/// Host tests of the volume over fakes of the attach and of the library.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "external_flash_test_constants.hpp"
#include "fake_littlefs_api.hpp"
#include "storage/fs_blank_constants.hpp"
#include "storage_core/fake_ota_state.hpp"
#include "storage_shell/littlefs_volume.hpp"

namespace {

using platform::PlatformError;
using storage::FsTarget;
using storage::U3Probe;
using storage_test::kProbed;
using Log = std::vector<std::string>;

/// A volume over fakes.
// uses-cert: stamp GOLD 0D9E-45F9-5CC5-3C46
struct Rig {
    storage_test::FakeAttach attach;
    storage_test::FakeLittleFs library;
    storage_test::LoggingYield yield{library.log};
    storage_test::FakeOtaState ota;
    storage_test::LoggingHeartbeat heart{library.log};
    storage_test::RecordingProgress progress;
    storage_shell::LittleFsVolume volume;

    // uses-cert: stamp GOLD 51D4-9906-2BA5-2871
    explicit Rig(const U3Probe& probe = U3Probe::read(kProbed))
        : volume{{attach, library, yield, ota, heart, progress}, probe}
    {
    }
};

/// The log of a format of the given number of blocks.
// uses-cert: stamp GOLD 63A8-AAB5-5506-0EAA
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
// uses-cert: stamp GOLD 62B1-9415-D767-F25F
void expectWholeRegion(const std::vector<core::FlashRegion>& erased)
{
    core::FlashOffset next = storage::kU3FsRegion.start();
    for (const core::FlashRegion& block : erased) {
        EXPECT_EQ(block.start(), next);
        next = block.end();
    }
    EXPECT_EQ(next, storage::kU3FsRegion.end());
}

// uses-cert: stamp GOLD 7353-0BCA-35C5-6179
TEST(LittleFsVolumeMount, AttachesWithTheProbedIdAndNeverFormats)
{
    Rig rig;
    EXPECT_TRUE(rig.volume.mount(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.attach.ids, std::vector<storage::JedecId>{kProbed});
    EXPECT_EQ(rig.library.log, Log{"mount"});
}

// uses-cert: stamp GOLD DDB6-EED2-EFB7-CA29
TEST(LittleFsVolumeMount, ReportsAFailedMountAndStaysUnmounted)
{
    Rig rig;
    rig.library.mountResult = std::unexpected{PlatformError::Driver};
    EXPECT_EQ(rig.volume.mount(FsTarget::ExternalFlash).error(),
              PlatformError::Driver);
    EXPECT_EQ(rig.library.log, Log{"mount"});
    EXPECT_FALSE(rig.volume.usage());
}

// uses-cert: stamp GOLD 12F4-6C32-5793-5693
TEST(LittleFsVolumeMount, ReportsAFailedAttach)
{
    Rig rig;
    rig.attach.handle = std::unexpected{PlatformError::WrongDevice};
    EXPECT_EQ(rig.volume.mount(FsTarget::ExternalFlash).error(),
              PlatformError::WrongDevice);
    EXPECT_EQ(rig.library.log, Log{});
}

// uses-cert: stamp GOLD A5E9-897B-D967-65F0
TEST(LittleFsVolumeMount, RefusesNoTarget)
{
    Rig rig;
    EXPECT_EQ(rig.volume.mount(FsTarget::None).error(),
              PlatformError::BadArgument);
    EXPECT_TRUE(rig.attach.ids.empty());
}

// uses-cert: stamp GOLD 4717-1532-5807-91B1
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

// uses-cert: stamp GOLD C3A9-D197-68C3-8AC3
TEST(LittleFsVolumeMount, RefusesASecondMount)
{
    Rig rig;
    ASSERT_TRUE(rig.volume.mount(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.volume.mount(FsTarget::ExternalFlash).error(),
              PlatformError::Busy);
}

// uses-cert: stamp GOLD 6441-5041-6CD0-DD56
TEST(LittleFsVolumeContent, AnErasedPartIsBlankAndOnlyRead)
{
    Rig rig;
    EXPECT_EQ(rig.volume.content(FsTarget::ExternalFlash),
              storage::FsContent::Blank);
    EXPECT_EQ(rig.attach.ids, std::vector<storage::JedecId>{kProbed});
    EXPECT_FALSE(rig.library.reading.offsets.empty());
    EXPECT_EQ(rig.library.log, Log{});
}

// uses-cert: stamp GOLD 0442-C9AF-EDA9-6316
TEST(LittleFsVolumeContent, StoredBytesAreContent)
{
    Rig rig;
    rig.library.reading.fill = 0;
    EXPECT_EQ(rig.volume.content(FsTarget::ExternalFlash),
              storage::FsContent::Written);
}

// uses-cert: stamp GOLD C847-B346-E48C-FAEF
TEST(LittleFsVolumeContent, ReportsAFailedRead)
{
    Rig rig;
    rig.library.reading.result = std::unexpected{PlatformError::Timeout};
    EXPECT_EQ(rig.volume.content(FsTarget::ExternalFlash).error(),
              PlatformError::Timeout);
}

// uses-cert: stamp GOLD 5295-CDFC-131A-95AC
TEST(LittleFsVolumeContent, ReadsNothingWithoutAnAttachedPart)
{
    Rig rig{U3Probe::failed()};
    EXPECT_EQ(rig.volume.content(FsTarget::ExternalFlash).error(),
              PlatformError::NotPowered);
    EXPECT_TRUE(rig.library.reading.offsets.empty());
}

// uses-cert: stamp GOLD F2BE-3DEF-E4F9-B2C8
TEST(LittleFsVolumeUsage, FailsUntilMounted)
{
    Rig rig;
    EXPECT_EQ(rig.volume.usage().error(), PlatformError::NotPowered);
    ASSERT_TRUE(rig.volume.mount(FsTarget::ExternalFlash));
    ASSERT_TRUE(rig.volume.usage());
    EXPECT_EQ(rig.volume.usage()->used(), storage_test::kUsedBytes);
}

// uses-cert: stamp GOLD C8CD-7E46-EFC2-EBDE
TEST(LittleFsVolumeFormat, YieldsAfterEveryBlockThenFormats)
{
    Rig rig;
    EXPECT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.library.log, formatLog(storage_test::kBlocksOfU3));
    EXPECT_GT(rig.yield.shortest, 0U);
    expectWholeRegion(rig.library.erases.blocks);
}

/// The erase starts with the block that holds both superblocks and only goes
/// forward: a format cut anywhere leaves erased superblocks before what is
/// left, the shape the sample reads as an interrupted format.
// uses-cert: stamp GOLD E2BF-F1D4-0B5F-3134
TEST(LittleFsVolumeFormat, EraseGoesOnlyForwardFromTheSuperblocks)
{
    Rig rig;
    EXPECT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    const auto& blocks = rig.library.erases.blocks;
    ASSERT_FALSE(blocks.empty());
    EXPECT_EQ(blocks.front().start(), storage::kU3FsRegion.start());
    EXPECT_GE(blocks.front().length().value(),
              storage::kSecondSuperblockOffset + storage::kBlankSampleBytes);
    for (std::size_t i = 1; i < blocks.size(); ++i) {
        EXPECT_EQ(blocks[i].start(), blocks[i - 1].end());
    }
}

/// After each erased block the format tells how far it is, one block more
/// each time, up to all the blocks of U3.
// uses-cert: stamp GOLD A31A-EA67-663B-065B
TEST(LittleFsVolumeFormat, TellsTheProgressAfterEveryBlock)
{
    Rig rig;
    EXPECT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    const auto& seen = rig.progress.seen;
    ASSERT_EQ(seen.size(), storage_test::kBlocksOfU3);
    for (std::size_t i = 0; i < seen.size(); ++i) {
        EXPECT_EQ(seen[i].done(), i + 1);
        EXPECT_EQ(seen[i].total(), storage_test::kBlocksOfU3);
    }
}

/// A format whose first erase fails tells no progress.
// uses-cert: stamp GOLD B420-F2D5-27FB-D434
TEST(LittleFsVolumeFormat, TellsNoBlockItDidNotErase)
{
    Rig rig;
    rig.library.erases.result = std::unexpected{PlatformError::Driver};
    EXPECT_FALSE(rig.volume.format(FsTarget::ExternalFlash));
    EXPECT_TRUE(rig.progress.seen.empty());
}

// uses-cert: stamp GOLD 3D78-0E4F-9BD3-7A85
TEST(LittleFsVolumeFormat, LeavesAMountedVolumeUnmounted)
{
    Rig rig;
    ASSERT_TRUE(rig.volume.mount(FsTarget::ExternalFlash));
    ASSERT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.library.log[1], "unmount");
    EXPECT_FALSE(rig.volume.usage());
}

// uses-cert: stamp GOLD A440-1F11-4B81-2EA1
TEST(LittleFsVolumeFormat, ErasesNothingPastTheRegionOfU3)
{
    Rig rig;
    rig.library.region = storage_test::kPastU3;
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::Denied);
    EXPECT_EQ(rig.library.log, Log{});
}

// uses-cert: stamp GOLD E63B-B279-91BB-17DB
TEST(LittleFsVolumeFormat, ErasesNothingOfTheFlashOfTheChip)
{
    Rig rig;
    rig.library.region = std::unexpected{PlatformError::Denied};
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::Denied);
    EXPECT_EQ(rig.library.log, Log{});
}

// uses-cert: stamp GOLD 5415-0A12-124D-0C1D
TEST(LittleFsVolumeFormat, IsRefusedDuringAnUpdate)
{
    Rig rig;
    rig.ota.running = true;
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::OtaInProgress);
    EXPECT_EQ(rig.library.log, Log{});
    EXPECT_TRUE(rig.attach.ids.empty());
}

// uses-cert: stamp GOLD B468-6DA6-FC1C-2729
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

// uses-cert: stamp GOLD D034-198D-B2FA-ACE7
TEST(LittleFsVolumeFormat, BeatsOnceAfterEveryBlockItErases)
{
    Rig rig;
    ASSERT_TRUE(rig.volume.format(FsTarget::ExternalFlash));
    const auto blocks = rig.library.erases.blocks.size();
    EXPECT_GT(blocks, 1U);
    EXPECT_EQ(std::ranges::count(rig.library.log, "beat"),
              static_cast<std::ptrdiff_t>(blocks));
}

// uses-cert: stamp GOLD 6751-6C73-D78C-AFE4
TEST(LittleFsVolumeFormat, StopsAtAFailedErase)
{
    Rig rig;
    rig.library.erases.result = std::unexpected{PlatformError::Driver};
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::Driver);
    EXPECT_EQ(rig.library.log, Log{"erase"});
}

// uses-cert: stamp GOLD EF81-16F8-83C1-93DE
TEST(LittleFsVolumeFormat, ReportsAFailedFormat)
{
    Rig rig;
    rig.library.formatResult = std::unexpected{PlatformError::Driver};
    EXPECT_EQ(rig.volume.format(FsTarget::ExternalFlash).error(),
              PlatformError::Driver);
}

// uses-cert: stamp GOLD 36E4-B7BC-5D81-2533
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

// uses-cert: stamp GOLD B918-7A0A-9F57-DB26
TEST(LittleFsVolume, IsIdleAgainAfterAFailedFormat)
{
    Rig rig;
    rig.library.erases.result = std::unexpected{PlatformError::Timeout};
    EXPECT_FALSE(rig.volume.format(FsTarget::ExternalFlash));
    EXPECT_EQ(rig.volume.activity(), storage::U3Activity::Idle);
}

}  // namespace
