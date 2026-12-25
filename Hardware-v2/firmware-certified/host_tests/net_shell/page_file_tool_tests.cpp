// uses-cert: stamp-file GOLD C29E-0EFE-2324-7D77
/// @file
/// Round trip: the file that tools/release/make_page_file.js writes from
/// the radio page is the file the firmware accepts, with the same page.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <span>
#include <vector>

#include "core/crc32.hpp"
#include "net_shell/page_envelope.hpp"

namespace {

/// All the bytes of the file at path.
// uses-cert: stamp GOLD F586-D2B4-C29C-0DD5
std::vector<std::uint8_t> bytesOf(const char* path)
{
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in),
            std::istreambuf_iterator<char>()};
}

}  // namespace

// uses-cert: stamp GOLD 60E5-F484-CA2F-8445
TEST(PageFileTool, ItsFileOfTheRadioPageParsesToThatPage)
{
    const auto gzip = bytesOf(PAGE_GZIP_PATH);
    const auto file = bytesOf(PAGE_FILE_PATH);
    ASSERT_FALSE(gzip.empty());

    const auto image = net_shell::PageEnvelope::parse(file);

    ASSERT_TRUE(image.has_value());
    EXPECT_TRUE(std::ranges::equal(image->body(),
                                   std::as_bytes(std::span{gzip})));
    EXPECT_EQ(image->tag().crc(), core::crc32(gzip));
}

// uses-cert: stamp GOLD EA0A-6A22-12D5-E3F1
TEST(PageFileTool, TheFirmwareWritesTheSameFileAsTheTool)
{
    const auto gzip = bytesOf(PAGE_GZIP_PATH);
    const auto image =
        net_shell::PageEnvelope::builtIn(std::as_bytes(std::span{gzip}));

    auto written = net_shell::PageEnvelope::headerOf(image);
    written.insert(written.end(), gzip.begin(), gzip.end());

    EXPECT_EQ(written, bytesOf(PAGE_FILE_PATH));
}
