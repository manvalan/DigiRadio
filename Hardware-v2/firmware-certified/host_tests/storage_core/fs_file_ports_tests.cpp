// uses-cert: stamp-file GOLD 264B-9E8C-9637-4B88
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
// uses-cert: stamp GOLD 1973-286B-0E6A-E561
Bytes bytesOf(std::size_t count)
{
    return Bytes{static_cast<std::int64_t>(count)};
}

/// Bytes that differ from one place to the next.
// uses-cert: stamp GOLD BD99-FD5E-6E34-7F16
Content pattern(std::size_t count)
{
    Content data(count);
    std::iota(data.begin(), data.end(), std::uint8_t{1});
    return data;
}

/// The name of the image of the radio chip.
// uses-cert: stamp GOLD 1BEA-247A-E2EC-33F8
FileName imageName()
{
    return FileName::make("si4684.img").value();
}

/// Reader and writer over fakes, on a mounted volume.
// uses-cert: stamp GOLD DB99-2C60-BC1A-4DAF
struct Rig {
    /// Publishes a mounted volume with room.
    // uses-cert: stamp GOLD C633-2452-9158-0364
    Rig()
    {
        volume.usageResult =
            storage::FsUsage::make(kVolumeTotal, kVolumeUsed).value();
        publish(storage::FsState::Mounted);
    }

    /// Publishes a phase of the volume.
    // uses-cert: stamp GOLD D125-4843-7BE0-19AE
    void publish(storage::FsState state)
    {
        storage::FsSnapshot now;
        now.state = state;
        access.box().publish(now);
    }

    /// Writes data in blocks of the given size and commits it.
    // uses-cert: stamp GOLD D6DF-310C-B1FA-F5CA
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
    // uses-cert: stamp GOLD 6F69-DC16-C148-50C0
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

// uses-cert: stamp GOLD 264A-07DD-7FA4-B96B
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

// uses-cert: stamp GOLD 9CCF-B8BD-141C-0D3F
TEST(FsFilePorts, StreamsAndReadsInLargeBlocks)
{
    Rig rig;
    const Content data = pattern(kStreamBytes);
    ASSERT_TRUE(rig.stream(data, kLargeBlock));
    EXPECT_EQ(rig.readBack(kLargeBlock), data);
}

// uses-cert: stamp GOLD B0BB-90D4-E56C-164D
TEST(FsFilePorts, AMissingFileHasNoSize)
{
    Rig rig;
    EXPECT_EQ(rig.reader.size(imageName()).value(), std::nullopt);
}

// uses-cert: stamp GOLD 0BD1-8624-E453-772A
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

// uses-cert: stamp GOLD 6796-E37C-F3F2-BE47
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

// uses-cert: stamp GOLD 45DD-E477-C7E6-CD79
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

// uses-cert: stamp GOLD E0B1-4534-E3B3-1F4B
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
    // Refused on the count alone, before the sync and the read-back.
    EXPECT_EQ(rig.temp.syncs, 0);
}

// uses-cert: stamp GOLD 16DD-6E7F-2F74-5F4C
TEST(FsFilePorts, AShortReadBackKeepsTheOldFile)
{
    Rig rig;
    const Content old = pattern(kSmallBlock);
    rig.io.files["si4684.img"] = old;
    rig.temp.faults.shortBy = 1;
    EXPECT_EQ(rig.stream(pattern(kStreamBytes), kLargeBlock).error(),
              FsFileError::VerifyFailed);
    EXPECT_EQ(rig.io.files.at("si4684.img"), old);
    EXPECT_EQ(rig.temp.aborts, 1);
}

// uses-cert: stamp GOLD 9A18-9D32-7F99-CE52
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

// uses-cert: stamp GOLD 50CD-0AE6-E3C3-BFAB
TEST(FsFilePorts, RefusesAFileWithoutRoom)
{
    Rig rig;
    rig.volume.usageResult =
        storage::FsUsage::make(kTinyTotal, kTinyUsed).value();
    EXPECT_EQ(rig.writer.begin(imageName(), bytesOf(kStreamBytes)).error(),
              FsFileError::Full);
}

// uses-cert: stamp GOLD 4485-0300-35F8-1E1C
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
// uses-cert: stamp GOLD F40E-FDD5-F5B3-9B4B
class CountingHook final : public storage::IMountedHook {
public:
    /// Writes a small image and reads its size back.
    // uses-cert: stamp GOLD 8BE9-085B-CD44-B269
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

// uses-cert: stamp GOLD A28F-11F6-EE6A-9727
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

// uses-cert: stamp GOLD 27E5-A1AB-C65D-2B42
TEST(FlashIoIdentity, AnswersWhatTheTransportReads)
{
    FakeFlashIo io;
    storage::FlashIoIdentity identity{io};
    EXPECT_EQ(identity.readId().value(), io.results.identity.value());
    io.results.identity = std::unexpected{platform::PlatformError::Busy};
    EXPECT_EQ(identity.readId().error(), platform::PlatformError::Busy);
}

}  // namespace
