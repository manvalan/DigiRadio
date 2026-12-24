// uses-cert: stamp-file GOLD 2D2E-A0E1-C5D7-3978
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

// uses-cert: stamp GOLD 755A-973D-EC09-4F79
Text ebu(std::span<const std::byte> raw)
{
    return radio::decodeText<kBlockBytes>(raw, DabCharset::EbuLatin);
}

// uses-cert: stamp GOLD 6F63-49D9-C23C-343E
Text utf8(std::span<const std::byte> raw)
{
    return radio::decodeText<kBlockBytes>(raw, DabCharset::Utf8);
}

/// The same bytes, as characters that a UTF-8 text is made of.
// uses-cert: stamp GOLD 26A1-5B13-7BFC-1694
std::span<const std::byte> bytesOfText(const Text& text)
{
    return std::as_bytes(std::span(text.text().data(), text.text().size()));
}

/// Whether a block of consecutive bytes becomes well formed UTF-8.
// uses-cert: stamp GOLD 78DC-4275-3B1D-3466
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

// uses-cert: stamp GOLD 69EA-B89A-0C70-537C
TEST(DabText, EveryEbuLatinByteBecomesValidUtf8)
{
    for (std::size_t first = 0; first < kByteValues; first += kBlockLength) {
        EXPECT_TRUE(isValidFrom(first));
    }
}

// uses-cert: stamp GOLD 82DF-D21D-F802-3433
TEST(DabText, EbuLatinAccentsAndSymbols)
{
    EXPECT_EQ(ebu(kEbuCity).text(), "Citt\u00E0");
    EXPECT_EQ(ebu(kEbuOddOnes).text(), "\u0142\u0178\u20AC");
}

// uses-cert: stamp GOLD 4229-7261-5960-338B
TEST(DabText, ControlCodesAreSpacesOrNothing)
{
    EXPECT_EQ(ebu(kEbuControls).text(), "a bc ");
}

// uses-cert: stamp GOLD 8F94-1F9B-BAEE-E00C
TEST(DabText, Ucs2IsBigEndianAndKeepsNoHalf)
{
    const auto text =
        radio::decodeText<kBlockBytes>(kUcs2Text, DabCharset::Ucs2);
    EXPECT_EQ(text.text(), "A\u00E9\u20AC\uFFFD");
    const auto lone =
        radio::decodeText<kBlockBytes>(kUcs2Surrogate, DabCharset::Ucs2);
    EXPECT_EQ(lone.text(), "\uFFFD");
}

// uses-cert: stamp GOLD 7AB3-FDF0-E7BD-BEF7
TEST(DabText, Utf8PassesAsItIs)
{
    EXPECT_EQ(utf8(kUtf8Text).text(), "\u00E9\u20AC\U0001F3B5");
}

// uses-cert: stamp GOLD 7487-6C86-5884-8D0C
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

// uses-cert: stamp GOLD EAF2-CBD0-C659-9B39
TEST(DabText, IsCutBetweenCharactersAndStaysCut)
{
    radio::Utf8Text<kThreeBytes> text;
    text.push(U'\u00E9');
    text.push(U'\u00E9');
    text.push(U'a');
    EXPECT_EQ(text.text(), "\u00E9");
    EXPECT_FALSE(text.empty());
}

// uses-cert: stamp GOLD 3B9A-CD68-6241-EEA2
TEST(DabText, CharsetCodes)
{
    EXPECT_EQ(radio::makeDabCharset(kNibbleEbu), DabCharset::EbuLatin);
    EXPECT_EQ(radio::makeDabCharset(kNibbleUcs2), DabCharset::Ucs2);
    EXPECT_EQ(radio::makeDabCharset(kNibbleUtf8), DabCharset::Utf8);
    EXPECT_FALSE(radio::makeDabCharset(kNibbleIsoLatin).has_value());
    EXPECT_FALSE(radio::makeDabCharset(kNibbleReserved).has_value());
}

}  // namespace
