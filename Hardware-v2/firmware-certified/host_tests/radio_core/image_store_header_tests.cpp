// uses-cert: stamp-file GOLD 61BB-82D5-ABAC-8C2C
/// @file
/// Host tests of the reading of the image store header.

#include <cstddef>

#include <gtest/gtest.h>

#include "image_test_constants.hpp"
#include "radio/image_store_header.hpp"

/// A header written by the legacy firmware is read as it was written.
// uses-cert: stamp GOLD E576-2D63-1104-49DB
TEST(ImageStoreHeader, ReadsTheLegacyLayout)
{
    const auto header = radio::parseStoreHeader(radio_test::kLegacyHeader);
    ASSERT_TRUE(header.has_value());
    for (std::size_t i = 0; i < radio::kStoreBlobCount; ++i) {
        const auto entry = header->entry(static_cast<radio::BlobId>(i));
        EXPECT_EQ(entry.offset, radio_test::kImageOffsets[i]);
        EXPECT_EQ(entry.size, radio_test::kImageSizes[i]);
        EXPECT_EQ(entry.crc32, radio_test::kImageCrcs[i]);
    }
}
