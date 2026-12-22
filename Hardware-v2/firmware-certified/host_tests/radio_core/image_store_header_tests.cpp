// uses-cert: stamp-file GOLD F855-EC86-F797-51C8
/// @file
/// Host tests of the reading of the image store header.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include <gtest/gtest.h>

#include "store_test_values.hpp"
#include "image_test_constants.hpp"
#include "radio/image_crc32.hpp"
#include "radio/image_store_header.hpp"
#include "radio/radio_constants.hpp"

/// A header written by the legacy firmware is read as it was written.
// uses-cert: stamp GOLD D3C3-F56F-C81B-3632
TEST(ImageStoreHeader, ReadsTheLegacyLayout)
{
    const auto header = radio::parseStoreHeader(radio_test::kLegacyHeader);
    ASSERT_TRUE(header.has_value());
    for (std::size_t i = 0; i < radio::kStoreBlobCount; ++i) {
        const auto entry = header->entry(static_cast<radio::BlobId>(i));
        EXPECT_EQ(entry.offset,
                  radio_test::storeAt(radio_test::kImageOffsets[i]));
        EXPECT_EQ(entry.size,
                  radio_test::sizeOf(radio_test::kImageSizes[i]));
        EXPECT_EQ(entry.crc32,
                  radio_test::crcOf(radio_test::kImageCrcs[i]));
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
// uses-cert: stamp GOLD C96B-AAF9-2A7A-0568
std::array<std::uint8_t, radio::kStoreHeaderSize> resealedWith(
    std::size_t at, std::uint32_t word)
{
    auto bytes = headerWith(at, word);
    radio::Crc32Accumulator crc;
    crc.update(std::span(bytes).first(radio::kStoreHeaderCrcAt));
    for (std::size_t i = 0; i < radio::kWordBytes; ++i) {
        bytes[radio::kStoreHeaderCrcAt + i] = static_cast<std::uint8_t>(
            crc.value().value() >> (radio::kBitsPerByte * i));
    }
    return bytes;
}

/// Position in the header of one field of one entry.
// uses-cert: stamp GOLD FB8D-E4F6-8451-0AEC
std::size_t fieldAt(radio::BlobId id, std::size_t field)
{
    return radio::kStoreEntriesAt +
           static_cast<std::size_t>(id) * radio::kStoreEntryBytes + field;
}

/// Asserts that an entry with this offset is refused.
// uses-cert: stamp GOLD 1597-C94B-E05B-B558
void expectBadOffset(std::uint32_t offset)
{
    expectNoStore(
        resealedWith(fieldAt(radio::BlobId::DabImage, 0), offset));
}

/// Asserts that an entry of this image with this size is refused.
// uses-cert: stamp GOLD F562-7E3D-A345-3C30
void expectBadSize(radio::BlobId id, std::uint32_t size)
{
    expectNoStore(resealedWith(fieldAt(id, radio::kEntrySizeAt), size));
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

/// An image must start after the header, on a sector, inside the store.
// uses-cert: stamp GOLD A359-A3E6-83A2-A139
TEST(ImageStoreHeader, BadOffsetIsRefused)
{
    expectBadOffset(radio_test::kOffsetInHeader);
    expectBadOffset(radio_test::kUnalignedOffset);
    expectBadOffset(radio_test::kOffsetPastStore);
}

/// An image must have bytes and end inside the store.
// uses-cert: stamp GOLD 8077-88AD-C2D5-80CF
TEST(ImageStoreHeader, BadSizeIsRefused)
{
    expectBadSize(radio::BlobId::DabImage, radio_test::kNoSize);
    expectBadSize(radio::BlobId::DabImage, radio_test::kSizePastStore);
    expectBadSize(radio::BlobId::DabImage, radio_test::kWrappingSize);
}

/// Two images must not share bytes. The legacy layout never does.
// uses-cert: stamp GOLD 62CC-9932-6B28-CDAC
TEST(ImageStoreHeader, OverlappingImagesAreRefused)
{
    expectBadSize(radio::BlobId::RomPatch, radio_test::kOverlappingSize);
}
