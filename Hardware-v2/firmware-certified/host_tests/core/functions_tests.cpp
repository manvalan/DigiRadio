// uses-cert: stamp-file GOLD AAA2-093A-A3D6-E932
/// @file
/// Host tests of the core functions and of the flash regions.

#include <algorithm>
#include <cstdint>
#include <type_traits>

#include <gtest/gtest.h>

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
// uses-cert: stamp GOLD 55AB-6989-5D69-B17B
FlashRegion regionAt(std::int64_t start)
{
    return FlashRegion::make(FlashOffset{Size<bytes>{start}},
                             Size<bytes>{kRegionLength})
        .value();
}

// uses-cert: stamp GOLD 8D76-E3EB-892E-6752
TEST(Shifted, AddsTheGainToThePowerLevel)
{
    const Level<dBm> threshold{kThreshold};
    EXPECT_EQ(shifted(threshold, Level<dB>{kHysteresis}),
              Level<dBm>{kRaisedThreshold});
    EXPECT_EQ(shifted(threshold, Level<dB>{-kHysteresis}),
              Level<dBm>{kLoweredThreshold});
}

// uses-cert: stamp GOLD 639D-68FF-CD85-82F9
TEST(SizeOf, CountsTheBytesOfATextAndOfNothing)
{
    EXPECT_EQ(sizeOf(kSampleText), Size<bytes>{kSampleTextBytes});
    EXPECT_EQ(sizeOf({}), Size<bytes>{0});
}

// uses-cert: stamp GOLD E7BB-89A6-74F8-B0B4
TEST(ParseEui64, KeepsTheBytesOfAnIdentifier)
{
    const auto identifier = parseEui64(kSampleEui);
    ASSERT_TRUE(identifier.has_value());
    EXPECT_TRUE(std::ranges::equal(identifier->bytes(), kSampleEui));
}

// uses-cert: stamp GOLD E17B-F391-0A2C-EF20
TEST(ParseEui64, RefusesABlankRead)
{
    EXPECT_EQ(parseEui64(kZeroEui).error(), IdError::Blank);
    EXPECT_EQ(parseEui64(kErasedEui).error(), IdError::Blank);
}

// uses-cert: stamp GOLD 7FCB-CE36-63DA-8959
TEST(FlashRegion, RefusesAnEmptyOrNegativeLength)
{
    const FlashOffset start{Size<bytes>{kRegionStart}};
    EXPECT_EQ(FlashRegion::make(start, Size<bytes>{0}).error(),
              RangeError::BelowMin);
    EXPECT_EQ(FlashRegion::make(start, Size<bytes>{kNegativeLength}).error(),
              RangeError::BelowMin);
}

// uses-cert: stamp GOLD 8515-2ADE-D681-BF95
TEST(FlashRegion, ReportsItsStartLengthAndEnd)
{
    const FlashRegion region = regionAt(kRegionStart);
    EXPECT_EQ(region.start().fromOrigin(), Size<bytes>{kRegionStart});
    EXPECT_EQ(region.length(), Size<bytes>{kRegionLength});
    EXPECT_EQ(region.end() - region.start(), region.length());
}

// uses-cert: stamp GOLD 89E1-673B-5FC7-E8B9
TEST(FlashRegion, ContainsItsFirstAndLastByteOnly)
{
    const FlashRegion region = regionAt(kRegionStart);
    const Size<bytes> one{1};
    EXPECT_TRUE(region.contains(region.start()));
    EXPECT_TRUE(region.contains(region.end() - one));
    EXPECT_FALSE(region.contains(region.start() - one));
    EXPECT_FALSE(region.contains(region.end()));
}

// uses-cert: stamp GOLD 34AD-8281-9EF0-C416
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
