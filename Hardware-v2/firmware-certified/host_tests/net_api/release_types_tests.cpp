// uses-cert: stamp-file GOLD B42E-11D4-06F2-74EC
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

// uses-cert: stamp GOLD 9A25-3330-CA85-E648
TEST(ImageDigest, SixtyFourLowercaseDigitsAreItsBytes)
{
    const auto digest = ImageDigest::fromHex(api_test::kDigestHex);

    ASSERT_TRUE(digest.has_value());
    EXPECT_EQ(digest->hex(), api_test::kDigestHex);
}

// uses-cert: stamp GOLD C722-33F4-51B3-9A9E
TEST(ImageDigest, TheBytesGiveTheSameDigestAsTheirText)
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    raw.fill(api_test::kDigestLastByte);

    const ImageDigest digest{core::Sha256Digest{raw}};

    EXPECT_EQ(digest.hex(), api_test::kOtherDigestHex);
    EXPECT_EQ(digest, ImageDigest::fromHex(api_test::kOtherDigestHex));
}

// uses-cert: stamp GOLD 9C33-CEEA-3495-4755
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

// uses-cert: stamp GOLD DCF0-E7D5-B742-48D0
TEST(PrintableName, OneToThirtyOnePrintableCharactersAreAName)
{
    const std::string longest(api_test::kLongestReleaseName, 'v');

    EXPECT_EQ(ImageVersion::make("1.2.0-3-gabc")->text(), "1.2.0-3-gabc");
    EXPECT_EQ(ProjectName::make(longest)->text(), longest);
    EXPECT_TRUE(ImageVersion::make("a b~").has_value());
}

// uses-cert: stamp GOLD CC37-A329-2581-291D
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

// uses-cert: stamp GOLD DE0B-52A4-1477-019C
TEST(BoardModel, TheOnlyBoardIsDigiRadioV2)
{
    EXPECT_EQ(api::boardName(api::BoardModel::DigiRadioV2), "digiradio-v2");
    EXPECT_EQ(api::boardOfName("digiradio-v2"),
              api::BoardModel::DigiRadioV2);
    EXPECT_FALSE(api::boardOfName("digiradio-v1").has_value());
}

// uses-cert: stamp GOLD 9E5E-EE68-5B92-5D3E
TEST(SiteUrl, APathOfTheSiteIsAUrl)
{
    const auto url =
        SiteUrl::make("https://digiradio.michelebigi.it/firmware/v2/m.json");

    ASSERT_TRUE(url.has_value());
    EXPECT_EQ(url->text(),
              "https://digiradio.michelebigi.it/firmware/v2/m.json");
    EXPECT_TRUE(SiteUrl::make("https://digiradio.michelebigi.it/").has_value());
}

// uses-cert: stamp GOLD 21B7-ED23-4C4B-CB05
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

// uses-cert: stamp GOLD 06B6-D07E-A07F-37A4
TEST(SiteUrl, APathThatCouldLeadElsewhereIsRefused)
{
    for (const char* path :
         {"a/../b", "..", "a b", "a\\b", "a?x=1", "a#x", "%2e%2e/a"}) {
        const std::string text =
            "https://digiradio.michelebigi.it/" + std::string(path);
        EXPECT_FALSE(SiteUrl::make(text).has_value()) << text;
    }
}

// uses-cert: stamp GOLD E722-F63E-A436-3E9F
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
