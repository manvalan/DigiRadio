// uses-cert: stamp-file GOLD 9A91-302E-9FE5-71D6
/// @file
/// Reading of the header of the image store.

#include "radio/image_store_header.hpp"

#include <algorithm>

#include "radio/image_crc32.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

namespace {

/// The little-endian word at a position of the header.
// uses-cert: stamp GOLD ABF6-9272-96B8-0331
std::uint32_t wordAt(std::span<const std::uint8_t> bytes,
                     std::size_t at) noexcept
{
    std::uint32_t word = 0;
    for (std::size_t i = 0; i < kWordBytes; ++i) {
        word |= std::uint32_t{bytes[at + i]} << (kBitsPerByte * i);
    }
    return word;
}

/// The entry of one image.
// uses-cert: stamp GOLD 8FE4-4FE9-A821-0910
BlobEntry entryAt(std::span<const std::uint8_t> bytes,
                  std::size_t index) noexcept
{
    const std::size_t at = kStoreEntriesAt + index * kStoreEntryBytes;
    return {.offset = wordAt(bytes, at),
            .size = wordAt(bytes, at + kEntrySizeAt),
            .crc32 = wordAt(bytes, at + kEntryCrcAt)};
}

/// Whether the CRC written in the header matches its bytes.
// uses-cert: stamp GOLD F9D3-F18D-4671-BDD2
bool hasValidCrc(std::span<const std::uint8_t> bytes) noexcept
{
    Crc32 crc;
    crc.update(bytes.first(kStoreHeaderCrcAt));
    return crc.value() == wordAt(bytes, kStoreHeaderCrcAt);
}

/// Whether the bytes are an undamaged header of this format.
// uses-cert: stamp GOLD 4B97-19CB-55EE-52C3
bool isStoreHeader(std::span<const std::uint8_t> bytes) noexcept
{
    return bytes.size() >= kStoreHeaderSize &&
           std::ranges::equal(bytes.first(kStoreMagic.size()), kStoreMagic) &&
           wordAt(bytes, kStoreVersionAt) == kStoreFormatVersion &&
           hasValidCrc(bytes);
}

/// Whether an image lies on whole sectors after the header, in the store.
// uses-cert: stamp GOLD 00E7-E572-13FF-B280
bool fitsStore(const BlobEntry& entry) noexcept
{
    return entry.size > 0 && entry.offset >= kStoreSectorSize &&
           entry.offset % kStoreSectorSize == 0 && entry.offset < kStoreSize &&
           entry.size <= kStoreSize - entry.offset;
}

/// Whether two images that fit the store share bytes.
// uses-cert: stamp GOLD 730D-F5BD-8E17-133E
bool overlap(const BlobEntry& one, const BlobEntry& other) noexcept
{
    return one.offset < other.offset + other.size &&
           other.offset < one.offset + one.size;
}

/// Whether every image fits the store and none shares bytes with another.
// uses-cert: stamp GOLD 9C40-FE62-A6BB-42E4
bool isUsable(std::span<const BlobEntry> entries) noexcept
{
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto clashes = [&](const BlobEntry& earlier) {
            return overlap(earlier, entries[i]);
        };
        if (!fitsStore(entries[i]) ||
            std::ranges::any_of(entries.first(i), clashes)) {
            return false;
        }
    }
    return true;
}

}  // namespace

// uses-cert: stamp GOLD FD9B-9557-6F8A-02EE
StoreHeader::StoreHeader(const Entries& entries) noexcept : entries_(entries)
{
}

// uses-cert: stamp GOLD 53B1-24AE-34B5-23E8
BlobEntry StoreHeader::entry(BlobId id) const noexcept
{
    return entries_[static_cast<std::size_t>(id)];
}

// uses-cert: stamp GOLD 35E0-62B6-993A-D09F
RadioResult<StoreHeader> parseStoreHeader(
    std::span<const std::uint8_t> bytes) noexcept
{
    if (!isStoreHeader(bytes)) {
        return std::unexpected(RadioError::ImageMissing);
    }
    StoreHeader::Entries entries{};
    for (std::size_t i = 0; i < kStoreBlobCount; ++i) {
        entries[i] = entryAt(bytes, i);
    }
    if (!isUsable(entries)) {
        return std::unexpected(RadioError::ImageMissing);
    }
    return StoreHeader(entries);
}

}  // namespace radio
