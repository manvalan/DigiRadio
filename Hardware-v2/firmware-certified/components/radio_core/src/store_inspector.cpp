// uses-cert: stamp-file GOLD C206-E844-B14F-9008
/// @file
/// Reading of the state of the image store.

#include "radio/store_inspector.hpp"

#include <array>

#include "radio/image_store_header.hpp"
#include "radio/image_verifier.hpp"
#include "radio/store_image_source.hpp"

namespace radio {

namespace {

/// The header at the start of the store; an error when there is none.
// uses-cert: stamp GOLD D90C-3E22-611D-2FD0
RadioResult<StoreHeader> readHeader(const IFlashReader& flash)
{
    std::array<std::uint8_t, kStoreHeaderSize> bytes{};
    const auto got = flash.read(0, bytes);
    if (!got) {
        return std::unexpected(got.error());
    }
    return parseStoreHeader(std::span(bytes).first(*got));
}

/// Identity of one image, and whether its bytes have the CRC of the header.
// uses-cert: stamp GOLD 7124-5147-E916-2C31
ImageReport inspectImage(const IFlashReader& flash, const BlobEntry& entry,
                         std::span<std::uint8_t> scratch)
{
    const StoreImageSource image(flash, entry);
    return {.size = entry.size,
            .crc32 = entry.crc32,
            .ok = ImageVerifier::verify(image, scratch).has_value()};
}

}  // namespace

// uses-cert: stamp GOLD C9CC-DDBE-5BC0-151D
StoreReport inspectStore(const IFlashReader& flash,
                         std::span<std::uint8_t> scratch)
{
    StoreReport report{};
    const auto header = readHeader(flash);
    if (!header) {
        return report;
    }
    report.state = StoreState::Valid;
    for (std::size_t i = 0; i < kStoreBlobCount; ++i) {
        const BlobEntry entry = header->entry(static_cast<BlobId>(i));
        report.images[i] = inspectImage(flash, entry, scratch);
    }
    return report;
}

}  // namespace radio
