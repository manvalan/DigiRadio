// uses-cert: stamp-file GOLD 3EA1-39FC-7910-4898
/// @file
/// Host tests of the check of an image against its CRC-32.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "store_test_values.hpp"
#include "fake_flash_reader.hpp"
#include "image_test_constants.hpp"
#include "radio/image_store_header.hpp"
#include "radio/image_verifier.hpp"
#include "radio/store_image_source.hpp"

namespace {

/// Verifies one image of the fake store, as the legacy header places it,
/// with a scratch buffer much smaller than the image.
// uses-cert: stamp GOLD FD09-18D7-D2D2-1BFE
radio::RadioStatus verifyImage(const radio_test::FakeFlashReader& flash,
                               radio::BlobId id)
{
    const auto header = radio::parseStoreHeader(radio_test::kLegacyHeader);
    const radio::StoreImageSource source(flash, header.value().entry(id));
    std::array<std::uint8_t, radio_test::kWindow> scratch{};
    return radio::ImageVerifier::verify(source, scratch);
}

}  // namespace

/// The images the legacy firmware stored pass the check.
// uses-cert: stamp GOLD 6BB3-CAF3-9100-7531
TEST(ImageVerifier, AcceptsTheStoredImages)
{
    const radio_test::FakeFlashReader flash;
    EXPECT_TRUE(verifyImage(flash, radio::BlobId::RomPatch).has_value());
    EXPECT_TRUE(verifyImage(flash, radio::BlobId::DabImage).has_value());
    EXPECT_TRUE(verifyImage(flash, radio::BlobId::FmImage).has_value());
}

/// One changed byte is enough to refuse the image.
// uses-cert: stamp GOLD A02D-8BFF-E314-F9C4
TEST(ImageVerifier, RefusesAChangedImage)
{
    radio_test::FakeFlashReader flash;
    flash.flip(radio_test::kMidSecondImage);
    const auto result = verifyImage(flash, radio::BlobId::DabImage);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ImageCorrupt);
}

/// An image of size 0 is no image, whatever CRC it claims.
// uses-cert: stamp GOLD 999D-7637-3F9F-7780
TEST(ImageVerifier, EmptyImageIsMissing)
{
    const radio_test::FakeFlashReader flash;
    const radio::StoreImageSource source(
        flash, {.offset =
                    radio_test::storeAt(radio_test::kImageOffsets[0]),
                .size = radio_test::sizeOf(0),
                .crc32 = radio_test::crcOf(0)});
    std::array<std::uint8_t, radio_test::kWindow> scratch{};
    const auto result = radio::ImageVerifier::verify(source, scratch);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ImageMissing);
}

/// A flash that stops giving bytes in the middle of an image is a bus
/// failure, not a corrupt image.
// uses-cert: stamp GOLD B5FA-0754-27A1-92E5
TEST(ImageVerifier, ShortReadHalfwayIsABusError)
{
    radio_test::FakeFlashReader flash;
    flash.cutAt(radio_test::kMidSecondImage);
    const auto result = verifyImage(flash, radio::BlobId::DabImage);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
}

/// With no room to read into, the check cannot run.
// uses-cert: stamp GOLD ACFC-A022-35D0-8E46
TEST(ImageVerifier, EmptyScratchIsABadArgument)
{
    const radio_test::FakeFlashReader flash;
    const radio::StoreImageSource source(
        flash, {.offset = radio_test::storeAt(radio_test::kImageOffsets[0]),
                .size = radio_test::sizeOf(radio_test::kImageSizes[0]),
                .crc32 = radio_test::crcOf(radio_test::kImageCrcs[0])});
    const auto result = radio::ImageVerifier::verify(source, {});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::BadArgument);
}
