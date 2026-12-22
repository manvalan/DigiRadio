// uses-cert: stamp-file GOLD 850C-17C1-1E33-2167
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
// uses-cert: stamp GOLD 2CC0-2F1F-531C-BCB8
TEST(StoreImageSource, ReportsTheEntry)
{
    const radio_test::FakeFlashReader flash;
    const radio::StoreImageSource source(flash, kPatch);
    EXPECT_EQ(source.size(), kPatch.size);
    EXPECT_EQ(source.expectedCrc(), kPatch.crc32);
}

/// Offsets count from the start of the image, not of the store.
// uses-cert: stamp GOLD 8D02-1033-3DC5-191A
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
// uses-cert: stamp GOLD F18C-1ECC-225D-2B90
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
