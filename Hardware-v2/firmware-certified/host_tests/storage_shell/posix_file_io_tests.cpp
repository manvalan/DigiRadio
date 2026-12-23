// uses-cert: stamp-file GOLD 7522-DCB3-2922-0B92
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

namespace {

using storage::FileName;
using storage::FsFileError;
using Content = std::vector<std::uint8_t>;
using Bytes = core::Size<core::bytes>;

const Content kOld{1, 2, 1, 2, 1};
const Content kNew{2, 2, 2};

/// A temporary directory with the adapter over a subdirectory of it.
// uses-cert: stamp GOLD 33E1-C9B7-F894-EB1E
class PosixFileIoTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD FB64-673F-93F5-0A4A
    PosixFileIoTest() : base_{makeBase()}, io{base_ + "/slides"} {}

    // uses-cert: stamp GOLD 4085-BCEE-F6D3-B36D
    ~PosixFileIoTest() override { std::filesystem::remove_all(base_); }

    // uses-cert: stamp GOLD 15A1-FFE1-DE63-9123
    static std::string makeBase()
    {
        std::string pattern = ::testing::TempDir() + "fsioXXXXXX";
        return ::mkdtemp(pattern.data());
    }

    // uses-cert: stamp GOLD E157-5DDF-4217-A60C
    void store(const FileName& name, const Content& data)
    {
        EXPECT_TRUE(io.writeTemp(name, data));
        EXPECT_TRUE(io.commitTemp(name));
    }

    // uses-cert: stamp GOLD 982B-A200-E047-8255
    Content contentOf(const FileName& name)
    {
        const auto size = io.size(name).value();
        Content out(static_cast<std::size_t>(size.value().value()));
        EXPECT_TRUE(io.readAt(name, Bytes{0}, out));
        return out;
    }

    std::string base_;
    storage_shell::PosixFileIo io;
    const FileName a = FileName::make("a").value();
};

// uses-cert: stamp GOLD 0865-9528-8682-BAAF
TEST_F(PosixFileIoTest, AnEmptyVolumeHasNoFilesAndNeedsNoWrite)
{
    EXPECT_EQ(io.fileCount().value().value(), 0U);
    EXPECT_FALSE(io.size(a).value().has_value());
    EXPECT_TRUE(io.removeLeftovers());
    EXPECT_FALSE(std::filesystem::exists(base_ + "/slides"));
}

// uses-cert: stamp GOLD 720B-CF59-E865-400F
TEST_F(PosixFileIoTest, ReplacesAFileOnlyAtTheCommit)
{
    store(a, kOld);
    EXPECT_TRUE(io.writeTemp(a, kNew));
    EXPECT_EQ(contentOf(a), kOld);
    EXPECT_EQ(io.fileCount().value().value(), 1U);
    EXPECT_TRUE(io.commitTemp(a));
    EXPECT_EQ(contentOf(a), kNew);
}

// uses-cert: stamp GOLD 4A84-8B32-65B8-1801
TEST_F(PosixFileIoTest, ReadsFromAnOffset)
{
    store(a, kOld);
    Content out(2);
    EXPECT_EQ(io.readAt(a, Bytes{2}, out).value(), Bytes{2});
    EXPECT_EQ(out, (Content{kOld[2], kOld[1]}));
}

// uses-cert: stamp GOLD 9E81-1872-5D1A-D554
TEST_F(PosixFileIoTest, RemovesLeftoversAndKeepsTheFiles)
{
    store(a, kOld);
    EXPECT_TRUE(io.writeTemp(FileName::make("b").value(), kNew));
    EXPECT_TRUE(io.removeLeftovers());
    EXPECT_FALSE(std::filesystem::exists(base_ + "/slides/b.tmp"));
    EXPECT_EQ(contentOf(a), kOld);
}

// uses-cert: stamp GOLD 462F-1AB5-79BF-938B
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

// uses-cert: stamp GOLD 20BE-EDBB-A433-61B6
TEST_F(PosixFileIoTest, ReportsARootThatCannotBeADirectory)
{
    std::ofstream{base_ + "/slides"} << "in the way";
    EXPECT_EQ(io.writeTemp(a, kNew).error(), FsFileError::Io);
    EXPECT_EQ(io.fileCount().error(), FsFileError::Io);
    EXPECT_EQ(io.size(a).error(), FsFileError::Io);
}

}  // namespace
