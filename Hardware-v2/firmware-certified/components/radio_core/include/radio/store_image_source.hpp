// uses-cert: stamp-file GOLD 4EEA-79E6-EE88-9156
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
// uses-cert: stamp GOLD 9FFE-EE00-1CBE-61BE
class StoreImageSource final : public IImageSource {
public:
    /// The flash must outlive the source. The entry comes from a parsed
    /// StoreHeader, which has checked that it lies inside the store.
    StoreImageSource(const IFlashReader& flash,
                     const BlobEntry& entry) noexcept;

    [[nodiscard]] std::size_t size() const noexcept override;

    [[nodiscard]] RadioResult<std::size_t> read(
        std::size_t offset, std::span<std::uint8_t> out) const override;

    [[nodiscard]] std::uint32_t expectedCrc() const noexcept override;

private:
    const IFlashReader& flash_;
    BlobEntry entry_;
};

}  // namespace radio
