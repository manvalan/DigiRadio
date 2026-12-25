// uses-cert: stamp-file GOLD 583A-DAA0-5E16-C979
/// @file
/// The page file on U3: only a file whose envelope and CRC are right gives
/// a page, and each fault has its own name.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "net_shell/page_envelope.hpp"
#include "net_shell/page_file_constants.hpp"
#include "page_file_builder.hpp"
#include "page_file_test_constants.hpp"

namespace {

using net_shell::PageEnvelope;
using net_shell::PageFileError;
using net_shell_test::headerOf;
using net_shell_test::pageFileOf;

/// The gzip page of the tests.
const std::vector<std::uint8_t> kBody(net_shell_test::kPageBody.begin(),
                                      net_shell_test::kPageBody.end());

/// The fault the parse of file names.
// uses-cert: stamp GOLD D2BB-81A1-2DE0-1EA2
PageFileError faultOf(const std::vector<std::uint8_t>& file)
{
    const auto parsed = PageEnvelope::parse(file);
    EXPECT_FALSE(parsed.has_value());
    return parsed.error();
}

}  // namespace

// uses-cert: stamp GOLD AE9D-F793-5D73-30C8
TEST(PageEnvelope, ACorrectFileGivesItsBodyAndTag)
{
    const auto file = pageFileOf(kBody);

    const auto image = PageEnvelope::parse(file);

    ASSERT_TRUE(image.has_value());
    EXPECT_EQ(image->body().data(),
              std::as_bytes(std::span{file}).data() +
                  net_shell::kPageHeaderBytes);
    EXPECT_EQ(image->body().size(), kBody.size());
    EXPECT_EQ(image->tag().crc(), core::crc32(kBody));
}

// uses-cert: stamp GOLD 987A-68D4-0D9D-544A
TEST(PageEnvelope, AFileWithNoPageAfterTheEnvelopeIsTooShort)
{
    const std::vector<std::uint8_t> empty;
    const auto bare = pageFileOf(empty);

    EXPECT_EQ(faultOf(bare), PageFileError::TooShort);
    EXPECT_EQ(faultOf({'D', 'R'}), PageFileError::TooShort);
}

// uses-cert: stamp GOLD 3964-BABE-5775-5329
TEST(PageEnvelope, AFileOverTheLimitIsTooLarge)
{
    const std::vector<std::uint8_t> body(
        net_shell::kPageFileLimit - net_shell::kPageHeaderBytes + 1);
    const std::vector<std::uint8_t> fits(
        net_shell::kPageFileLimit - net_shell::kPageHeaderBytes);

    EXPECT_EQ(faultOf(pageFileOf(body)), PageFileError::TooLarge);
    EXPECT_TRUE(PageEnvelope::parse(pageFileOf(fits)).has_value());
}

// uses-cert: stamp GOLD B580-E740-308C-53A6
TEST(PageEnvelope, AnotherMagicIsBadMagic)
{
    auto file = pageFileOf(kBody);
    file.front() = 'X';

    EXPECT_EQ(faultOf(file), PageFileError::BadMagic);
}

// uses-cert: stamp GOLD 5E4B-4730-2540-3429
TEST(PageEnvelope, AnotherFormatIsBadFormat)
{
    auto header = headerOf(kBody);
    header.format = net_shell::kPageFormatVersion + 1;

    EXPECT_EQ(faultOf(pageFileOf(kBody, header)), PageFileError::BadFormat);
}

// uses-cert: stamp GOLD 1AD8-3EE1-01F5-AE78
TEST(PageEnvelope, ALengthThatIsNotTheBodyIsALengthMismatch)
{
    auto header = headerOf(kBody);
    header.length -= 1;
    auto cut = pageFileOf(kBody);
    cut.pop_back();

    EXPECT_EQ(faultOf(pageFileOf(kBody, header)),
              PageFileError::LengthMismatch);
    EXPECT_EQ(faultOf(cut), PageFileError::LengthMismatch);
}

// uses-cert: stamp GOLD AE6C-C02F-0A30-F3A7
TEST(PageEnvelope, OneChangedByteIsACrcMismatch)
{
    auto file = pageFileOf(kBody);
    file.back() ^= 1;

    EXPECT_EQ(faultOf(file), PageFileError::CrcMismatch);
}

// uses-cert: stamp GOLD F502-58CD-1910-EDB0
TEST(PageTag, IsItsCrcInEightLowercaseHexDigits)
{
    const auto text = net_shell::PageTag{net_shell_test::kSampleCrc}.text();

    EXPECT_EQ(std::string_view(text.data(), text.size()),
              net_shell_test::kSampleCrcText);
    EXPECT_EQ(net_shell::PageTag{0}.text()[0], '0');
    EXPECT_EQ(net_shell::PageTag{1}, net_shell::PageTag{1});
}
