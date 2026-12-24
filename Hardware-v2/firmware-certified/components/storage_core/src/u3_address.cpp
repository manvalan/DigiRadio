// uses-cert: stamp-file GOLD 7CBD-50C0-32ED-FA67
/// @file
/// Addresses inside the region of U3 that the filesystem owns.

#include "storage/u3_address.hpp"

#include "storage/fs_region.hpp"
#include "storage/write_plan_constants.hpp"

namespace storage {

namespace {

/// Whether the offset is a whole number of blocks from the region start.
// uses-cert: stamp GOLD AA3F-499C-DFF7-1359
bool aligned(core::FlashOffset offset, std::uint32_t blockBytes) noexcept
{
    const auto fromStart = offset - kU3FsRegion.start();
    return fromStart.value() % blockBytes == 0;
}

/// The address of an offset that sits on a block boundary.
// uses-cert: stamp GOLD FE49-5230-6F40-FE12
platform::PlatformResult<U3Address> alignedAddress(
    core::FlashOffset offset, std::uint32_t blockBytes) noexcept
{
    auto address = U3Address::make(offset);
    if (address && !aligned(offset, blockBytes)) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return address;
}

}  // namespace

// uses-cert: stamp GOLD 7323-3943-F28F-3F40
platform::PlatformResult<U3Address> U3Address::make(
    core::FlashOffset offset) noexcept
{
    if (!kU3FsRegion.contains(offset)) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return U3Address{offset};
}

// uses-cert: stamp GOLD 2013-D0F7-A90C-BB3B
bool U3Address::holds(core::Size<core::bytes> length) const noexcept
{
    const auto room = kU3FsRegion.end() - offset_;
    return length >= core::Size<core::bytes>{0} && length <= room;
}

// uses-cert: stamp GOLD E8FF-9CAC-27F1-6BCE
platform::PlatformResult<PageAddress> PageAddress::make(
    core::FlashOffset offset) noexcept
{
    return alignedAddress(offset, kPageBytes).transform([](U3Address a) {
        return PageAddress{a};
    });
}

// uses-cert: stamp GOLD C10E-8A30-585B-3804
platform::PlatformResult<SectorAddress> SectorAddress::make(
    core::FlashOffset offset) noexcept
{
    return alignedAddress(offset, kSectorBytes).transform([](U3Address a) {
        return SectorAddress{a};
    });
}

}  // namespace storage
