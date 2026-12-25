// uses-cert: stamp-file GOLD D5A3-7C24-5429-DD24
/// @file
/// The radio page: built-in copy first, then a staged page from the next
/// request on, and never a write into the bytes being served. The thread
/// test runs under TSan too.

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <span>
#include <thread>
#include <vector>

#include "core/crc32.hpp"
#include "net_shell/double_buffered_page.hpp"
#include "net_shell/page_envelope.hpp"
#include "page_file_builder.hpp"
#include "page_file_test_constants.hpp"

namespace {

using net_shell::DoubleBufferedPage;
using net_shell::PageEnvelope;
using net_shell::StageResult;

/// The built-in page of the tests.
const std::vector<std::uint8_t> kBuiltIn(net_shell_test::kPageBody.begin(),
                                         net_shell_test::kPageBody.end());

/// A page file whose page is n bytes of value.
// uses-cert: stamp GOLD 5FE8-6AD9-80B5-F514
std::vector<std::uint8_t> fileOf(std::size_t n, std::uint8_t value)
{
    const std::vector<std::uint8_t> body(n, value);
    return net_shell_test::pageFileOf(body);
}

/// True when the bytes are the page with that tag.
// uses-cert: stamp GOLD 9516-C33B-C5DF-8370
bool matches(const net_shell::TaggedPage& page)
{
    const std::span<const std::uint8_t> bytes{
        reinterpret_cast<const std::uint8_t*>(page.bytes.data()),
        page.bytes.size()};
    return core::crc32(bytes) == page.tag.crc();
}

/// The files the loader stages in the thread test, each page different.
// uses-cert: stamp GOLD 48C1-F912-45DA-766D
std::vector<std::vector<std::uint8_t>> largeFiles()
{
    std::vector<std::vector<std::uint8_t>> files;
    for (std::size_t n = 1; n <= net_shell_test::kStagedPages; ++n) {
        files.push_back(fileOf(net_shell_test::kLargePage, n));
    }
    return files;
}

/// Two buffers of the limit and the source over them.
// uses-cert: stamp GOLD C981-3562-779C-92A1
struct Rig {
    std::vector<std::byte> first =
        std::vector<std::byte>(net_shell::kPageFileLimit);
    std::vector<std::byte> second =
        std::vector<std::byte>(net_shell::kPageFileLimit);
    DoubleBufferedPage page{
        PageEnvelope::builtIn(std::as_bytes(std::span{kBuiltIn})), first,
        second};
};

}  // namespace

// uses-cert: stamp GOLD 6A7B-F1CD-B720-9A85
TEST(DoubleBufferedPage, ServesTheBuiltInCopyUntilAPageIsStaged)
{
    const Rig rig;

    const auto served = rig.page.current();

    EXPECT_EQ(served.bytes.data(),
              std::as_bytes(std::span{kBuiltIn}).data());
    EXPECT_EQ(served.tag.crc(), core::crc32(kBuiltIn));
    EXPECT_EQ(rig.page.page().size(), kBuiltIn.size());
}

// uses-cert: stamp GOLD E00F-870C-49BF-49B8
TEST(DoubleBufferedPage, AStagedPageIsServedFromTheNextRequest)
{
    Rig rig;
    const auto file = fileOf(net_shell_test::kSmallPage, 'u');
    const auto image = PageEnvelope::parse(file);
    ASSERT_TRUE(image.has_value());

    ASSERT_EQ(rig.page.stage(*image), StageResult::Staged);
    const auto served = rig.page.current();

    EXPECT_TRUE(std::ranges::equal(served.bytes, image->body()));
    EXPECT_NE(served.bytes.data(), image->body().data());
    EXPECT_EQ(served.tag, image->tag());
}

// uses-cert: stamp GOLD C6D7-FACB-700C-9D43
TEST(DoubleBufferedPage, ASecondStageBeforeAnyRequestIsBusy)
{
    Rig rig;
    const auto file = fileOf(net_shell_test::kSmallPage, 'a');
    const auto image = PageEnvelope::parse(file);
    ASSERT_TRUE(image.has_value());

    ASSERT_EQ(rig.page.stage(*image), StageResult::Staged);
    EXPECT_EQ(rig.page.stage(*image), StageResult::Busy);
    (void)rig.page.current();
    EXPECT_EQ(rig.page.stage(*image), StageResult::Staged);
}

// uses-cert: stamp GOLD C851-F25B-F390-76C4
TEST(DoubleBufferedPage, TheServedBufferIsNeverTheOneStagedNext)
{
    Rig rig;
    const auto fileA = fileOf(net_shell_test::kSmallPage, 'a');
    const auto fileB = fileOf(net_shell_test::kSmallPage, 'b');
    ASSERT_EQ(rig.page.stage(*PageEnvelope::parse(fileA)),
              StageResult::Staged);
    const auto servedA = rig.page.current();

    ASSERT_EQ(rig.page.stage(*PageEnvelope::parse(fileB)),
              StageResult::Staged);

    EXPECT_EQ(static_cast<char>(servedA.bytes.front()), 'a');
    EXPECT_EQ(static_cast<char>(rig.page.current().bytes.front()), 'b');
}

// uses-cert: stamp GOLD A558-080B-DBA5-FB49
TEST(DoubleBufferedPage, APageLargerThanABufferIsRefused)
{
    std::vector<std::byte> small(net_shell_test::kSmallPage - 1);
    DoubleBufferedPage page{
        PageEnvelope::builtIn(std::as_bytes(std::span{kBuiltIn})), small,
        small};
    const auto file = fileOf(net_shell_test::kSmallPage, 'x');

    EXPECT_EQ(page.stage(*PageEnvelope::parse(file)), StageResult::TooLarge);
    EXPECT_EQ(page.current().tag.crc(), core::crc32(kBuiltIn));
}

// uses-cert: stamp GOLD AE69-EAB8-68AF-8AF7
TEST(DoubleBufferedPage, ALoaderAndAServerTogetherAlwaysGiveWholePages)
{
    Rig rig;
    const auto files = largeFiles();
    std::atomic<bool> done = false;
    std::thread loader([&] {
        for (const auto& file : files) {
            while (rig.page.stage(*PageEnvelope::parse(file)) ==
                   StageResult::Busy) {
                std::this_thread::yield();
            }
        }
        done = true;
    });
    std::size_t whole = 0;
    while (!done) {
        whole += matches(rig.page.current()) ? 1 : 0;
    }
    loader.join();
    EXPECT_GT(whole, 0U);
    EXPECT_TRUE(matches(rig.page.current()));
}
