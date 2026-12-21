// uses-cert: stamp-file GOLD F171-BC1D-1BD0-E1DE
/// @file
/// Host tests of the core functions and of the flash regions.

#include <algorithm>
#include <cstdint>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

#include "core/crc32.hpp"
#include "core/eui64_parse.hpp"
#include "core/flash_region.hpp"
#include "core/levels.hpp"
#include "core/text_size.hpp"
#include "functions_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

static_assert(sizeOf(kSampleText) == Size<bytes>{kSampleTextBytes});
static_assert(!parseEui64(kZeroEui).has_value());
static_assert(!std::is_default_constructible_v<FlashRegion>);
static_assert(
    !std::is_constructible_v<FlashRegion, FlashOffset, Size<bytes>>);

/// The region of the sample length that starts at this many bytes.
// uses-cert: stamp GOLD D814-CF42-3A90-04AF
FlashRegion regionAt(std::int64_t start)
{
    return FlashRegion::make(FlashOffset{Size<bytes>{start}},
                             Size<bytes>{kRegionLength})
        .value();
}

// uses-cert: stamp GOLD 2DF2-A82C-A6DB-1806
TEST(CoreCrc32, MatchesTheStandardCheckValue)
{
    const std::vector<std::uint8_t> input(kCrc32CheckInput.begin(),
                                          kCrc32CheckInput.end());
    EXPECT_EQ(crc32(input), Crc32{kCrc32CheckValue});
}

// uses-cert: stamp GOLD 745D-3F50-E5DB-FC09
TEST(CoreCrc32, GivesZeroForNoBytes)
{
    EXPECT_EQ(crc32({}), Crc32{0});
}

// uses-cert: stamp GOLD 62F0-8164-C34B-8906
TEST(Shifted, AddsTheGainToThePowerLevel)
{
    const Level<dBm> threshold{kThreshold};
    EXPECT_EQ(shifted(threshold, Level<dB>{kHysteresis}),
              Level<dBm>{kRaisedThreshold});
    EXPECT_EQ(shifted(threshold, Level<dB>{-kHysteresis}),
              Level<dBm>{kLoweredThreshold});
}

// uses-cert: stamp GOLD C769-0E3E-B35B-FDDC
TEST(SizeOf, CountsTheBytesOfATextAndOfNothing)
{
    EXPECT_EQ(sizeOf(kSampleText), Size<bytes>{kSampleTextBytes});
    EXPECT_EQ(sizeOf({}), Size<bytes>{0});
}

// uses-cert: stamp GOLD 2FE6-5C11-32F0-320C
TEST(ParseEui64, KeepsTheBytesOfAnIdentifier)
{
    const auto identifier = parseEui64(kSampleEui);
    ASSERT_TRUE(identifier.has_value());
    EXPECT_TRUE(std::ranges::equal(identifier->bytes(), kSampleEui));
}

// uses-cert: stamp GOLD 30C6-E796-C1C6-A454
TEST(ParseEui64, RefusesABlankRead)
{
    EXPECT_EQ(parseEui64(kZeroEui).error(), IdError::Blank);
    EXPECT_EQ(parseEui64(kErasedEui).error(), IdError::Blank);
}

// uses-cert: stamp GOLD 5EE4-D83D-CE8A-8124
TEST(FlashRegion, RefusesAnEmptyOrNegativeLength)
{
    const FlashOffset start{Size<bytes>{kRegionStart}};
    EXPECT_EQ(FlashRegion::make(start, Size<bytes>{0}).error(),
              RangeError::BelowMin);
    EXPECT_EQ(FlashRegion::make(start, Size<bytes>{kNegativeLength}).error(),
              RangeError::BelowMin);
}

// uses-cert: stamp GOLD 4AE5-D326-E15F-5480
TEST(FlashRegion, ReportsItsStartLengthAndEnd)
{
    const FlashRegion region = regionAt(kRegionStart);
    EXPECT_EQ(region.start().fromOrigin(), Size<bytes>{kRegionStart});
    EXPECT_EQ(region.length(), Size<bytes>{kRegionLength});
    EXPECT_EQ(region.end() - region.start(), region.length());
}

// uses-cert: stamp GOLD 95FF-D69B-81B5-3732
TEST(FlashRegion, ContainsItsFirstAndLastByteOnly)
{
    const FlashRegion region = regionAt(kRegionStart);
    const Size<bytes> one{1};
    EXPECT_TRUE(region.contains(region.start()));
    EXPECT_TRUE(region.contains(region.end() - one));
    EXPECT_FALSE(region.contains(region.start() - one));
    EXPECT_FALSE(region.contains(region.end()));
}

// uses-cert: stamp GOLD 4001-3F2C-F0F2-D1CF
TEST(FlashRegion, OverlapsOnlyWhenAByteIsShared)
{
    const FlashRegion region = regionAt(kRegionStart);
    const FlashRegion after = regionAt(kRegionStart + kRegionLength);
    const FlashRegion before = regionAt(kRegionStart - kRegionLength);
    const FlashRegion straddling = regionAt(kRegionStart + 1);
    EXPECT_FALSE(region.overlaps(after));
    EXPECT_FALSE(region.overlaps(before));
    EXPECT_TRUE(region.overlaps(straddling));
    EXPECT_TRUE(straddling.overlaps(region));
    EXPECT_TRUE(region.overlaps(region));
}

}  // namespace
