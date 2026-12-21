// uses-cert: stamp-file GOLD 77B0-52EB-0FBC-E8A7
/// @file
/// Reading of the header of the image store.

#include "radio/image_store_header.hpp"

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

// uses-cert: stamp GOLD 5395-F42A-5CCE-A126
RadioResult<StoreHeader> parseStoreHeader(
    std::span<const std::uint8_t> bytes) noexcept
{
    StoreHeader::Entries entries{};
    for (std::size_t i = 0; i < kStoreBlobCount; ++i) {
        entries[i] = entryAt(bytes, i);
    }
    return StoreHeader(entries);
}

}  // namespace radio
