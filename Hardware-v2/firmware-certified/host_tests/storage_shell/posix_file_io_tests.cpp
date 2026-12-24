// uses-cert: stamp-file GOLD 32EC-ACBB-3EA0-C473
/// @file
/// Host tests of the file adapter on a temporary directory.

#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "storage_shell/posix_file_io.hpp"
#include "storage_shell/posix_temp_file.hpp"

namespace {

using storage::FileName;
using storage::FsFileError;
using Content = std::vector<std::uint8_t>;
using Bytes = core::Size<core::bytes>;

const Content kOld{1, 2, 1, 2, 1};
const Content kNew{2, 2, 2};
const Content kTail{1, 1};

/// A temporary directory with the adapter over a subdirectory of it.
// uses-cert: stamp GOLD EB60-798D-A326-E49E
class PosixFileIoTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD AD0E-482F-92A7-9C1D
    PosixFileIoTest()
        : base_{makeBase()}, io{base_ + "/slides"}, temp{base_ + "/slides"}
    {
    }

    // uses-cert: stamp GOLD C071-3177-1DF2-2FE1
    ~PosixFileIoTest() override { std::filesystem::remove_all(base_); }

    // uses-cert: stamp GOLD 1005-4D5E-5CF9-7D04
    static std::string makeBase()
    {
        std::string pattern = ::testing::TempDir() + "fsioXXXXXX";
        return ::mkdtemp(pattern.data());
    }

    // uses-cert: stamp GOLD 8D97-2B4E-5028-B60F
    void store(const FileName& name, const Content& data)
    {
        EXPECT_TRUE(io.writeTemp(name, data));
        EXPECT_TRUE(io.commitTemp(name));
    }

    // uses-cert: stamp GOLD 4C45-ECC0-CD77-4085
    Content contentOf(const FileName& name)
    {
        const auto size = io.size(name).value();
        Content out(static_cast<std::size_t>(size.value().value()));
        EXPECT_TRUE(io.readAt(name, Bytes{0}, out));
        return out;
    }

    std::string base_;
    storage_shell::PosixFileIo io;
    storage_shell::PosixTempFile temp;
    const FileName a = FileName::make("a").value();
};

// uses-cert: stamp GOLD 4291-C84C-1B27-07D4
TEST_F(PosixFileIoTest, AnEmptyVolumeHasNoFilesAndNeedsNoWrite)
{
    EXPECT_EQ(io.fileCount().value().value(), 0U);
    EXPECT_FALSE(io.size(a).value().has_value());
    EXPECT_TRUE(io.removeLeftovers());
    EXPECT_FALSE(std::filesystem::exists(base_ + "/slides"));
}

// uses-cert: stamp GOLD 3B36-B8C6-D088-6C49
TEST_F(PosixFileIoTest, ReplacesAFileOnlyAtTheCommit)
{
    store(a, kOld);
    EXPECT_TRUE(io.writeTemp(a, kNew));
    EXPECT_EQ(contentOf(a), kOld);
    EXPECT_EQ(io.fileCount().value().value(), 1U);
    EXPECT_TRUE(io.commitTemp(a));
    EXPECT_EQ(contentOf(a), kNew);
}

// uses-cert: stamp GOLD 2466-0B1D-ABF5-0FFB
TEST_F(PosixFileIoTest, ReadsFromAnOffset)
{
    store(a, kOld);
    Content out(2);
    EXPECT_EQ(io.readAt(a, Bytes{2}, out).value(), Bytes{2});
    EXPECT_EQ(out, (Content{kOld[2], kOld[1]}));
}

// uses-cert: stamp GOLD AF80-EE2A-506A-6E7B
TEST_F(PosixFileIoTest, RemovesLeftoversAndKeepsTheFiles)
{
    store(a, kOld);
    EXPECT_TRUE(io.writeTemp(FileName::make("b").value(), kNew));
    EXPECT_TRUE(io.removeLeftovers());
    EXPECT_FALSE(std::filesystem::exists(base_ + "/slides/b.tmp"));
    EXPECT_EQ(contentOf(a), kOld);
}

// uses-cert: stamp GOLD 6CE8-C59E-94D3-9426
TEST_F(PosixFileIoTest, SaysWhenAFileIsNotThere)
{
    Content out(2);
    EXPECT_EQ(io.remove(a).error(), FsFileError::NotFound);
    EXPECT_EQ(io.readAt(a, Bytes{0}, out).error(), FsFileError::NotFound);
    EXPECT_EQ(io.commitTemp(a).error(), FsFileError::Io);
    store(a, kOld);
    EXPECT_TRUE(io.remove(a));
    EXPECT_FALSE(io.size(a).value().has_value());
}

// uses-cert: stamp GOLD 4395-6B65-0466-426F
TEST_F(PosixFileIoTest, ReportsARootThatCannotBeADirectory)
{
    std::ofstream{base_ + "/slides"} << "in the way";
    EXPECT_EQ(io.writeTemp(a, kNew).error(), FsFileError::Io);
    EXPECT_EQ(io.fileCount().error(), FsFileError::Io);
    EXPECT_EQ(io.size(a).error(), FsFileError::Io);
}

// uses-cert: stamp GOLD 17F7-F30F-6A81-C91A
TEST_F(PosixFileIoTest, StreamsATempFileAndRenamesItOverTheOldOne)
{
    store(a, kOld);
    ASSERT_TRUE(temp.begin(a));
    ASSERT_TRUE(temp.append(kNew));
    ASSERT_TRUE(temp.append(kTail));
    ASSERT_TRUE(temp.sync());
    Content whole = kNew;
    whole.insert(whole.end(), kTail.begin(), kTail.end());
    Content back(whole.size());
    EXPECT_EQ(temp.readAt(Bytes{0}, back).value().value(),
              static_cast<std::int64_t>(whole.size()));
    EXPECT_EQ(back, whole);
    EXPECT_EQ(contentOf(a), kOld);
    ASSERT_TRUE(temp.commit());
    EXPECT_EQ(contentOf(a), whole);
    EXPECT_EQ(io.fileCount().value().value(), 1U);
}

// uses-cert: stamp GOLD 21FD-3E9C-DA1B-F07A
TEST_F(PosixFileIoTest, AnAbortedTempFileLeavesTheOldFileAndNoLeftover)
{
    store(a, kOld);
    ASSERT_TRUE(temp.begin(a));
    ASSERT_TRUE(temp.append(kNew));
    temp.abort();
    EXPECT_EQ(contentOf(a), kOld);
    EXPECT_FALSE(std::filesystem::exists(base_ + "/slides/a.tmp"));
    EXPECT_EQ(temp.commit().error(), FsFileError::NotOpen);
}

// uses-cert: stamp GOLD FD85-AC91-B847-C74C
TEST_F(PosixFileIoTest, ATempFileThatIsNotOpenRefusesEverything)
{
    EXPECT_EQ(temp.append(kNew).error(), FsFileError::NotOpen);
    EXPECT_EQ(temp.sync().error(), FsFileError::NotOpen);
    Content out(kNew.size());
    EXPECT_EQ(temp.readAt(Bytes{0}, out).error(), FsFileError::NotOpen);
    temp.abort();
}

}  // namespace
