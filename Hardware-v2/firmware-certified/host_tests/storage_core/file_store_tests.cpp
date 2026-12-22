// uses-cert: stamp-file GOLD 75FB-4271-EAF6-104C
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
// uses-cert: stamp GOLD A754-18D6-7D97-15C2
struct Rig {
    // uses-cert: stamp GOLD 2AFD-AF64-CFF1-3E8B
    Rig()
    {
        volume.usageResult = storage::FsUsage::make(
            storage_test::kVolumeTotal, storage_test::kVolumeUsed).value();
    }

    storage_test::FakeFsVolume volume;
    storage_test::FakeFileIo io;
    storage::FileStore store{io, volume};
};

// uses-cert: stamp GOLD FADC-7E57-90A4-1B59
FileName named(const std::string& text)
{
    return FileName::make(text).value();
}

// uses-cert: stamp GOLD FC54-6516-66FB-8B1B
Content filled(std::size_t size)
{
    return Content(size, storage_test::kFill);
}

// uses-cert: stamp GOLD 1C37-F8E3-7356-446C
TEST(FileNames, TakesLowerCaseDigitsDotsAndDashes)
{
    EXPECT_TRUE(FileName::make("slide_0-a.jpg"));
    EXPECT_TRUE(FileName::make(std::string(storage_test::kLongestName, 'a')));
}

// uses-cert: stamp GOLD 010F-92A2-CE04-555B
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

// uses-cert: stamp GOLD 3246-33DF-3295-B5E0
TEST(FileStore, WritesANewFileThroughATemporary)
{
    Rig rig;
    const Content data = filled(storage_test::kSmallFile);
    EXPECT_EQ(rig.store.replace(named("a"), data), ReplaceOutcome::Written);
    EXPECT_EQ(rig.io.files.at("a"), data);
    EXPECT_TRUE(rig.io.temps.empty());
}

// uses-cert: stamp GOLD 3888-25A5-2B53-64C1
TEST(FileStore, WritesNothingWhenTheContentIsTheSame)
{
    Rig rig;
    const Content data = filled(storage_test::kTwoBlockFile);
    rig.io.files["a"] = data;
    EXPECT_EQ(rig.store.replace(named("a"), data), ReplaceOutcome::Unchanged);
    EXPECT_EQ(rig.io.writes, 0);
}

// uses-cert: stamp GOLD 7276-F19A-EA7F-0467
TEST(FileStore, SeesADifferenceInTheLastByte)
{
    Rig rig;
    Content data = filled(storage_test::kTwoBlockFile);
    rig.io.files["a"] = data;
    data.back() = 0;
    EXPECT_EQ(rig.store.replace(named("a"), data), ReplaceOutcome::Written);
    EXPECT_EQ(rig.io.files.at("a"), data);
}

// uses-cert: stamp GOLD 7A4E-66D3-5B85-8F58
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

// uses-cert: stamp GOLD 17A1-9B19-640B-6753
TEST(FileStore, DoesNotCommitAFailedWrite)
{
    Rig rig;
    rig.io.writeResult = std::unexpected{FsFileError::Io};
    EXPECT_EQ(rig.store.replace(named("a"), Content{}).error(),
              FsFileError::Io);
    EXPECT_TRUE(rig.io.files.empty());
}

// uses-cert: stamp GOLD 3695-18D7-4E55-CAB7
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

// uses-cert: stamp GOLD 86E1-1C9D-118E-1112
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

// uses-cert: stamp GOLD E639-4361-36D0-EE43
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

// uses-cert: stamp GOLD FA7B-6BFC-847F-4BBA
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

// uses-cert: stamp GOLD 846A-2955-AE92-1570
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

// uses-cert: stamp GOLD 1228-05C4-5CFB-46D6
TEST(FileStore, SaysWhyItCannotRead)
{
    Rig rig;
    rig.io.files["a"] = filled(storage_test::kTwoBlockFile);
    Content out(storage_test::kSmallFile);
    EXPECT_EQ(rig.store.read(named("b"), out).error(), FsFileError::NotFound);
    EXPECT_EQ(rig.store.read(named("a"), out).error(),
              FsFileError::BufferTooSmall);
}

// uses-cert: stamp GOLD E189-1806-9FAD-0A98
TEST(FileStore, RemovesAFile)
{
    Rig rig;
    rig.io.files["a"] = {};
    EXPECT_TRUE(rig.store.remove(named("a")));
    EXPECT_TRUE(rig.io.files.empty());
}

}  // namespace
