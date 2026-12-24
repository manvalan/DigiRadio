// uses-cert: stamp-file GOLD E4E3-A237-CBF9-80EA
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
// uses-cert: stamp GOLD 1757-CF1B-4277-5B55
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
// uses-cert: stamp GOLD E0E6-D54A-C40D-1D24
void expectNoStore(std::span<const std::uint8_t> bytes)
{
    const auto header = radio::parseStoreHeader(bytes);
    ASSERT_FALSE(header.has_value());
    EXPECT_EQ(header.error(), radio::RadioError::ImageMissing);
}

/// The legacy header with one word replaced.
// uses-cert: stamp GOLD 8FE6-AB03-7358-113E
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
// uses-cert: stamp GOLD 8B16-F3BD-CB80-E79A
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
// uses-cert: stamp GOLD 2E77-B50F-DDCF-41E5
std::size_t fieldAt(radio::BlobId id, std::size_t field)
{
    return radio::kStoreEntriesAt +
           static_cast<std::size_t>(id) * radio::kStoreEntryBytes + field;
}

/// Asserts that an entry with this offset is refused.
// uses-cert: stamp GOLD B97D-059D-1D0A-7CE3
void expectBadOffset(std::uint32_t offset)
{
    expectNoStore(
        resealedWith(fieldAt(radio::BlobId::DabImage, 0), offset));
}

/// Asserts that an entry of this image with this size is refused.
// uses-cert: stamp GOLD 873A-831A-A4A1-F3AC
void expectBadSize(radio::BlobId id, std::uint32_t size)
{
    expectNoStore(resealedWith(fieldAt(id, radio::kEntrySizeAt), size));
}

}  // namespace

/// Erased flash reads all ones: there is no store.
// uses-cert: stamp GOLD A47D-9CF7-3BF2-CD60
TEST(ImageStoreHeader, ErasedFlashHasNoImage)
{
    std::array<std::uint8_t, radio::kStoreHeaderSize> erased{};
    erased.fill(radio_test::kErasedByte);
    expectNoStore(erased);
}

/// Fewer bytes than a header cannot describe a store.
// uses-cert: stamp GOLD A008-05C6-9BAB-9F50
TEST(ImageStoreHeader, ShortReadHasNoImage)
{
    expectNoStore(std::span(radio_test::kLegacyHeader)
                      .first(radio::kStoreHeaderSize - 1));
}

/// A format version this code does not know is not read.
// uses-cert: stamp GOLD 9BEE-E36B-5F57-3B71
TEST(ImageStoreHeader, UnknownVersionIsRefused)
{
    expectNoStore(resealedWith(radio::kStoreVersionAt,
                               radio_test::kUnknownVersion));
}

/// A header whose CRC does not match its bytes is not read.
// uses-cert: stamp GOLD ADB3-F7E1-7C42-8BD0
TEST(ImageStoreHeader, DamagedHeaderIsRefused)
{
    expectNoStore(headerWith(radio::kStoreEntriesAt,
                             radio_test::kImageOffsets.back()));
}

/// An image must start after the header, on a sector, inside the store.
// uses-cert: stamp GOLD 2FC5-8ECE-8C8B-0C73
TEST(ImageStoreHeader, BadOffsetIsRefused)
{
    expectBadOffset(radio_test::kOffsetInHeader);
    expectBadOffset(radio_test::kUnalignedOffset);
    expectBadOffset(radio_test::kOffsetPastStore);
}

/// An image must have bytes and end inside the store.
// uses-cert: stamp GOLD 1A5C-9E26-1F81-38EE
TEST(ImageStoreHeader, BadSizeIsRefused)
{
    expectBadSize(radio::BlobId::DabImage, radio_test::kNoSize);
    expectBadSize(radio::BlobId::DabImage, radio_test::kSizePastStore);
    expectBadSize(radio::BlobId::DabImage, radio_test::kWrappingSize);
}

/// Two images must not share bytes. The legacy layout never does.
// uses-cert: stamp GOLD D76D-7B6B-965C-0605
TEST(ImageStoreHeader, OverlappingImagesAreRefused)
{
    expectBadSize(radio::BlobId::RomPatch, radio_test::kOverlappingSize);
}
