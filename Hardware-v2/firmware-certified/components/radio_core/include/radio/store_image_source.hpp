// uses-cert: stamp-file GOLD 4D09-7C78-2498-0994
/// @file
/// An image of the store in flash.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/flash_reader.hpp"
#include "radio/image_source.hpp"
#include "radio/image_store_header.hpp"

namespace radio {

/// The image that one entry of the store header describes.
// uses-cert: stamp GOLD AA92-0C9A-7E61-6404
class StoreImageSource final : public IImageSource {
public:
    /// The flash must outlive the source. The entry comes from a parsed
    /// StoreHeader, which has checked that it lies inside the store.
    StoreImageSource(const IFlashReader& flash,
                     const BlobEntry& entry) noexcept;

    [[nodiscard]] core::Size<core::bytes> size() const noexcept override;

    [[nodiscard]] RadioResult<std::size_t> read(
        ImageOffset offset, std::span<std::uint8_t> out) const override;

    [[nodiscard]] core::Crc32 expectedCrc() const noexcept override;

private:
    const IFlashReader& flash_;
    BlobEntry entry_;
};

}  // namespace radio
