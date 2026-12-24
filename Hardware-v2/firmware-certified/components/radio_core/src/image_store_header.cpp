// uses-cert: stamp-file GOLD 33C9-58BB-2AEB-7BAF
/// @file
/// Reading of the header of the image store.

#include "radio/image_store_header.hpp"

#include <algorithm>

#include "core/crc32.hpp"
#include "core/flash_map.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

namespace {

/// The little-endian word at a position of the header.
// uses-cert: stamp GOLD D6A1-5A3C-96B1-56E1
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
// uses-cert: stamp GOLD 1C8D-22D7-C7AE-6841
BlobEntry entryAt(std::span<const std::uint8_t> bytes,
                  std::size_t index) noexcept
{
    const std::size_t at = kStoreEntriesAt + index * kStoreEntryBytes;
    return {.offset = StoreOffset{core::Size<core::bytes>{wordAt(bytes, at)}},
            .size = core::Size<core::bytes>{wordAt(bytes, at + kEntrySizeAt)},
            .crc32 = core::Crc32{wordAt(bytes, at + kEntryCrcAt)}};
}

/// Whether the CRC written in the header matches its bytes.
// uses-cert: stamp GOLD 14C9-1DA0-138B-4B98
bool hasValidCrc(std::span<const std::uint8_t> bytes) noexcept
{
    return core::crc32(bytes.first(kStoreHeaderCrcAt)) ==
           wordAt(bytes, kStoreHeaderCrcAt);
}

/// Whether the bytes are an undamaged header of this format.
// uses-cert: stamp GOLD 22D0-B73E-B401-4E4A
bool isStoreHeader(std::span<const std::uint8_t> bytes) noexcept
{
    return bytes.size() >= kStoreHeaderSize &&
           std::ranges::equal(bytes.first(kStoreMagic.size()), kStoreMagic) &&
           wordAt(bytes, kStoreVersionAt) == kStoreFormatVersion &&
           hasValidCrc(bytes);
}

/// Whether an image lies on whole sectors after the header, in the store.
// uses-cert: stamp GOLD 1F95-D45B-0B52-A964
bool fitsStore(const BlobEntry& entry) noexcept
{
    const std::int64_t offset = entry.offset.fromOrigin().value();
    const std::int64_t size = entry.size.value();
    const std::int64_t store = core::kImageStoreRegion.length().value();
    return size > 0 && offset >= kStoreSectorSize &&
           offset % kStoreSectorSize == 0 && offset < store &&
           size <= store - offset;
}

/// Whether two images that fit the store share bytes.
// uses-cert: stamp GOLD 5B35-290D-38E7-1628
bool overlap(const BlobEntry& one, const BlobEntry& other) noexcept
{
    return one.offset < other.offset + other.size &&
           other.offset < one.offset + one.size;
}

/// Whether every image fits the store and none shares bytes with another.
// uses-cert: stamp GOLD 8925-A1BE-4E62-9403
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

// uses-cert: stamp GOLD 065D-4FAB-2381-E805
StoreHeader::StoreHeader(const Entries& entries) noexcept : entries_(entries)
{
}

// uses-cert: stamp GOLD B5B9-F61B-7FB2-3DCF
BlobEntry StoreHeader::entry(BlobId id) const noexcept
{
    return entries_[static_cast<std::size_t>(id)];
}

// uses-cert: stamp GOLD B99D-5FBD-145D-900D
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
