// uses-cert: stamp-file GOLD 148A-D18D-607E-6D3E
/// @file
/// Reading of one image of the store.

#include "radio/store_image_source.hpp"

#include <algorithm>

// Compiled with the firmware: the build fails if the store overlaps a
// partition.
#include "radio/image_store_layout.hpp"

namespace radio {

// uses-cert: stamp GOLD 8CE8-3396-869A-22B7
StoreImageSource::StoreImageSource(const IFlashReader& flash,
                                   const BlobEntry& entry) noexcept
    : flash_(flash), entry_(entry)
{
}

// uses-cert: stamp GOLD 495C-D9CC-4467-5239
std::size_t StoreImageSource::size() const noexcept
{
    return entry_.size;
}

// uses-cert: stamp GOLD 3F09-884B-1C20-035F
RadioResult<std::size_t> StoreImageSource::read(
    std::size_t offset, std::span<std::uint8_t> out) const
{
    const std::size_t from = std::min<std::size_t>(offset, entry_.size);
    const std::size_t count =
        std::min<std::size_t>(out.size(), entry_.size - from);
    return flash_.read(entry_.offset + from, out.first(count));
}

// uses-cert: stamp GOLD 6ED4-6403-DE78-770F
std::uint32_t StoreImageSource::expectedCrc() const noexcept
{
    return entry_.crc32;
}

}  // namespace radio
