// uses-cert: stamp-file GOLD 4068-7F84-58CD-7CAC
/// @file
/// Reading of one image of the store.

#include "radio/store_image_source.hpp"

#include <algorithm>

// Compiled with the firmware: the build fails if the store overlaps a
// partition.

namespace radio {

// uses-cert: stamp GOLD 66CF-AADE-754E-5749
StoreImageSource::StoreImageSource(const IFlashReader& flash,
                                   const BlobEntry& entry) noexcept
    : flash_(flash), entry_(entry)
{
}

// uses-cert: stamp GOLD 8FDB-4605-F7B0-6C2E
core::Size<core::bytes> StoreImageSource::size() const noexcept
{
    return entry_.size;
}

// uses-cert: stamp GOLD 64E8-7AB7-9CDE-0C04
RadioResult<std::size_t> StoreImageSource::read(
    ImageOffset offset, std::span<std::uint8_t> out) const
{
    const core::Size<core::bytes> from =
        std::min(offset.fromOrigin(), entry_.size);
    const std::size_t count = std::min(
        out.size(), static_cast<std::size_t>((entry_.size - from).value()));
    return flash_.read(entry_.offset + from, out.first(count));
}

// uses-cert: stamp GOLD 3EAA-680A-393A-BF1C
core::Crc32 StoreImageSource::expectedCrc() const noexcept
{
    return entry_.crc32;
}

}  // namespace radio
