// uses-cert: stamp-file GOLD 6568-E3D7-9446-7C9C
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
// uses-cert: stamp GOLD DD72-5EFD-41F1-7ACE
std::string glyphOf(std::size_t value)
{
    const std::array<std::byte, 2> text{static_cast<std::byte>(value),
                                        std::byte{'x'}};
    std::array<char, radio::kEbuMaxGlyphBytes * 2> out{};
    const std::size_t length = radio::ebuLatinToUtf8(text, out);
    return std::string(out.data(), length - 1);
}

/// The PS of some bytes.
// uses-cert: stamp GOLD B0DC-F02B-F840-AF0E
radio::PsName psOf(std::span<const std::uint8_t> bytes)
{
    return radio::PsName::fromEbuLatin(std::as_bytes(bytes));
}

}  // namespace

/// Every byte reads as the glyph of the reference table.
// uses-cert: stamp GOLD CC53-3396-CDE4-7C56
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
// uses-cert: stamp GOLD D635-D34E-A542-D7D5
TEST(BroadcastText, ConvertsAndTrims)
{
    EXPECT_EQ(psOf(radio_test::kCityBytes).view(), radio_test::kCityText);
}

/// A PS holds eight characters.
// uses-cert: stamp GOLD 17D9-9154-D2EA-BCE8
TEST(BroadcastText, KeepsItsCapacity)
{
    EXPECT_EQ(psOf(radio_test::kTooLongBytes).view(),
              radio_test::kTooLongKept);
}

/// Spaces and controls alone leave nothing.
// uses-cert: stamp GOLD D8BB-32C8-371C-85E0
TEST(BroadcastText, BlankIsEmpty)
{
    EXPECT_TRUE(psOf(radio_test::kBlankBytes).empty());
}

/// Texts compare by what they say.
// uses-cert: stamp GOLD 525F-5227-69BB-55BE
TEST(BroadcastText, ComparesByText)
{
    EXPECT_EQ(psOf(radio_test::kCityBytes), psOf(radio_test::kCityBytes));
    EXPECT_NE(psOf(radio_test::kCityBytes), psOf(radio_test::kTooLongBytes));
}
