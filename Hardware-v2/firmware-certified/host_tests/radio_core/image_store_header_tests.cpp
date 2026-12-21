// uses-cert: stamp-file GOLD 84AD-DF9A-00D5-67AC
/// @file
/// Host tests of the reading of the image store header.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include <gtest/gtest.h>

#include "image_test_constants.hpp"
#include "radio/image_crc32.hpp"
#include "radio/image_store_header.hpp"
#include "radio/radio_constants.hpp"

/// A header written by the legacy firmware is read as it was written.
// uses-cert: stamp GOLD 7FBD-8B84-F152-E64D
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

namespace {

/// Asserts that the bytes are refused as a store without images.
// uses-cert: stamp GOLD 002C-7C60-25B2-B754
void expectNoStore(std::span<const std::uint8_t> bytes)
{
    const auto header = radio::parseStoreHeader(bytes);
    ASSERT_FALSE(header.has_value());
    EXPECT_EQ(header.error(), radio::RadioError::ImageMissing);
}

/// The legacy header with one word replaced.
// uses-cert: stamp GOLD 814B-C098-0CF1-F00C
std::array<std::uint8_t, radio::kStoreHeaderSize> headerWith(
    std::size_t at, std::uint32_t word)
{
    auto bytes = radio_test::kLegacyHeader;
    for (std::size_t i = 0; i < radio::kWordBytes; ++i) {
        bytes[at + i] = static_cast<std::uint8_t>(
            word >> (radio::kBitsPerByte * i));
    }
    return bytes;
}

/// The legacy header with one word replaced and the header CRC redone, so
/// that only the replaced word can be the reason to refuse it.
// uses-cert: stamp GOLD 09D5-81A9-93E2-D105
std::array<std::uint8_t, radio::kStoreHeaderSize> resealedWith(
    std::size_t at, std::uint32_t word)
{
    auto bytes = headerWith(at, word);
    radio::Crc32 crc;
    crc.update(std::span(bytes).first(radio::kStoreHeaderCrcAt));
    for (std::size_t i = 0; i < radio::kWordBytes; ++i) {
        bytes[radio::kStoreHeaderCrcAt + i] = static_cast<std::uint8_t>(
            crc.value() >> (radio::kBitsPerByte * i));
    }
    return bytes;
}

}  // namespace

/// Erased flash reads all ones: there is no store.
// uses-cert: stamp GOLD F9D7-4C8F-8EF8-583E
TEST(ImageStoreHeader, ErasedFlashHasNoImage)
{
    std::array<std::uint8_t, radio::kStoreHeaderSize> erased{};
    erased.fill(radio_test::kErasedByte);
    expectNoStore(erased);
}

/// Fewer bytes than a header cannot describe a store.
// uses-cert: stamp GOLD 4583-32C8-0342-BDD3
TEST(ImageStoreHeader, ShortReadHasNoImage)
{
    expectNoStore(std::span(radio_test::kLegacyHeader)
                      .first(radio::kStoreHeaderSize - 1));
}

/// A format version this code does not know is not read.
// uses-cert: stamp GOLD 53DA-21E7-950A-8683
TEST(ImageStoreHeader, UnknownVersionIsRefused)
{
    expectNoStore(resealedWith(radio::kStoreVersionAt,
                               radio_test::kUnknownVersion));
}

/// A header whose CRC does not match its bytes is not read.
// uses-cert: stamp GOLD 51BC-952F-D572-7DDB
TEST(ImageStoreHeader, DamagedHeaderIsRefused)
{
    expectNoStore(headerWith(radio::kStoreEntriesAt,
                             radio_test::kImageOffsets.back()));
}
