// uses-cert: stamp-file GOLD 6CC6-C738-3A3B-D936
/// @file
/// Host tests of the whole-file store: names, limits, atomic replacement.

#include <string>

#include <gtest/gtest.h>

#include "fake_file_io.hpp"
#include "fake_fs_volume.hpp"
#include "file_store_test_constants.hpp"
#include "storage/file_store.hpp"

namespace {

using storage::FileName;
using storage::FsFileError;
using storage::ReplaceOutcome;
using storage_test::Content;

/// A mounted fake volume, its files and the store over them.
// uses-cert: stamp GOLD 1C86-5BC2-8093-1485
struct Rig {
    // uses-cert: stamp GOLD 34E5-BB7D-4A28-8D3C
    Rig()
    {
        volume.usageResult = storage::FsUsage::make(
            storage_test::kVolumeTotal, storage_test::kVolumeUsed).value();
    }

    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage::FileStore store{io, volume};
};

// uses-cert: stamp GOLD AB94-A8BF-3312-E416
FileName named(const std::string& text)
{
    return FileName::make(text).value();
}

// uses-cert: stamp GOLD 7A5C-61D8-7BE0-BAB0
Content filled(std::size_t size)
{
    return Content(size, storage_test::kFill);
}

// uses-cert: stamp GOLD 8318-5808-D2CA-91D3
TEST(FileNames, TakesLowerCaseDigitsDotsAndDashes)
{
    EXPECT_TRUE(FileName::make("slide_0-a.jpg"));
    EXPECT_TRUE(FileName::make(std::string(storage_test::kLongestName, 'a')));
}

// uses-cert: stamp GOLD AD9A-834D-FF4D-74E6
TEST(FileNames, RefusesWhatCouldEscapeOrCollide)
{
    for (const std::string& bad :
         {std::string{}, std::string{".."}, std::string{".hidden"},
          std::string{"a/b"}, std::string{"A.png"}, std::string{"a b"},
          std::string{"x.tmp"},
          std::string(storage_test::kLongestName + 1, 'a')}) {
        EXPECT_EQ(FileName::make(bad).error(), FsFileError::BadName) << bad;
    }
}

// uses-cert: stamp GOLD 6F75-C3CD-F46F-D229
TEST(FileStore, WritesANewFileThroughATemporary)
{
    Rig rig;
    const Content data = filled(storage_test::kSmallFile);
    EXPECT_EQ(rig.store.replace(named("a"), data), ReplaceOutcome::Written);
    EXPECT_EQ(rig.io.files.at("a"), data);
    EXPECT_TRUE(rig.io.temps.empty());
}

// uses-cert: stamp GOLD E37C-10B3-4EFF-6C2F
TEST(FileStore, WritesNothingWhenTheContentIsTheSame)
{
    Rig rig;
    const Content data = filled(storage_test::kTwoBlockFile);
    rig.io.files["a"] = data;
    EXPECT_EQ(rig.store.replace(named("a"), data), ReplaceOutcome::Unchanged);
    EXPECT_EQ(rig.io.writes, 0);
}

// uses-cert: stamp GOLD AC4C-954C-2F2F-485C
TEST(FileStore, SeesADifferenceInTheLastByte)
{
    Rig rig;
    Content data = filled(storage_test::kTwoBlockFile);
    rig.io.files["a"] = data;
    data.back() = 0;
    EXPECT_EQ(rig.store.replace(named("a"), data), ReplaceOutcome::Written);
    EXPECT_EQ(rig.io.files.at("a"), data);
}

// uses-cert: stamp GOLD D9D4-B975-F7A8-2621
TEST(FileStore, KeepsTheOldFileWhenTheCommitFails)
{
    Rig rig;
    const Content old = filled(storage_test::kSmallFile);
    rig.io.files["a"] = old;
    rig.io.commitResult = std::unexpected{FsFileError::Io};
    EXPECT_EQ(rig.store.replace(named("a"), Content{}).error(),
              FsFileError::Io);
    EXPECT_EQ(rig.io.files.at("a"), old);
}

// uses-cert: stamp GOLD 3B91-61F9-4A1B-32C6
TEST(FileStore, DoesNotCommitAFailedWrite)
{
    Rig rig;
    rig.io.writeResult = std::unexpected{FsFileError::Io};
    EXPECT_EQ(rig.store.replace(named("a"), Content{}).error(),
              FsFileError::Io);
    EXPECT_TRUE(rig.io.files.empty());
}

// uses-cert: stamp GOLD 621F-CCD3-E160-3B21
TEST(FileStore, RefusesAFileThatIsTooLarge)
{
    Rig rig;
    EXPECT_EQ(rig.store
                  .replace(named("a"),
                           filled(storage_test::kLargestFile + 1))
                  .error(),
              FsFileError::TooLarge);
    EXPECT_TRUE(rig.store.replace(named("a"),
                                  filled(storage_test::kLargestFile)));
}

// uses-cert: stamp GOLD D6D7-72E8-093C-20BB
TEST(FileStore, RefusesAFileBeyondTheLastSlot)
{
    Rig rig;
    for (std::size_t i = 0; i < storage_test::kMostFiles; ++i) {
        rig.io.files["f" + std::to_string(i)] = {};
    }
    EXPECT_EQ(rig.store.replace(named("new"), Content{}).error(),
              FsFileError::Full);
    EXPECT_TRUE(rig.store.replace(named("f0"),
                                  filled(storage_test::kSmallFile)));
}

// uses-cert: stamp GOLD 1639-73DA-C834-648F
TEST(FileStore, KeepsTwiceTheFileSizeFree)
{
    Rig rig;
    rig.volume.usageResult = storage::FsUsage::make(
        storage_test::kVolumeTotal, storage_test::kVolumeNearlyFull).value();
    EXPECT_EQ(
        rig.store.replace(named("a"), filled(storage_test::kSmallFile))
            .error(),
        FsFileError::Full);
    EXPECT_EQ(rig.io.writes, 0);
}

// uses-cert: stamp GOLD A479-5FF2-671C-A3A9
TEST(FileStore, TouchesNothingWithoutAVolume)
{
    Rig rig;
    rig.volume.usageResult =
        std::unexpected{platform::PlatformError::NotPowered};
    Content out(storage_test::kSmallFile);
    EXPECT_EQ(rig.store.replace(named("a"), out).error(),
              FsFileError::NotMounted);
    EXPECT_EQ(rig.store.read(named("a"), out).error(),
              FsFileError::NotMounted);
    EXPECT_EQ(rig.store.remove(named("a")).error(), FsFileError::NotMounted);
    EXPECT_EQ(rig.io.writes, 0);
}

// uses-cert: stamp GOLD B172-EBC7-380B-F217
TEST(FileStore, ReadsAWholeFileIntoTheBuffer)
{
    Rig rig;
    rig.io.files["a"] = filled(storage_test::kSmallFile);
    Content out(storage_test::kTwoBlockFile);
    const auto got = rig.store.read(named("a"), out);
    EXPECT_EQ(got.value().value(), storage_test::kSmallFile);
    out.resize(storage_test::kSmallFile);
    EXPECT_EQ(out, rig.io.files.at("a"));
}

// uses-cert: stamp GOLD 1ED0-CDC7-06A1-B529
TEST(FileStore, SaysWhyItCannotRead)
{
    Rig rig;
    rig.io.files["a"] = filled(storage_test::kTwoBlockFile);
    Content out(storage_test::kSmallFile);
    EXPECT_EQ(rig.store.read(named("b"), out).error(), FsFileError::NotFound);
    EXPECT_EQ(rig.store.read(named("a"), out).error(),
              FsFileError::BufferTooSmall);
}

// uses-cert: stamp GOLD E4AC-8CDD-3F26-A8E6
TEST(FileStore, RemovesAFile)
{
    Rig rig;
    rig.io.files["a"] = {};
    EXPECT_TRUE(rig.store.remove(named("a")));
    EXPECT_TRUE(rig.io.files.empty());
}

}  // namespace
