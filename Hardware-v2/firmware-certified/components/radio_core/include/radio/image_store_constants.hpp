// uses-cert: stamp-file GOLD 0884-27F8-C1E3-E0BC
/// @file
/// Place and format of the Si4684 image store: the legacy BlobStore layout
/// in flash that the partition table leaves unused. Format numbers are
/// little-endian 32-bit words.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio {

/// Flash erase unit. The header owns the first one and every image starts
/// on a multiple of it.
constexpr std::uint32_t kStoreSectorSize = 4096;

/// Bytes of the store header.
constexpr std::size_t kStoreHeaderSize = 64;

/// Images in the store.
constexpr std::size_t kStoreBlobCount = 3;

/// First bytes of a store header: "DRSI4684".
constexpr std::array<std::uint8_t, 8> kStoreMagic = {
    'D', 'R', 'S', 'I', '4', '6', '8', '4'};

/// Format version this code reads.
constexpr std::uint32_t kStoreFormatVersion = 1;

/// Position of the format version in the header.
constexpr std::size_t kStoreVersionAt = 8;

/// Position of the first image entry in the header.
constexpr std::size_t kStoreEntriesAt = 12;

/// Bytes of one entry: offset, size and CRC-32.
constexpr std::size_t kStoreEntryBytes = 12;

/// Position of the size inside an entry.
constexpr std::size_t kEntrySizeAt = 4;

/// Position of the CRC-32 inside an entry.
constexpr std::size_t kEntryCrcAt = 8;

/// Position of the CRC-32 of the header: it covers the bytes before it.
constexpr std::size_t kStoreHeaderCrcAt =
    kStoreEntriesAt + kStoreBlobCount * kStoreEntryBytes;

/// Bytes of a 32-bit word.
constexpr std::size_t kWordBytes = 4;

static_assert(kStoreHeaderCrcAt + kWordBytes <= kStoreHeaderSize);

/// CRC-32 (zlib, IEEE 802.3) in reflected form: polynomial, initial value
/// of the register and value folded into the result.
constexpr std::uint32_t kImageCrcPolynomial = 0xEDB88320;
constexpr std::uint32_t kImageCrcInitial = 0xFFFFFFFF;
constexpr std::uint32_t kImageCrcXorOut = 0xFFFFFFFF;

}  // namespace radio
