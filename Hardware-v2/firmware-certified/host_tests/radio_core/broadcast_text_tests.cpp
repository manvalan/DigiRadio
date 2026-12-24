// uses-cert: stamp-file GOLD 417F-BD50-90CF-0DD3
/// @file
/// Host tests of the broadcast texts.

#include <gtest/gtest.h>

#include <span>
#include <string>

#include "core/crc32.hpp"
#include "radio/broadcast_text.hpp"
#include "radio/ebu_latin_constants.hpp"
#include "radio/rds_latin_constants.hpp"
#include "rds_text_test_constants.hpp"

namespace {

/// The glyph of one byte; a letter after it keeps a space from the trim.
// uses-cert: stamp GOLD 63FE-5084-2EF0-8722
std::string glyphOf(std::size_t value)
{
    const std::array<std::byte, 2> text{static_cast<std::byte>(value),
                                        std::byte{'x'}};
    std::array<char, radio::kEbuMaxGlyphBytes * 2> out{};
    const std::size_t length = radio::ebuLatinToUtf8(text, out);
    return std::string(out.data(), length - 1);
}

/// The PS of some bytes.
// uses-cert: stamp GOLD 2B56-FB8B-968F-15E7
radio::PsName psOf(std::span<const std::uint8_t> bytes)
{
    return radio::PsName::fromEbuLatin(std::as_bytes(bytes));
}

}  // namespace

/// Every byte reads as the glyph of the reference table.
// uses-cert: stamp GOLD 7437-42B9-57DE-E924
TEST(BroadcastText, TheWholeTableMatchesTheReference)
{
    std::string all;
    for (std::size_t value = 0; value < radio::kEbuLatinSize; ++value) {
        all += glyphOf(value);
    }
    ASSERT_EQ(all.size(), radio_test::kEbuTableBytes);
    const std::span<const char> view(all);
    EXPECT_EQ(core::crc32({reinterpret_cast<const std::uint8_t*>(view.data()),
                           view.size()}),
              radio_test::kEbuTableCrc);
}

/// An accented letter becomes two bytes; trailing spaces go.
// uses-cert: stamp GOLD 91FE-A34B-46AA-1E6F
TEST(BroadcastText, ConvertsAndTrims)
{
    EXPECT_EQ(psOf(radio_test::kCityBytes).view(), radio_test::kCityText);
}

/// A PS holds eight characters.
// uses-cert: stamp GOLD 6109-1524-2C45-3A67
TEST(BroadcastText, KeepsItsCapacity)
{
    EXPECT_EQ(psOf(radio_test::kTooLongBytes).view(),
              radio_test::kTooLongKept);
}

/// Spaces and controls alone leave nothing.
// uses-cert: stamp GOLD 5FD9-3247-4A7F-A8BC
TEST(BroadcastText, BlankIsEmpty)
{
    EXPECT_TRUE(psOf(radio_test::kBlankBytes).empty());
}

/// Texts compare by what they say.
// uses-cert: stamp GOLD 6BDA-5ABB-6736-705D
TEST(BroadcastText, ComparesByText)
{
    EXPECT_EQ(psOf(radio_test::kCityBytes), psOf(radio_test::kCityBytes));
    EXPECT_NE(psOf(radio_test::kCityBytes), psOf(radio_test::kTooLongBytes));
}
