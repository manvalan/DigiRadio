// uses-cert: stamp-file GOLD 19DB-267C-55F6-EAB2
/// @file
/// Host tests of the check of an image against its CRC-32.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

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
