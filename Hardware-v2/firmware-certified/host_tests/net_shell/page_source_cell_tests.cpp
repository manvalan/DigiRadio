// uses-cert: stamp-file GOLD 3138-F8A8-5058-06BC
/// @file
/// The page source of the version is always one whole view, even while the
/// loader changes it on another task. The thread test runs under TSan too.

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <thread>

#include "net_shell/page_source_cell.hpp"
#include "page_file_test_constants.hpp"

namespace {

using api::PageFallback;
using api::PageSource;

/// The tag of the built-in copy.
constexpr net_shell::PageTag kBuiltIn{net_shell_test::kSampleCrc};

/// The tag of the page on U3.
constexpr net_shell::PageTag kU3{~net_shell_test::kSampleCrc};

/// True when the view belongs to one state of the cell.
// uses-cert: stamp GOLD 572F-3F79-FD91-7112
bool whole(const api::PageSourceView& view)
{
    if (view.source == PageSource::U3) {
        return !view.reason && view.tag == kU3.text();
    }
    return view.reason.has_value() && view.tag == kBuiltIn.text();
}

}  // namespace

// uses-cert: stamp GOLD 6AE5-F42F-AB8B-F173
TEST(PageSourceCell, SaysEachStateWhole)
{
    net_shell::PageSourceCell cell{kBuiltIn};

    cell.servingU3(kU3);
    const auto u3 = cell.pageSource();
    cell.servingBuiltIn(PageFallback::NotFound);
    const auto builtIn = cell.pageSource();

    ASSERT_TRUE(u3 && builtIn);
    EXPECT_EQ(u3->source, PageSource::U3);
    EXPECT_EQ(u3->tag, kU3.text());
    EXPECT_EQ(builtIn->reason, PageFallback::NotFound);
    EXPECT_EQ(builtIn->tag, kBuiltIn.text());
}

// uses-cert: stamp GOLD EDEE-C4C6-707F-A9FA
TEST(PageSourceCell, AReaderOnAnotherTaskNeverSeesHalfAView)
{
    net_shell::PageSourceCell cell{kBuiltIn};
    std::atomic<bool> done = false;
    std::thread loader([&] {
        for (std::size_t n = 0; n < net_shell_test::kCellChanges; ++n) {
            cell.servingU3(kU3);
            cell.servingBuiltIn(PageFallback::ReadError);
        }
        done = true;
    });
    std::size_t broken = 0;
    while (!done) {
        broken += whole(*cell.pageSource()) ? 0 : 1;
    }
    loader.join();

    EXPECT_EQ(broken, 0U);
}
