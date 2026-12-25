// uses-cert: stamp-file GOLD 265D-EAD7-A2F6-5F77
/// @file
/// The page on U3 comes from the firmware: written when missing or older,
/// left alone when it is this page, and then read back from U3.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "composition/page_files_hook.hpp"
#include "fake_page_files.hpp"
#include "net_shell/page_envelope.hpp"
#include "net_shell/page_file_constants.hpp"
#include "page_file_builder.hpp"
#include "page_file_test_constants.hpp"

namespace {

using net_shell::PageEnvelope;
using storage::FsFileError;
using storage::ReplaceOutcome;

/// The built-in page of the tests.
const std::vector<std::uint8_t> kBuiltIn(net_shell_test::kSmallPage, 'b');

/// The page file name as the fakes key it.
const std::string kName{net_shell::kPageFileName};

/// The built-in copy, a fake volume and its writer.
// uses-cert: stamp GOLD C97D-A222-FDA1-F9ED
struct FillRig {
    net_shell::PageImage builtIn =
        PageEnvelope::builtIn(std::as_bytes(std::span{kBuiltIn}));
    composition::PageFirstFill fill{builtIn};
    composition_test::FakeFileReader reader;
    composition_test::FakeFileWriter writer{reader};

    /// Runs the fill.
    // uses-cert: stamp GOLD B2FE-2FC5-B45C-8409
    std::expected<ReplaceOutcome, FsFileError> run()
    {
        return fill.fill(writer, reader);
    }
};

}  // namespace

// uses-cert: stamp GOLD A296-516F-CB25-3E50
TEST(PageFirstFill, AMissingFileIsWrittenInItsEnvelope)
{
    FillRig rig;

    EXPECT_EQ(rig.run(), ReplaceOutcome::Written);
    EXPECT_EQ(rig.reader.files.at(kName), net_shell_test::pageFileOf(kBuiltIn));
}

// uses-cert: stamp GOLD 2619-37A1-A9E7-A629
TEST(PageFirstFill, TheSamePageIsNotWrittenAgain)
{
    FillRig rig;
    rig.reader.files[kName] = net_shell_test::pageFileOf(kBuiltIn);

    EXPECT_EQ(rig.run(), ReplaceOutcome::Unchanged);
    EXPECT_TRUE(rig.writer.committed.empty());
}

// uses-cert: stamp GOLD 2393-6761-C061-FD02
TEST(PageFirstFill, TheCopyOfAnotherFirmwareIsReplaced)
{
    FillRig rig;
    const std::vector<std::uint8_t> older(net_shell_test::kSmallPage, 'o');
    rig.reader.files[kName] = net_shell_test::pageFileOf(older);

    EXPECT_EQ(rig.run(), ReplaceOutcome::Written);
    EXPECT_EQ(rig.reader.files.at(kName), net_shell_test::pageFileOf(kBuiltIn));
}

// uses-cert: stamp GOLD 9F4F-F770-F21F-621D
TEST(PageFirstFill, WithoutAVolumeNothingIsWritten)
{
    FillRig rig;
    rig.reader.faults.size = FsFileError::NotMounted;

    EXPECT_EQ(rig.run().error(), FsFileError::NotMounted);
    EXPECT_TRUE(rig.writer.committed.empty());
}

// uses-cert: stamp GOLD 74D4-84FA-43AA-7FC6
TEST(PageFirstFill, AFailedWriteIsDroppedAndLeavesTheOldFile)
{
    FillRig refused;
    refused.writer.faults.begin = FsFileError::OtaRunning;
    FillRig unverified;
    unverified.writer.faults.commit = FsFileError::VerifyFailed;
    const std::vector<std::uint8_t> older(net_shell_test::kSmallPage, 'o');
    unverified.reader.files[kName] = net_shell_test::pageFileOf(older);

    EXPECT_EQ(refused.run().error(), FsFileError::OtaRunning);
    EXPECT_EQ(unverified.run().error(), FsFileError::VerifyFailed);
    EXPECT_EQ(refused.writer.aborts, 1U);
    EXPECT_EQ(unverified.reader.files.at(kName),
              net_shell_test::pageFileOf(older));
}

namespace {

/// The hook with everything it works on.
// uses-cert: stamp GOLD 2E15-4479-A530-F36A
struct HookRig {
    FillRig files;
    std::vector<std::byte> first =
        std::vector<std::byte>(net_shell::kPageFileLimit);
    std::vector<std::byte> second =
        std::vector<std::byte>(net_shell::kPageFileLimit);
    std::vector<std::uint8_t> scratch =
        std::vector<std::uint8_t>(net_shell::kPageFileLimit);
    net_shell::DoubleBufferedPage page{files.builtIn, first, second};
    net_shell::PageSourceCell source{files.builtIn.tag()};
};

}  // namespace

// uses-cert: stamp GOLD 0A2A-0D6E-BE75-3B14
TEST(PageFilesHook, AWrittenPageIsServedFromWhatU3ReadsBack)
{
    HookRig rig;
    composition::PageLoader loader{{rig.page, rig.source, rig.scratch}};
    composition::PageFilesHook hook{rig.files.fill, loader};

    hook.afterMount(rig.files.writer, rig.files.reader);
    const auto served = rig.page.current();

    EXPECT_EQ(rig.source.pageSource()->source, api::PageSource::U3);
    EXPECT_NE(served.bytes.data(), rig.files.builtIn.body().data());
    EXPECT_TRUE(std::ranges::equal(served.bytes, rig.files.builtIn.body()));
}

// uses-cert: stamp GOLD 4E0B-303F-D614-A43E
TEST(PageFilesHook, AFailedFillKeepsTheBuiltInCopyAndSaysWhy)
{
    HookRig rig;
    rig.files.writer.faults.begin = FsFileError::Full;
    composition::PageLoader loader{{rig.page, rig.source, rig.scratch}};
    composition::PageFilesHook hook{rig.files.fill, loader};

    hook.afterMount(rig.files.writer, rig.files.reader);

    EXPECT_EQ(rig.source.pageSource()->reason, api::PageFallback::NotFound);
    EXPECT_EQ(rig.page.current().bytes.data(),
              rig.files.builtIn.body().data());
}
