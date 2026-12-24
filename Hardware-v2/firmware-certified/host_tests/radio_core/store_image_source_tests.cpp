// uses-cert: stamp-file GOLD 64DB-1B4C-FD0E-463B
/// @file
/// Host tests of the image source over the store in flash.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "store_test_values.hpp"
#include "fake_flash_reader.hpp"
#include "image_test_constants.hpp"
#include "radio/store_image_source.hpp"

namespace {

/// Entry of the first image of the fake store.
constexpr radio::BlobEntry kPatch{
    .offset = radio_test::storeAt(radio_test::kImageOffsets[0]),
    .size = radio_test::sizeOf(radio_test::kImageSizes[0]),
    .crc32 = radio_test::crcOf(radio_test::kImageCrcs[0])};

}  // namespace

/// The source reports the length and the CRC of the store entry.
// uses-cert: stamp GOLD 8C47-5E89-E753-97F2
TEST(StoreImageSource, ReportsTheEntry)
{
    const radio_test::FakeFlashReader flash;
    const radio::StoreImageSource source(flash, kPatch);
    EXPECT_EQ(source.size(), kPatch.size);
    EXPECT_EQ(source.expectedCrc(), kPatch.crc32);
}

/// Offsets count from the start of the image, not of the store.
// uses-cert: stamp GOLD 6E5E-94BB-2927-4AE2
TEST(StoreImageSource, ReadsInsideItsImage)
{
    const radio_test::FakeFlashReader flash;
    const radio::StoreImageSource source(flash, kPatch);
    std::array<std::uint8_t, radio_test::kWindow> window{};
    const auto got = source.read(radio_test::imageAt(1), window);
    ASSERT_TRUE(got.has_value());
    EXPECT_EQ(*got, radio_test::kWindow);
    EXPECT_EQ(window.front(), radio_test::kPatternStep);
}

/// A read never goes past the end of the image.
// uses-cert: stamp GOLD 161F-0EB9-7A9D-E962
TEST(StoreImageSource, StopsAtTheEndOfTheImage)
{
    const radio_test::FakeFlashReader flash;
    const radio::StoreImageSource source(flash, kPatch);
    std::array<std::uint8_t, radio_test::kWindow> window{};
    const auto got = source.read(
        radio_test::imageAt(radio_test::kNearEnd), window);
    ASSERT_TRUE(got.has_value());
    EXPECT_EQ(*got, radio_test::kLeftAtNearEnd);
    const auto after = source.read(
        radio_test::imageAt(radio_test::kImageSizes[0] + 1), window);
    ASSERT_TRUE(after.has_value());
    EXPECT_EQ(*after, 0);
}
