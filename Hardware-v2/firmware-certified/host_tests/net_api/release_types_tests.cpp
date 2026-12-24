// uses-cert: stamp-file GOLD C50E-4828-EB03-FFAA
/// @file
/// The checked values of a release.
#include <gtest/gtest.h>

#include <string>

#include "api/release_types.hpp"
#include "release_test_constants.hpp"

namespace {

using api::ImageDigest;
using api::ImageVersion;
using api::ProjectName;
using api::SiteUrl;

}  // namespace

// uses-cert: stamp GOLD 12C2-2040-CF30-B988
TEST(ImageDigest, SixtyFourLowercaseDigitsAreItsBytes)
{
    const auto digest = ImageDigest::fromHex(api_test::kDigestHex);

    ASSERT_TRUE(digest.has_value());
    EXPECT_EQ(digest->hex(), api_test::kDigestHex);
}

// uses-cert: stamp GOLD E11B-9F32-DC54-2C64
TEST(ImageDigest, TheBytesGiveTheSameDigestAsTheirText)
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    raw.fill(api_test::kDigestLastByte);

    const ImageDigest digest{core::Sha256Digest{raw}};

    EXPECT_EQ(digest.hex(), api_test::kOtherDigestHex);
    EXPECT_EQ(digest, ImageDigest::fromHex(api_test::kOtherDigestHex));
}

// uses-cert: stamp GOLD 2FCF-D037-2C05-259C
TEST(ImageDigest, AnyOtherTextIsNoDigest)
{
    const std::string good{api_test::kDigestHex};
    const std::string shorter = good.substr(1);
    const std::string longer = good + "0";
    std::string upper = good;
    upper.back() = 'F';
    std::string letter = good;
    letter.front() = 'g';

    for (const std::string& text :
         {std::string(), shorter, longer, upper, letter}) {
        EXPECT_FALSE(ImageDigest::fromHex(text).has_value()) << text;
    }
}

// uses-cert: stamp GOLD 8F2E-3527-69A2-28CF
TEST(PrintableName, OneToThirtyOnePrintableCharactersAreAName)
{
    const std::string longest(api_test::kLongestReleaseName, 'v');

    EXPECT_EQ(ImageVersion::make("1.2.0-3-gabc")->text(), "1.2.0-3-gabc");
    EXPECT_EQ(ProjectName::make(longest)->text(), longest);
    EXPECT_TRUE(ImageVersion::make("a b~").has_value());
}

// uses-cert: stamp GOLD 5277-2E3E-C7C1-2E4A
TEST(PrintableName, EmptyLongerOrUnprintableTextIsNoName)
{
    const std::string tooLong(api_test::kNameTooLong, 'v');

    for (const std::string& text :
         {std::string(), tooLong, std::string("a\nb"),
          std::string("vers\xc3\xa9"), std::string("a\x7f")}) {
        EXPECT_FALSE(ImageVersion::make(text).has_value()) << text;
        EXPECT_FALSE(ProjectName::make(text).has_value()) << text;
    }
}

// uses-cert: stamp GOLD ACC5-1EA2-368A-B901
TEST(BoardModel, TheOnlyBoardIsDigiRadioV2)
{
    EXPECT_EQ(api::boardName(api::BoardModel::DigiRadioV2), "digiradio-v2");
    EXPECT_EQ(api::boardOfName("digiradio-v2"),
              api::BoardModel::DigiRadioV2);
    EXPECT_FALSE(api::boardOfName("digiradio-v1").has_value());
}

// uses-cert: stamp GOLD 27A9-869C-225F-11AE
TEST(SiteUrl, APathOfTheSiteIsAUrl)
{
    const auto url =
        SiteUrl::make("https://digiradio.michelebigi.it/firmware/v2/m.json");

    ASSERT_TRUE(url.has_value());
    EXPECT_EQ(url->text(),
              "https://digiradio.michelebigi.it/firmware/v2/m.json");
    EXPECT_TRUE(SiteUrl::make("https://digiradio.michelebigi.it/").has_value());
}

// uses-cert: stamp GOLD C38F-E759-DA35-F594
TEST(SiteUrl, NoOtherHostSchemeUserOrPortCanBeBuilt)
{
    for (const char* text :
         {"http://digiradio.michelebigi.it/a", "https://example.org/a",
          "https://digiradio.michelebigi.it.example.org/a",
          "https://user@digiradio.michelebigi.it/a",
          "https://digiradio.michelebigi.it@example.org/a",
          "https://digiradio.michelebigi.it:443/a",
          "https://digiradio.michelebigi.it", "ftp://x/", "/firmware/v2/a"}) {
        EXPECT_FALSE(SiteUrl::make(text).has_value()) << text;
    }
}

// uses-cert: stamp GOLD EFE2-99E5-8E0A-846A
TEST(SiteUrl, APathThatCouldLeadElsewhereIsRefused)
{
    for (const char* path :
         {"a/../b", "..", "a b", "a\\b", "a?x=1", "a#x", "%2e%2e/a"}) {
        const std::string text =
            "https://digiradio.michelebigi.it/" + std::string(path);
        EXPECT_FALSE(SiteUrl::make(text).has_value()) << text;
    }
}

// uses-cert: stamp GOLD BFDA-BECC-D8D2-BE6E
TEST(SiteUrl, AReleaseFileLiesInTheReleaseFolder)
{
    EXPECT_TRUE(SiteUrl::ofRelease(api_test::kImageUrl).has_value());
    for (const char* text :
         {"https://digiradio.michelebigi.it/digiradio.bin",
          "https://digiradio.michelebigi.it/firmware/v1/a.bin",
          "https://digiradio.michelebigi.it/firmware/v2/",
          "https://digiradio.michelebigi.it/firmware/v2/../a.bin",
          "http://digiradio.michelebigi.it/firmware/v2/a.bin"}) {
        EXPECT_FALSE(SiteUrl::ofRelease(text).has_value()) << text;
    }
}
