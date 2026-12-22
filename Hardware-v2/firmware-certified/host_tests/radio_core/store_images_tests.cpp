// uses-cert: stamp-file GOLD 1A25-E835-37D7-8485
/// @file
/// Host tests of the images of the store.

#include <gtest/gtest.h>

#include "fake_flash_reader.hpp"
#include "radio/image_verifier.hpp"
#include "radio/store_images.hpp"

namespace {

/// Whether the image can be loaded, or why not.
// uses-cert: stamp GOLD CB15-8473-15EE-EA3D
radio::RadioStatus check(const radio::IImageSource& image)
{
    std::array<std::uint8_t, radio_test::kImageSizes[0]> scratch{};
    return radio::ImageVerifier::verify(image, scratch);
}

}  // namespace

/// Each band gets its own image of the store.
// uses-cert: stamp GOLD 3EB9-DAF2-F407-C934
TEST(StoreImages, GivesTheImagesOfTheHeader)
{
    const radio_test::FakeFlashReader flash;
    const radio::StoreImages store(flash);
    const radio::BootImages images = store.images();
    EXPECT_EQ(images.patch.size(), radio_test::kImageSizes[0]);
    EXPECT_EQ(images.dab.size(), radio_test::kImageSizes[1]);
    EXPECT_EQ(images.fm.size(), radio_test::kImageSizes[2]);
    EXPECT_TRUE(check(images.patch).has_value());
    EXPECT_TRUE(check(images.fm).has_value());
    EXPECT_TRUE(check(images.dab).has_value());
}

/// Erased flash holds no image.
// uses-cert: stamp GOLD B880-8A41-B41A-2276
TEST(StoreImages, NoHeaderMeansNoImage)
{
    radio_test::FakeFlashReader flash;
    flash.erase();
    const radio::StoreImages store(flash);
    const radio::RadioStatus patch = check(store.images().patch);
    ASSERT_FALSE(patch.has_value());
    EXPECT_EQ(patch.error(), radio::RadioError::ImageMissing);
}
