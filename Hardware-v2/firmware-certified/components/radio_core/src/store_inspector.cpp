// uses-cert: stamp-file GOLD 2041-8D86-3E8C-831A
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

/// Identity of one image, and whether it can be loaded: a whole number of
/// words, as AN649 images are, with the CRC of the header.
// uses-cert: stamp GOLD 3C0B-E26C-84F5-13EC
ImageReport inspectImage(const IFlashReader& flash, const BlobEntry& entry,
                         std::span<std::uint8_t> scratch)
{
    const StoreImageSource image(flash, entry);
    return {.size = entry.size,
            .crc32 = entry.crc32,
            .ok = entry.size.value() % kWordBytes == 0 &&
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

// uses-cert: stamp GOLD C2B5-3CE7-7185-FD8E
RadioResult<StoreHeader> readStoreHeader(const IFlashReader& flash)
{
    std::array<std::uint8_t, kStoreHeaderSize> bytes{};
    const auto got = flash.read(StoreOffset{core::Size<core::bytes>{0}}, bytes);
    if (!got) {
        return std::unexpected(got.error());
    }
    return parseStoreHeader(std::span(bytes).first(*got));
}

// uses-cert: stamp GOLD 4D2B-2070-EE2C-A967
StoreReport inspectStore(const IFlashReader& flash,
                         std::span<std::uint8_t> scratch)
{
    StoreReport report{};
    const auto header = readStoreHeader(flash);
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
