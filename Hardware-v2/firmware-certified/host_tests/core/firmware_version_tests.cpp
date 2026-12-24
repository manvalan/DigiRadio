// uses-cert: stamp-file GOLD 18C3-D453-72D0-082C
/// @file
/// Host tests of the firmware version.

#include <type_traits>

#include <gtest/gtest.h>

#include "core/firmware_version.hpp"
#include "firmware_version_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

static_assert(!std::is_default_constructible_v<FirmwareVersion>);
static_assert(!std::is_convertible_v<std::string_view, FirmwareVersion>);
static_assert(std::is_trivially_copyable_v<FirmwareVersion>);
static_assert(FirmwareVersion{VersionPart{kMajor}, VersionPart{kMinor},
                              VersionPart{kPatch}}
                  .patch()
                  .value() == kPatch);

// uses-cert: stamp GOLD 5CE0-4CF6-9280-6F74
TEST(FirmwareVersion, ParsesThreeNumbers)
{
    const auto version = FirmwareVersion::parse(kVersionText);
    ASSERT_TRUE(version.has_value());
    EXPECT_EQ(version->major().value(), kMajor);
    EXPECT_EQ(version->minor().value(), kMinor);
    EXPECT_EQ(version->patch().value(), kPatch);
}

// uses-cert: stamp GOLD 016D-5849-8F11-B5D8
TEST(FirmwareVersion, ParsesTheLargestNumbers)
{
    const auto version = FirmwareVersion::parse(kLargestText);
    ASSERT_TRUE(version.has_value());
    EXPECT_EQ(version->major().value(), kLargestPart);
    EXPECT_EQ(version->patch().value(), kLargestPart);
}

// uses-cert: stamp GOLD 1835-F73E-86BA-BBF0
TEST(FirmwareVersion, RefusesMalformedTexts)
{
    for (const auto text : kMalformedTexts) {
        const auto version = FirmwareVersion::parse(text);
        ASSERT_FALSE(version.has_value()) << text;
        EXPECT_EQ(version.error(), VersionError::Malformed) << text;
    }
}

// uses-cert: stamp GOLD 179E-C069-C8D7-C8ED
TEST(FirmwareVersion, RefusesANumberThatIsTooLarge)
{
    for (const auto text : kTooLargeTexts) {
        const auto version = FirmwareVersion::parse(text);
        ASSERT_FALSE(version.has_value()) << text;
        EXPECT_EQ(version.error(), VersionError::PartTooLarge) << text;
    }
}

// uses-cert: stamp GOLD 77FF-281F-C31F-162A
TEST(FirmwareVersion, OrdersReleasesByNumber)
{
    const auto older = FirmwareVersion::parse(kOlderText);
    const auto newer = FirmwareVersion::parse(kNewerText);
    const auto nextMinor = FirmwareVersion::parse(kNextMinorText);
    EXPECT_LT(older.value(), newer.value());
    EXPECT_LT(newer.value(), nextMinor.value());
    EXPECT_EQ(older.value(), FirmwareVersion::parse(kOlderText).value());
}

}  // namespace
