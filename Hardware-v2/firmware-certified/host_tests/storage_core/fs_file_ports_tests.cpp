// uses-cert: stamp-file GOLD 0496-1B40-A0ED-F769
/// @file
/// Host tests of the block reader and of the stream writer of the files.

#include <gtest/gtest.h>

#include <numeric>
#include <vector>

#include "fake_file_io.hpp"
#include "fake_flash_io.hpp"
#include "fake_fs_volume.hpp"
#include "fake_ota_state.hpp"
#include "fake_temp_file.hpp"
#include "file_store_test_constants.hpp"
#include "fs_file_ports_test_constants.hpp"
#include "storage/fs_file_reader.hpp"
#include "storage/flash_io_identity.hpp"
#include "storage/fs_file_writer.hpp"
#include "storage/mounted_hook.hpp"

namespace {

using namespace storage_test;
using storage::FileName;
using storage::FsFileError;
using Bytes = core::Size<core::bytes>;

/// The size of a count of bytes.
// uses-cert: stamp GOLD C344-FA32-913B-78E3
Bytes bytesOf(std::size_t count)
{
    return Bytes{static_cast<std::int64_t>(count)};
}

/// Bytes that differ from one place to the next.
// uses-cert: stamp GOLD 4557-ABAB-6A39-544E
Content pattern(std::size_t count)
{
    Content data(count);
    std::iota(data.begin(), data.end(), std::uint8_t{1});
    return data;
}

/// The name of the image of the radio chip.
// uses-cert: stamp GOLD 7E0D-04B9-873C-3280
FileName imageName()
{
    return FileName::make("si4684.img").value();
}

/// Reader and writer over fakes, on a mounted volume.
// uses-cert: stamp GOLD 2A0A-0A7A-A4B1-4210
struct Rig {
    /// Publishes a mounted volume with room.
    // uses-cert: stamp GOLD AF53-0D5A-BC0E-DC5F
    Rig()
    {
        volume.usageResult =
            storage::FsUsage::make(kVolumeTotal, kVolumeUsed).value();
        publish(storage::FsState::Mounted);
    }

    /// Publishes a phase of the volume.
    // uses-cert: stamp GOLD A8C4-7D14-8124-E119
    void publish(storage::FsState state)
    {
        storage::FsSnapshot now;
        now.state = state;
        access.box().publish(now);
    }

    /// Writes data in blocks of the given size and commits it.
    // uses-cert: stamp GOLD C265-2459-B76C-9D5F
    std::expected<void, FsFileError> stream(const Content& data,
                                            std::size_t block)
    {
        auto done = writer.begin(imageName(), bytesOf(data.size()));
        for (std::size_t at = 0; done && at < data.size(); at += block) {
            done = writer.append(std::span{data}.subspan(
                at, std::min(block, data.size() - at)));
        }
        return done.and_then([&] { return writer.commit(); });
    }

    /// Reads the whole file back in blocks of the given size.
    // uses-cert: stamp GOLD 21BD-D2DB-27EF-166A
    Content readBack(std::size_t block) const
    {
        Content seen;
        Content part(block);
        for (auto got = reader.readAt(imageName(), Bytes{0}, part);
             got && got->value() > 0;
             got = reader.readAt(imageName(), bytesOf(seen.size()), part)) {
            seen.insert(seen.end(), part.begin(),
                        part.begin() + got->value());
        }
        return seen;
    }

    /// The volume, for its room.
    FakeFsVolume volume;
    /// The files.
    FakeFileIo io;
    /// The update.
    FakeOtaState ota;
    /// The temporary file.
    FakeTempFile temp{io};
    /// The lock and the state.
    storage::FsAccess access;
    /// The writer under test.
    storage::FsFileWriter writer{{.access = access, .temp = temp,
                                  .ota = ota,
                                  .room = {.io = io, .volume = volume}}};
    /// The reader under test.
    storage::FsFileReader reader{access, io};
};

// uses-cert: stamp GOLD 97C5-A74B-BDEE-A261
TEST(FsFilePorts, StreamsAndReadsInSmallBlocks)
{
    Rig rig;
    const Content data = pattern(kStreamBytes);
    ASSERT_TRUE(rig.stream(data, kSmallBlock));
    EXPECT_EQ(rig.io.files.at("si4684.img"), data);
    EXPECT_EQ(rig.reader.size(imageName()).value(), bytesOf(kStreamBytes));
    EXPECT_EQ(rig.readBack(kSmallBlock), data);
    EXPECT_EQ(rig.temp.syncs, 1);
}

// uses-cert: stamp GOLD 9FB5-4D56-FB9E-BFBE
TEST(FsFilePorts, StreamsAndReadsInLargeBlocks)
{
    Rig rig;
    const Content data = pattern(kStreamBytes);
    ASSERT_TRUE(rig.stream(data, kLargeBlock));
    EXPECT_EQ(rig.readBack(kLargeBlock), data);
}

// uses-cert: stamp GOLD 11EF-8C69-B77B-5A33
TEST(FsFilePorts, AMissingFileHasNoSize)
{
    Rig rig;
    EXPECT_EQ(rig.reader.size(imageName()).value(), std::nullopt);
}

// uses-cert: stamp GOLD 5B66-B39B-32D4-A15D
TEST(FsFilePorts, NothingReachesTheVolumeDuringAFormat)
{
    Rig rig;
    const Content data = pattern(kSmallBlock);
    ASSERT_TRUE(rig.writer.begin(imageName(), bytesOf(kStreamBytes)));
    rig.publish(storage::FsState::Formatting);
    EXPECT_EQ(rig.writer.append(data).error(), FsFileError::NotMounted);
    EXPECT_EQ(rig.temp.aborts, 1);
    EXPECT_EQ(rig.reader.size(imageName()).error(), FsFileError::NotMounted);
    Content out(kSmallBlock);
    EXPECT_EQ(rig.reader.readAt(imageName(), Bytes{0}, out).error(),
              FsFileError::NotMounted);
    EXPECT_EQ(rig.writer.begin(imageName(), bytesOf(kSmallBlock)).error(),
              FsFileError::NotMounted);
}

// uses-cert: stamp GOLD C721-5300-1B3C-1774
TEST(FsFilePorts, WritesNothingDuringAnUpdate)
{
    Rig rig;
    rig.ota.running = true;
    EXPECT_EQ(rig.writer.begin(imageName(), bytesOf(kSmallBlock)).error(),
              FsFileError::OtaRunning);
    rig.ota.running = false;
    ASSERT_TRUE(rig.writer.begin(imageName(), bytesOf(kSmallBlock)));
    rig.ota.running = true;
    EXPECT_EQ(rig.writer.append(pattern(kSmallBlock)).error(),
              FsFileError::OtaRunning);
    EXPECT_EQ(rig.temp.aborts, 1);
}

// uses-cert: stamp GOLD CD95-D41D-C581-EF57
TEST(FsFilePorts, AWrongReadBackKeepsTheOldFile)
{
    Rig rig;
    const Content old = pattern(kSmallBlock);
    rig.io.files["si4684.img"] = old;
    rig.temp.faults.flipFirst = kWrongByte;
    EXPECT_EQ(rig.stream(pattern(kStreamBytes), kLargeBlock).error(),
              FsFileError::VerifyFailed);
    EXPECT_EQ(rig.io.files.at("si4684.img"), old);
    EXPECT_EQ(rig.temp.aborts, 1);
}

// uses-cert: stamp GOLD 5C39-2231-F450-35D7
TEST(FsFilePorts, HoldsToTheAnnouncedSize)
{
    Rig rig;
    ASSERT_TRUE(rig.writer.begin(imageName(), bytesOf(kSmallBlock)));
    EXPECT_EQ(rig.writer.append(pattern(kLargeBlock)).error(),
              FsFileError::TooLarge);
    ASSERT_TRUE(rig.writer.begin(imageName(), bytesOf(kLargeBlock)));
    ASSERT_TRUE(rig.writer.append(pattern(kSmallBlock)));
    EXPECT_EQ(rig.writer.commit().error(), FsFileError::VerifyFailed);
    EXPECT_TRUE(rig.io.files.empty());
}

// uses-cert: stamp GOLD 1A61-756E-B416-E65A
TEST(FsFilePorts, WritesOneFileAtATime)
{
    Rig rig;
    EXPECT_EQ(rig.writer.append(pattern(kSmallBlock)).error(),
              FsFileError::NotOpen);
    EXPECT_EQ(rig.writer.commit().error(), FsFileError::NotOpen);
    ASSERT_TRUE(rig.writer.begin(imageName(), bytesOf(kSmallBlock)));
    EXPECT_EQ(rig.writer.begin(imageName(), bytesOf(kSmallBlock)).error(),
              FsFileError::WriterBusy);
    rig.writer.abort();
    EXPECT_TRUE(rig.writer.begin(imageName(), bytesOf(kSmallBlock)));
}

// uses-cert: stamp GOLD B7D2-BEE0-B021-2EF7
TEST(FsFilePorts, RefusesAFileWithoutRoom)
{
    Rig rig;
    rig.volume.usageResult =
        storage::FsUsage::make(kTinyTotal, kTinyUsed).value();
    EXPECT_EQ(rig.writer.begin(imageName(), bytesOf(kStreamBytes)).error(),
              FsFileError::Full);
}

// uses-cert: stamp GOLD B04B-AAF9-E2C7-F421
TEST(FsFilePorts, AFailedCommitKeepsTheOldFile)
{
    Rig rig;
    const Content old = pattern(kSmallBlock);
    rig.io.files["si4684.img"] = old;
    rig.temp.faults.commit = std::unexpected{FsFileError::Io};
    EXPECT_EQ(rig.stream(pattern(kStreamBytes), kSmallBlock).error(),
              FsFileError::Io);
    EXPECT_EQ(rig.io.files.at("si4684.img"), old);
    EXPECT_EQ(rig.access.box().read().io, storage::VolumeIo::Failed);
}

/// A hook that writes the image once and counts its calls.
// uses-cert: stamp GOLD 27C5-1FDC-84BB-E11F
class CountingHook final : public storage::IMountedHook {
public:
    /// Writes a small image and reads its size back.
    // uses-cert: stamp GOLD 8B67-CA0A-6F69-99F9
    void afterMount(storage::IFileWriter& writer,
                    const storage::IFileReader& reader) override
    {
        ++calls;
        const Content data = pattern(kSmallBlock);
        written = writer.begin(imageName(), bytesOf(data.size()))
                      .and_then([&] { return writer.append(data); })
                      .and_then([&] { return writer.commit(); })
                      .has_value();
        seen = reader.size(imageName()).value_or(std::nullopt);
    }

    /// Calls seen.
    int calls = 0;
    /// Whether the write went through.
    bool written = false;
    /// The size read back.
    std::optional<Bytes> seen;
};

// uses-cert: stamp GOLD 9432-3F68-C1D0-438D
TEST(MountedHookRunner, RunsOnceAndOnlyOnAMountedVolume)
{
    Rig rig;
    rig.publish(storage::FsState::Starting);
    CountingHook hook;
    storage::MountedHookRunner runner{
        rig.access, hook, {.writer = rig.writer, .reader = rig.reader}};
    runner.tick(core::Instant<core::ms>{core::Delay<core::ms>{0}});
    EXPECT_EQ(hook.calls, 0);
    rig.publish(storage::FsState::Mounted);
    runner.tick(core::Instant<core::ms>{core::Delay<core::ms>{0}});
    runner.tick(core::Instant<core::ms>{core::Delay<core::ms>{0}});
    EXPECT_EQ(hook.calls, 1);
    EXPECT_TRUE(hook.written);
    EXPECT_EQ(hook.seen, bytesOf(kSmallBlock));
}

// uses-cert: stamp GOLD 11DF-2146-19A2-9FC7
TEST(FlashIoIdentity, AnswersWhatTheTransportReads)
{
    FakeFlashIo io;
    storage::FlashIoIdentity identity{io};
    EXPECT_EQ(identity.readId().value(), io.results.identity.value());
    io.results.identity = std::unexpected{platform::PlatformError::Busy};
    EXPECT_EQ(identity.readId().error(), platform::PlatformError::Busy);
}

}  // namespace
