// uses-cert: stamp-file GOLD 9877-C0C5-1420-78AD
/// @file
/// The radio page from U3: a good file is staged and reported as U3; every
/// other case keeps the built-in copy and says why.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "composition/page_loader.hpp"
#include "fake_page_files.hpp"
#include "net_shell/page_envelope.hpp"
#include "net_shell/page_file_constants.hpp"
#include "page_file_builder.hpp"
#include "page_file_test_constants.hpp"

namespace {

using api::PageFallback;
using api::PageSource;
using net_shell::PageEnvelope;

/// The built-in page of the tests.
const std::vector<std::uint8_t> kBuiltIn(net_shell_test::kPageBody.begin(),
                                         net_shell_test::kPageBody.end());

/// The page on U3, different from the built-in one.
const std::vector<std::uint8_t> kU3Page(net_shell_test::kSmallPage, 'u');

/// The memory the board gives the page: two buffers and a scratch room.
// uses-cert: stamp GOLD 1CD2-1A8F-6150-9514
struct PageMemory {
    std::vector<std::byte> first =
        std::vector<std::byte>(net_shell::kPageFileLimit);
    std::vector<std::byte> second =
        std::vector<std::byte>(net_shell::kPageFileLimit);
    std::vector<std::uint8_t> scratch =
        std::vector<std::uint8_t>(net_shell::kPageFileLimit);
};

/// The loader over the memory and a fake volume.
// uses-cert: stamp GOLD 7038-5DB6-5B2C-4B1A
struct Rig {
    PageMemory memory;
    net_shell::PageImage builtIn =
        PageEnvelope::builtIn(std::as_bytes(std::span{kBuiltIn}));
    net_shell::DoubleBufferedPage page{builtIn, memory.first, memory.second};
    net_shell::PageSourceCell source{builtIn.tag()};
    composition::PageLoader loader{{page, source, memory.scratch}};
    composition_test::FakeFileReader reader;

    /// Puts a file on the volume under the page file name.
    // uses-cert: stamp GOLD ADCC-76D2-9143-0E24
    void put(std::vector<std::uint8_t> file)
    {
        reader.files[std::string(net_shell::kPageFileName)] = std::move(file);
    }

    /// Loads, then gives what the version would say.
    // uses-cert: stamp GOLD 22AB-A171-7918-9834
    api::PageSourceView loaded()
    {
        loader.load(reader);
        return *source.pageSource();
    }
};

/// The reason the version gives after loading in the rig.
// uses-cert: stamp GOLD AE2F-4F2D-C935-8CBC
PageFallback reasonAfterLoad(Rig& rig)
{
    const auto view = rig.loaded();
    EXPECT_EQ(view.source, PageSource::Internal);
    EXPECT_EQ(view.tag, rig.builtIn.tag().text());
    EXPECT_EQ(rig.page.current().tag, rig.builtIn.tag());
    return view.reason.value_or(PageFallback::Loading);
}

}  // namespace

// uses-cert: stamp GOLD 4917-5607-BE88-F653
TEST(PageLoader, BeforeAnyLoadTheBuiltInCopyIsLoading)
{
    const Rig rig;

    const auto view = rig.source.pageSource();

    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->source, PageSource::Internal);
    EXPECT_EQ(view->reason, PageFallback::Loading);
}

// uses-cert: stamp GOLD 532C-2B05-589F-2CBF
TEST(PageLoader, AGoodFileIsStagedAndReportedAsU3)
{
    Rig rig;
    rig.put(net_shell_test::pageFileOf(kU3Page));

    const auto view = rig.loaded();
    const auto served = rig.page.current();

    EXPECT_EQ(view.source, PageSource::U3);
    EXPECT_FALSE(view.reason.has_value());
    EXPECT_EQ(view.tag, served.tag.text());
    EXPECT_TRUE(std::ranges::equal(served.bytes,
                                   std::as_bytes(std::span{kU3Page})));
}

// uses-cert: stamp GOLD 3720-6337-E235-7789
TEST(PageLoader, NoVolumeKeepsTheBuiltInCopy)
{
    Rig rig;
    rig.reader.faults.size = storage::FsFileError::NotMounted;

    EXPECT_EQ(reasonAfterLoad(rig), PageFallback::NoVolume);
}

// uses-cert: stamp GOLD 5EA2-1718-7110-DB90
TEST(PageLoader, NoFileKeepsTheBuiltInCopy)
{
    Rig rig;

    EXPECT_EQ(reasonAfterLoad(rig), PageFallback::NotFound);
}

// uses-cert: stamp GOLD 05F4-6182-A5F3-15A5
TEST(PageLoader, AFailedReadKeepsTheBuiltInCopy)
{
    Rig sizeFails;
    sizeFails.reader.faults.size = storage::FsFileError::Io;
    Rig readFails;
    readFails.put(net_shell_test::pageFileOf(kU3Page));
    readFails.reader.faults.read = storage::FsFileError::Io;
    Rig readIsShort;
    readIsShort.put(net_shell_test::pageFileOf(kU3Page));
    readIsShort.reader.faults.cut = 1;

    EXPECT_EQ(reasonAfterLoad(sizeFails), PageFallback::ReadError);
    EXPECT_EQ(reasonAfterLoad(readFails), PageFallback::ReadError);
    EXPECT_EQ(reasonAfterLoad(readIsShort), PageFallback::ReadError);
}

// uses-cert: stamp GOLD 2007-7A78-8D77-C252
TEST(PageLoader, AWrongCrcKeepsTheBuiltInCopy)
{
    Rig rig;
    auto file = net_shell_test::pageFileOf(kU3Page);
    file.back() ^= 1;
    rig.put(file);

    EXPECT_EQ(reasonAfterLoad(rig), PageFallback::Envelope);
}

// uses-cert: stamp GOLD 59A9-D4C9-5E74-1D3F
TEST(PageLoader, AFileOverTheLimitIsNotEvenRead)
{
    Rig rig;
    rig.put(std::vector<std::uint8_t>(net_shell::kPageFileLimit + 1));
    // A read would answer this, and the reason would be ReadError.
    rig.reader.faults.read = storage::FsFileError::Io;

    EXPECT_EQ(reasonAfterLoad(rig), PageFallback::TooLarge);
}
