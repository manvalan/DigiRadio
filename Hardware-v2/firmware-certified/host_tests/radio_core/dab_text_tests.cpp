// uses-cert: stamp-file GOLD DA3C-4666-1AA4-5EC9
/// @file
/// Host tests of the decoding of the DAB texts.

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include <gtest/gtest.h>

#include "dab_text_values.hpp"
#include "radio/dab_text.hpp"

namespace {

using radio::DabCharset;
using namespace radio_test;
using Text = radio::Utf8Text<kBlockBytes>;

// uses-cert: stamp GOLD 199F-A63B-F5B0-C908
Text ebu(std::span<const std::byte> raw)
{
    return radio::decodeText<kBlockBytes>(raw, DabCharset::EbuLatin);
}

// uses-cert: stamp GOLD 7A75-C956-0D98-13DC
Text utf8(std::span<const std::byte> raw)
{
    return radio::decodeText<kBlockBytes>(raw, DabCharset::Utf8);
}

/// The same bytes, as characters that a UTF-8 text is made of.
// uses-cert: stamp GOLD CBFE-BF6C-31AA-AFB1
std::span<const std::byte> bytesOfText(const Text& text)
{
    return std::as_bytes(std::span(text.text().data(), text.text().size()));
}

/// Whether a block of consecutive bytes becomes well formed UTF-8.
// uses-cert: stamp GOLD 4570-5DD0-CB11-CA75
bool isValidFrom(std::size_t first)
{
    std::array<std::byte, kBlockLength> block{};
    for (std::size_t index = 0; index < block.size(); ++index) {
        block[index] = static_cast<std::byte>(first + index);
    }
    const Text once = ebu(block);
    return utf8(bytesOfText(once)) == once &&
           once.text().find("\uFFFD") == std::string_view::npos;
}

// uses-cert: stamp GOLD FDBD-0552-47A8-9825
TEST(DabText, EveryEbuLatinByteBecomesValidUtf8)
{
    for (std::size_t first = 0; first < kByteValues; first += kBlockLength) {
        EXPECT_TRUE(isValidFrom(first));
    }
}

// uses-cert: stamp GOLD 74A5-B149-B448-492D
TEST(DabText, EbuLatinAccentsAndSymbols)
{
    EXPECT_EQ(ebu(kEbuCity).text(), "Citt\u00E0");
    EXPECT_EQ(ebu(kEbuOddOnes).text(), "\u0142\u0178\u20AC");
}

// uses-cert: stamp GOLD DEEB-A961-795E-F0DF
TEST(DabText, ControlCodesAreSpacesOrNothing)
{
    EXPECT_EQ(ebu(kEbuControls).text(), "a bc ");
}

// uses-cert: stamp GOLD 3D1C-5D0C-DFA4-556D
TEST(DabText, Ucs2IsBigEndianAndKeepsNoHalf)
{
    const auto text =
        radio::decodeText<kBlockBytes>(kUcs2Text, DabCharset::Ucs2);
    EXPECT_EQ(text.text(), "A\u00E9\u20AC\uFFFD");
    const auto lone =
        radio::decodeText<kBlockBytes>(kUcs2Surrogate, DabCharset::Ucs2);
    EXPECT_EQ(lone.text(), "\uFFFD");
}

// uses-cert: stamp GOLD 0662-92BD-9104-1535
TEST(DabText, Utf8PassesAsItIs)
{
    EXPECT_EQ(utf8(kUtf8Text).text(), "\u00E9\u20AC\U0001F3B5");
}

// uses-cert: stamp GOLD 04D3-4337-6183-382C
TEST(DabText, WrongUtf8BecomesReplacements)
{
    EXPECT_EQ(utf8(kUtf8Tail).text(), "\uFFFD");
    EXPECT_EQ(utf8(kUtf8Cut).text(), "\uFFFD\uFFFD");
    EXPECT_EQ(utf8(kUtf8Overlong).text(), "\uFFFD\uFFFD");
    EXPECT_EQ(utf8(kUtf8Surrogate).text(), "\uFFFD\uFFFD\uFFFD");
    EXPECT_EQ(utf8(kUtf8PastLast).text(), "\uFFFD\uFFFD\uFFFD\uFFFD");
    EXPECT_EQ(utf8(kUtf8NoLead).text(), "\uFFFD");
    EXPECT_EQ(utf8(kUtf8BadTail).text(), "\uFFFDA");
}

// uses-cert: stamp GOLD 1827-3CB9-6E43-DDF5
TEST(DabText, IsCutBetweenCharactersAndStaysCut)
{
    radio::Utf8Text<kThreeBytes> text;
    text.push(U'\u00E9');
    text.push(U'\u00E9');
    text.push(U'a');
    EXPECT_EQ(text.text(), "\u00E9");
    EXPECT_FALSE(text.empty());
}

// uses-cert: stamp GOLD 201D-3506-469A-68AA
TEST(DabText, CharsetCodes)
{
    EXPECT_EQ(radio::makeDabCharset(kNibbleEbu), DabCharset::EbuLatin);
    EXPECT_EQ(radio::makeDabCharset(kNibbleUcs2), DabCharset::Ucs2);
    EXPECT_EQ(radio::makeDabCharset(kNibbleUtf8), DabCharset::Utf8);
    EXPECT_FALSE(radio::makeDabCharset(kNibbleIsoLatin).has_value());
    EXPECT_FALSE(radio::makeDabCharset(kNibbleReserved).has_value());
}

}  // namespace
