// uses-cert: stamp-file GOLD D0D4-24B6-9696-94AC
/// @file
/// Host tests of the image file on U3 and of its first fill.

#include <gtest/gtest.h>

#include <array>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../boot_core/fake_update_power.hpp"
#include "../radio_core/fake_flash_reader.hpp"
#include "fake_files.hpp"
#include "core/crc32.hpp"
#include "radio/chosen_images.hpp"
#include "radio/image_store_constants.hpp"
#include "radio_shell/image_mirror.hpp"
#include "radio_shell/u3_image_constants.hpp"
#include "radio_shell/u3_image_file.hpp"

namespace {

using radio::FallbackReason;
using radio_shell::MirrorOutcome;
using radio_shell_test::FsFileError;

/// The internal store, the files of the volume and the mirror.
// uses-cert: stamp GOLD 40F2-6381-6059-179D
struct MirrorRig {
    /// The internal store, valid.
    radio_test::FakeFlashReader internal;
    /// The files.
    radio_shell_test::FakeFiles files;
    /// The power, read as an update reads it; Enough until set.
    fakes::FakeUpdatePower power;
    /// The unit under test.
    radio_shell::ImageMirror mirror{internal, power};
    /// The file on U3, read through the files.
    radio_shell::U3ImageFile u3{files};

    /// One run of the mirror.
    // uses-cert: stamp GOLD 199E-5FD8-1CF8-0875
    MirrorOutcome run() { return mirror.run(files, files); }

    /// The bytes of the image file.
    // uses-cert: stamp GOLD 4EF3-BA0C-CD0E-FEF1
    [[nodiscard]] std::vector<std::uint8_t>& file()
    {
        return files.files[radio_shell::kU3ImageFileName];
    }

    /// The first bytes of the internal store.
    // uses-cert: stamp GOLD 9C8E-39B5-E230-654F
    [[nodiscard]] std::vector<std::uint8_t> internalBytes(std::size_t n) const
    {
        std::vector<std::uint8_t> bytes(n);
        static_cast<void>(internal.read(
            radio::StoreOffset{radio_shell_test::FakeFiles::bytesOf(0)},
            bytes));
        return bytes;
    }
};

/// The end of the last synthetic image, that of the FM image.
constexpr std::size_t kStoreEnd =
    radio_test::kImageOffsets[2] + radio_test::kImageSizes[2];

/// The valid store, whose read at one offset comes back one byte short:
/// an offset in the header sector that only a copy reads.
// uses-cert: stamp GOLD 0ABD-3AF1-ED0A-C29C
class ShortReadingStore final : public radio_test::FakeFlashReader {
public:
    // uses-cert: stamp GOLD F12E-BB16-AA88-EB54
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::StoreOffset offset,
        std::span<std::uint8_t> out) const override
    {
        const auto got = FakeFlashReader::read(offset, out);
        if (got && offset.fromOrigin().value() == kShortAt) {
            return *got - 1;
        }
        return got;
    }

    /// Where the read is short.
    static constexpr std::size_t kShortAt =
        radio_shell::kMirrorBlockBytes * 2;
};

/// Byte k of synthetic image i, as in the fake store.
// uses-cert: stamp GOLD A694-0C54-012E-F475
std::uint8_t patternByte(std::size_t image, std::size_t k)
{
    return static_cast<std::uint8_t>(k * radio_test::kPatternStep + image);
}

/// Writes a little-endian word of the header.
// uses-cert: stamp GOLD 1A44-6F18-6A22-7349
void putWord(std::vector<std::uint8_t>& bytes, std::size_t at,
             std::uint32_t value)
{
    for (std::size_t i = 0; i < radio::kWordBytes; ++i) {
        bytes[at + i] = static_cast<std::uint8_t>(value >> (CHAR_BIT * i));
    }
}

/// A valid store whose entries are not in the order of their offsets: the
/// DAB image lies after the FM one, so the last entry does not end last.
// uses-cert: stamp GOLD 7A56-A023-F744-69C8
class SwappedStore final : public radio::IFlashReader {
public:
    /// The patch where the fake store has it, then FM, then DAB.
    // uses-cert: stamp GOLD E6D6-15CC-6B74-2209
    SwappedStore()
        : bytes_(radio_test::kImageOffsets[2] + radio_test::kImageSizes[1])
    {
        std::ranges::copy(radio_test::kLegacyHeader, bytes_.begin());
        place(0, radio_test::kImageOffsets[0]);
        place(1, radio_test::kImageOffsets[2]);
        place(2, radio_test::kImageOffsets[1]);
        putWord(bytes_, radio::kStoreHeaderCrcAt,
                core::crc32(std::span(bytes_).first(radio::kStoreHeaderCrcAt)));
    }

    // uses-cert: stamp GOLD 1DEE-C351-5C94-3C4A
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::StoreOffset offset,
        std::span<std::uint8_t> out) const override
    {
        const auto from = std::min(
            static_cast<std::size_t>(offset.fromOrigin().value()),
            bytes_.size());
        const std::size_t count = std::min(out.size(), bytes_.size() - from);
        std::ranges::copy(std::span(bytes_).subspan(from, count),
                          out.begin());
        return count;
    }

    /// Every byte of the store.
    // uses-cert: stamp GOLD 0400-4A1B-59DC-FD5A
    [[nodiscard]] const std::vector<std::uint8_t>& bytes() const
    {
        return bytes_;
    }

private:
    /// Writes image i at an offset and its entry in the header.
    // uses-cert: stamp GOLD BFA8-E1E6-CD8D-8F22
    void place(std::size_t image, std::uint32_t offset)
    {
        const std::size_t size = radio_test::kImageSizes[image];
        for (std::size_t k = 0; k < size; ++k) {
            bytes_[offset + k] = patternByte(image, k);
        }
        const std::size_t entry =
            radio::kStoreEntriesAt + image * radio::kStoreEntryBytes;
        putWord(bytes_, entry, offset);
        putWord(bytes_, entry + radio::kEntryCrcAt,
                core::crc32(std::span(bytes_).subspan(offset, size)));
    }

    std::vector<std::uint8_t> bytes_;
};

}  // namespace

/// A missing file is written with the bytes of the store up to its end.
// uses-cert: stamp GOLD 5E07-8C7A-BF0C-6977
TEST(ImageMirror, CopiesTheInternalStoreIntoAMissingFile)
{
    MirrorRig rig;
    EXPECT_EQ(rig.run(), MirrorOutcome::Copied);
    EXPECT_EQ(rig.file(), rig.internalBytes(kStoreEnd));
}

/// The filesystem runs the mirror through its hook, and the outcome stays.
// uses-cert: stamp GOLD 0B17-5DA5-FA1F-BADE
TEST(ImageMirror, KeepsTheOutcomeOfItsHook)
{
    MirrorRig rig;
    EXPECT_EQ(rig.mirror.outcome(), MirrorOutcome::Pending);
    storage::IMountedHook& hook = rig.mirror;
    hook.afterMount(rig.files, rig.files);
    EXPECT_EQ(rig.mirror.outcome(), MirrorOutcome::Copied);
    EXPECT_EQ(rig.file(), rig.internalBytes(kStoreEnd));
}

/// A file that holds the store is left alone.
// uses-cert: stamp GOLD 5D58-7DC3-5306-AAE6
TEST(ImageMirror, LeavesAFileThatIsAlreadyThere)
{
    MirrorRig rig;
    ASSERT_EQ(rig.run(), MirrorOutcome::Copied);
    EXPECT_EQ(rig.run(), MirrorOutcome::AlreadyThere);
    EXPECT_EQ(rig.files.begins, 1);
}

/// A file with another header is written again.
// uses-cert: stamp GOLD 93EF-6A1E-BA86-D4FC
TEST(ImageMirror, ReplacesAFileWithAnotherHeader)
{
    MirrorRig rig;
    ASSERT_EQ(rig.run(), MirrorOutcome::Copied);
    rig.file().front() ^= 1;
    EXPECT_EQ(rig.run(), MirrorOutcome::Copied);
    EXPECT_EQ(rig.file(), rig.internalBytes(kStoreEnd));
}

/// A file cut short is written again.
// uses-cert: stamp GOLD 4B72-4631-48FC-0651
TEST(ImageMirror, ReplacesAShortFile)
{
    MirrorRig rig;
    ASSERT_EQ(rig.run(), MirrorOutcome::Copied);
    rig.file().pop_back();
    EXPECT_EQ(rig.run(), MirrorOutcome::Copied);
    EXPECT_EQ(rig.file().size(), kStoreEnd);
}

/// An internal store that is not valid is never copied.
// uses-cert: stamp GOLD 2497-9CB9-0FE1-E0EB
TEST(ImageMirror, CopiesNothingFromABrokenStore)
{
    MirrorRig rig;
    rig.internal.flip(radio_test::kImageOffsets[1]);
    EXPECT_EQ(rig.run(), MirrorOutcome::NoSource);
    EXPECT_EQ(rig.files.begins, 0);
}

/// Without a volume nothing is written.
// uses-cert: stamp GOLD 8078-3FA1-AF58-243F
TEST(ImageMirror, WritesNothingWithoutAVolume)
{
    MirrorRig rig;
    rig.files.fail.size = FsFileError::NotMounted;
    EXPECT_EQ(rig.run(), MirrorOutcome::NotMounted);
    EXPECT_EQ(rig.files.begins, 0);
}

/// During an update the writer refuses, and the mirror says so.
// uses-cert: stamp GOLD FB7F-546C-AB3A-FE61
TEST(ImageMirror, WritesNothingDuringAnUpdate)
{
    MirrorRig rig;
    rig.files.fail.begin = FsFileError::OtaRunning;
    EXPECT_EQ(rig.run(), MirrorOutcome::OtaRunning);
    EXPECT_TRUE(rig.files.files.empty());
    EXPECT_EQ(rig.files.aborts, 1);
}

/// On a low battery nothing is read or written, and the mirror says so.
// uses-cert: stamp GOLD E399-78F0-F20E-BEB8
TEST(ImageMirror, WritesNothingOnALowBattery)
{
    MirrorRig rig;
    rig.power.set(boot::UpdatePower::TooLow);
    EXPECT_EQ(rig.run(), MirrorOutcome::BatteryLow);
    EXPECT_EQ(rig.files.begins, 0);
    EXPECT_TRUE(rig.files.files.empty());
}

/// Once the battery is no longer low, the next boot copies.
// uses-cert: stamp GOLD E744-4B09-E195-225C
TEST(ImageMirror, CopiesOnceTheBatteryIsNoLongerLow)
{
    MirrorRig rig;
    rig.power.set(boot::UpdatePower::TooLow);
    ASSERT_EQ(rig.run(), MirrorOutcome::BatteryLow);
    rig.power.set(boot::UpdatePower::Enough);
    EXPECT_EQ(rig.run(), MirrorOutcome::Copied);
}

/// The outcome is read through the port of the health.
// uses-cert: stamp GOLD 3A09-CDE6-4FBA-0959
TEST(ImageMirror, ReportsItsOutcomeToTheHealth)
{
    MirrorRig rig;
    rig.files.fail.size = FsFileError::NotMounted;
    storage::IMountedHook& hook = rig.mirror;
    hook.afterMount(rig.files, rig.files);
    const radio::IMirrorReport& report = rig.mirror;
    EXPECT_EQ(report.outcome(), MirrorOutcome::NotMounted);
}

/// A copy that does not read back keeps the old file.
// uses-cert: stamp GOLD 1FAA-2DCA-18D4-1036
TEST(ImageMirror, KeepsTheOldFileWhenTheCopyDoesNotReadBack)
{
    MirrorRig rig;
    rig.file() = {1, 2};
    rig.files.fail.commit = FsFileError::VerifyFailed;
    EXPECT_EQ(rig.run(), MirrorOutcome::Failed);
    EXPECT_EQ(rig.file(), (std::vector<std::uint8_t>{1, 2}));
    EXPECT_EQ(rig.files.aborts, 1);
}

/// The copied file is a valid store for the boot.
// uses-cert: stamp GOLD 96E2-B57F-AEC7-E578
TEST(ImageMirror, MakesAFileTheBootCanUse)
{
    MirrorRig rig;
    ASSERT_EQ(rig.run(), MirrorOutcome::Copied);
    radio::ChosenImages chosen({rig.internal, rig.u3},
                               radio::SourcePriority::U3First);
    const radio::ImagesReport& report = chosen.choose();
    EXPECT_EQ(report.source, radio::SourceChoice::u3());
    EXPECT_EQ(report.store.state, radio::StoreState::Valid);
}

/// The file reads at the offsets of the store.
// uses-cert: stamp GOLD 668F-08BD-1D95-54E2
TEST(U3ImageFile, ReadsAtTheOffsetsOfTheStore)
{
    MirrorRig rig;
    rig.file() = {0, 1, 2};
    std::array<std::uint8_t, 2> out{};
    const auto read = rig.u3.read(
        radio::StoreOffset{radio_shell_test::FakeFiles::bytesOf(1)}, out);
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(*read, 2U);
    EXPECT_EQ(out, (std::array<std::uint8_t, 2>{1, 2}));
}

/// A failed read stops the boot as a bus failure.
// uses-cert: stamp GOLD 7A43-0074-82D5-E889
TEST(U3ImageFile, ReportsAFailedReadAsABusFailure)
{
    MirrorRig rig;
    rig.file() = {1};
    rig.files.fail.read = FsFileError::Io;
    std::array<std::uint8_t, 1> out{};
    const auto read = rig.u3.read(
        radio::StoreOffset{radio_shell_test::FakeFiles::bytesOf(0)}, out);
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), radio::RadioError::Bus);
}

/// Why the file cannot be used, from its size.
// uses-cert: stamp GOLD F3DE-C4BD-25CF-10E3
TEST(U3ImageFile, SaysWhyItCannotBeUsed)
{
    MirrorRig rig;
    EXPECT_EQ(rig.u3.unavailability(), FallbackReason::FileMissing);
    rig.file() = {1};
    EXPECT_EQ(rig.u3.unavailability(), std::nullopt);
    rig.files.fail.size = FsFileError::NotMounted;
    EXPECT_EQ(rig.u3.unavailability(), FallbackReason::NotMounted);
    rig.files.fail.size = FsFileError::Io;
    EXPECT_EQ(rig.u3.unavailability(), FallbackReason::ReadFailed);
}

/// A short read of the store fails the copy and leaves no file.
// uses-cert: stamp GOLD C173-1357-F83E-6A12
TEST(ImageMirror, FailsOnAShortReadOfTheStore)
{
    const ShortReadingStore internal;
    radio_shell_test::FakeFiles files;
    const fakes::FakeUpdatePower power;
    const radio_shell::ImageMirror mirror{internal, power};
    EXPECT_EQ(mirror.run(files, files), MirrorOutcome::Failed);
    EXPECT_EQ(files.aborts, 1);
    EXPECT_TRUE(files.files.empty());
}

/// The copy runs to the end of the image that ends last, whatever the
/// order of the entries.
// uses-cert: stamp GOLD 1E46-CC4D-D523-2793
TEST(ImageMirror, CopiesUpToTheImageThatEndsLast)
{
    const SwappedStore internal;
    radio_shell_test::FakeFiles files;
    const fakes::FakeUpdatePower power;
    const radio_shell::ImageMirror mirror{internal, power};
    ASSERT_EQ(mirror.run(files, files), MirrorOutcome::Copied);
    EXPECT_EQ(files.files[radio_shell::kU3ImageFileName], internal.bytes());
}

