// uses-cert: stamp-file GOLD ABF7-5F45-A340-5C15
/// @file
/// Reading of the state of the image store.

#include "radio/store_inspector.hpp"

#include <algorithm>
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

/// Identity of one image, and whether it can be loaded: a whole number of
/// words, as AN649 images are, with the CRC of the header.
// uses-cert: stamp GOLD 2E5C-0313-77C3-4FCC
ImageReport inspectImage(const IFlashReader& flash, const BlobEntry& entry,
                         std::span<std::uint8_t> scratch)
{
    const StoreImageSource image(flash, entry);
    return {.size = entry.size,
            .crc32 = entry.crc32,
            .ok = entry.size % kWordBytes == 0 &&
                  ImageVerifier::verify(image, scratch).has_value()};
}

/// State of a store whose header is good.
// uses-cert: stamp GOLD EC05-5F88-3F5C-AA9B
StoreState stateOf(std::span<const ImageReport> images)
{
    const bool intact = std::ranges::all_of(images, &ImageReport::ok);
    return intact ? StoreState::Valid : StoreState::CrcBad;
}

}  // namespace

// uses-cert: stamp GOLD 0912-2DAC-78B2-7210
StoreReport inspectStore(const IFlashReader& flash,
                         std::span<std::uint8_t> scratch)
{
    StoreReport report{};
    const auto header = readHeader(flash);
    if (!header) {
        return report;
    }
    for (std::size_t i = 0; i < kStoreBlobCount; ++i) {
        const BlobEntry entry = header->entry(static_cast<BlobId>(i));
        report.images[i] = inspectImage(flash, entry, scratch);
    }
    report.state = stateOf(report.images);
    return report;
}

}  // namespace radio
