// uses-cert: stamp-file GOLD F961-5C18-5120-5A9D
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

// uses-cert: stamp GOLD 13B6-CF0B-DC48-2D47
TEST(FirmwareVersion, ParsesThreeNumbers)
{
    const auto version = FirmwareVersion::parse(kVersionText);
    ASSERT_TRUE(version.has_value());
    EXPECT_EQ(version->major().value(), kMajor);
    EXPECT_EQ(version->minor().value(), kMinor);
    EXPECT_EQ(version->patch().value(), kPatch);
}

// uses-cert: stamp GOLD 6B00-95B6-399E-3637
TEST(FirmwareVersion, ParsesTheLargestNumbers)
{
    const auto version = FirmwareVersion::parse(kLargestText);
    ASSERT_TRUE(version.has_value());
    EXPECT_EQ(version->major().value(), kLargestPart);
    EXPECT_EQ(version->patch().value(), kLargestPart);
}

// uses-cert: stamp GOLD A01C-0656-9B3B-3A1F
TEST(FirmwareVersion, RefusesMalformedTexts)
{
    for (const auto text : kMalformedTexts) {
        const auto version = FirmwareVersion::parse(text);
        ASSERT_FALSE(version.has_value()) << text;
        EXPECT_EQ(version.error(), VersionError::Malformed) << text;
    }
}

// uses-cert: stamp GOLD 3A99-C8B6-9F88-E8A8
TEST(FirmwareVersion, RefusesANumberThatIsTooLarge)
{
    for (const auto text : kTooLargeTexts) {
        const auto version = FirmwareVersion::parse(text);
        ASSERT_FALSE(version.has_value()) << text;
        EXPECT_EQ(version.error(), VersionError::PartTooLarge) << text;
    }
}

// uses-cert: stamp GOLD 8CD0-8777-2ABF-4909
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
