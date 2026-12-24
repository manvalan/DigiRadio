// uses-cert: stamp-file GOLD BA24-2C29-F87E-0324
/// @file
/// Host tests of the image file on U3 and of its first fill.

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <vector>

#include "../radio_core/fake_flash_reader.hpp"
#include "fake_files.hpp"
#include "radio/chosen_images.hpp"
#include "radio_shell/absent_u3_store.hpp"
#include "radio_shell/image_mirror.hpp"
#include "radio_shell/u3_image_constants.hpp"
#include "radio_shell/u3_image_file.hpp"

namespace {

using radio::FallbackReason;
using radio_shell::MirrorOutcome;
using radio_shell_test::FsFileError;

/// The internal store, the files of the volume and the mirror.
// uses-cert: stamp GOLD EADF-70EE-BF79-764C
struct MirrorRig {
    /// The internal store, valid.
    radio_test::FakeFlashReader internal;
    /// The files.
    radio_shell_test::FakeFiles files;
    /// The unit under test.
    radio_shell::ImageMirror mirror{internal};
    /// The file on U3, read through the files.
    radio_shell::U3ImageFile u3{files};

    /// One run of the mirror.
    // uses-cert: stamp GOLD 164B-7158-9CF1-706B
    MirrorOutcome run() { return mirror.run(files, files); }

    /// The bytes of the image file.
    // uses-cert: stamp GOLD 0CCC-63CA-AF4A-D817
    [[nodiscard]] std::vector<std::uint8_t>& file()
    {
        return files.files[radio_shell::kU3ImageFileName];
    }

    /// The first bytes of the internal store.
    // uses-cert: stamp GOLD 3DD1-6360-F2C8-AF67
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

}  // namespace

/// A missing file is written with the bytes of the store up to its end.
// uses-cert: stamp GOLD 366A-3754-9181-81CC
TEST(ImageMirror, CopiesTheInternalStoreIntoAMissingFile)
{
    MirrorRig rig;
    EXPECT_EQ(rig.run(), MirrorOutcome::Copied);
    EXPECT_EQ(rig.file(), rig.internalBytes(kStoreEnd));
}

/// A file that holds the store is left alone.
// uses-cert: stamp GOLD 471D-6B3C-1A80-1C3D
TEST(ImageMirror, LeavesAFileThatIsAlreadyThere)
{
    MirrorRig rig;
    ASSERT_EQ(rig.run(), MirrorOutcome::Copied);
    EXPECT_EQ(rig.run(), MirrorOutcome::AlreadyThere);
    EXPECT_EQ(rig.files.begins, 1);
}

/// A file with another header is written again.
// uses-cert: stamp GOLD 4D71-A69F-4EE9-C8DE
TEST(ImageMirror, ReplacesAFileWithAnotherHeader)
{
    MirrorRig rig;
    ASSERT_EQ(rig.run(), MirrorOutcome::Copied);
    rig.file().front() ^= 1;
    EXPECT_EQ(rig.run(), MirrorOutcome::Copied);
    EXPECT_EQ(rig.file(), rig.internalBytes(kStoreEnd));
}

/// A file cut short is written again.
// uses-cert: stamp GOLD C05E-B8A9-D023-477B
TEST(ImageMirror, ReplacesAShortFile)
{
    MirrorRig rig;
    ASSERT_EQ(rig.run(), MirrorOutcome::Copied);
    rig.file().pop_back();
    EXPECT_EQ(rig.run(), MirrorOutcome::Copied);
    EXPECT_EQ(rig.file().size(), kStoreEnd);
}

/// An internal store that is not valid is never copied.
// uses-cert: stamp GOLD 944B-299C-F179-1D5A
TEST(ImageMirror, CopiesNothingFromABrokenStore)
{
    MirrorRig rig;
    rig.internal.flip(radio_test::kImageOffsets[1]);
    EXPECT_EQ(rig.run(), MirrorOutcome::NoSource);
    EXPECT_EQ(rig.files.begins, 0);
}

/// Without a volume nothing is written.
// uses-cert: stamp GOLD 05F1-5059-0775-F78A
TEST(ImageMirror, WritesNothingWithoutAVolume)
{
    MirrorRig rig;
    rig.files.fail.size = FsFileError::NotMounted;
    EXPECT_EQ(rig.run(), MirrorOutcome::NotMounted);
    EXPECT_EQ(rig.files.begins, 0);
}

/// During an update the writer refuses, and the mirror says so.
// uses-cert: stamp GOLD 836C-382E-3149-1170
TEST(ImageMirror, WritesNothingDuringAnUpdate)
{
    MirrorRig rig;
    rig.files.fail.begin = FsFileError::OtaRunning;
    EXPECT_EQ(rig.run(), MirrorOutcome::OtaRunning);
    EXPECT_TRUE(rig.files.files.empty());
    EXPECT_EQ(rig.files.aborts, 1);
}

/// A copy that does not read back keeps the old file.
// uses-cert: stamp GOLD BA28-EAD1-4750-0541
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
// uses-cert: stamp GOLD 38BB-E7F5-996B-C1F3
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
// uses-cert: stamp GOLD 000A-EE73-B78E-6923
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
// uses-cert: stamp GOLD D3ED-A38F-BAC3-CC98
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
// uses-cert: stamp GOLD 5670-07A7-FAF9-F171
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

/// An image without the filesystem never reads U3.
// uses-cert: stamp GOLD 647C-1991-5474-FFB3
TEST(AbsentU3Store, IsNeverMounted)
{
    const radio_shell::AbsentU3Store u3;
    std::array<std::uint8_t, 1> out{};
    EXPECT_EQ(u3.unavailability(), FallbackReason::NotMounted);
    EXPECT_FALSE(
        u3.read(radio::StoreOffset{radio_shell_test::FakeFiles::bytesOf(0)},
                out)
            .has_value());
}
