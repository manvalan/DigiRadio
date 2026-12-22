// uses-cert: stamp-file GOLD 3A5B-474A-E1A2-0B62
/// @file
/// Reading of one image of the store.

#include "radio/store_image_source.hpp"

#include <algorithm>

// Compiled with the firmware: the build fails if the store overlaps a
// partition.

namespace radio {

// uses-cert: stamp GOLD 2924-8044-3B0F-37AF
StoreImageSource::StoreImageSource(const IFlashReader& flash,
                                   const BlobEntry& entry) noexcept
    : flash_(flash), entry_(entry)
{
}

// uses-cert: stamp GOLD AF37-6F93-7B2D-E11D
core::Size<core::bytes> StoreImageSource::size() const noexcept
{
    return entry_.size;
}

// uses-cert: stamp GOLD 6710-527F-9CDE-6AAA
RadioResult<std::size_t> StoreImageSource::read(
    ImageOffset offset, std::span<std::uint8_t> out) const
{
    const core::Size<core::bytes> from =
        std::min(offset.fromOrigin(), entry_.size);
    const std::size_t count = std::min(
        out.size(), static_cast<std::size_t>((entry_.size - from).value()));
    return flash_.read(entry_.offset + from, out.first(count));
}

// uses-cert: stamp GOLD 5316-B8E7-06C2-F922
core::Crc32 StoreImageSource::expectedCrc() const noexcept
{
    return entry_.crc32;
}

}  // namespace radio
