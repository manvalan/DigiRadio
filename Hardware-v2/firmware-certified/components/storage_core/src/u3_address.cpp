// uses-cert: stamp-file GOLD E428-2ADC-512E-EFF3
/// @file
/// Addresses inside the region of U3 that the filesystem owns.

#include "storage/u3_address.hpp"

#include "storage/fs_region.hpp"
#include "storage/write_plan_constants.hpp"

namespace storage {

namespace {

/// Whether the offset is a whole number of blocks from the region start.
// uses-cert: stamp GOLD 1F68-485F-E919-023E
bool aligned(core::FlashOffset offset, std::uint32_t blockBytes) noexcept
{
    const auto fromStart = offset - kU3FsRegion.start();
    return fromStart.value() % blockBytes == 0;
}

/// The address of an offset that sits on a block boundary.
// uses-cert: stamp GOLD BC0D-CB81-986B-58B8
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

// uses-cert: stamp GOLD 6831-DED5-0C6A-6680
platform::PlatformResult<U3Address> U3Address::make(
    core::FlashOffset offset) noexcept
{
    if (!kU3FsRegion.contains(offset)) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return U3Address{offset};
}

// uses-cert: stamp GOLD E15C-8730-0E84-C273
bool U3Address::holds(core::Size<core::bytes> length) const noexcept
{
    const auto room = kU3FsRegion.end() - offset_;
    return length >= core::Size<core::bytes>{0} && length <= room;
}

// uses-cert: stamp GOLD 0F7E-DA6B-D283-B944
platform::PlatformResult<PageAddress> PageAddress::make(
    core::FlashOffset offset) noexcept
{
    return alignedAddress(offset, kPageBytes).transform([](U3Address a) {
        return PageAddress{a};
    });
}

// uses-cert: stamp GOLD 0BB4-6398-6B7B-3A19
platform::PlatformResult<SectorAddress> SectorAddress::make(
    core::FlashOffset offset) noexcept
{
    return alignedAddress(offset, kSectorBytes).transform([](U3Address a) {
        return SectorAddress{a};
    });
}

}  // namespace storage
