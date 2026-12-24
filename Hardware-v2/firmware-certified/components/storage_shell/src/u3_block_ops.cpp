// uses-cert: stamp-file GOLD 44F9-C0E4-0663-444E
/// @file
/// The operations of the block device of U3.

#include "storage_shell/u3_block_ops.hpp"

#include "storage/fs_region.hpp"
#include "storage_shell/u3_block_constants.hpp"

namespace storage_shell {

namespace {

/// The offset on U3 of a byte of the block device.
// uses-cert: stamp GOLD 69D3-B2C1-45E5-E460
core::FlashOffset offsetOf(std::uint64_t address)
{
    return storage::kU3FsRegion.start() +
           core::Size<core::bytes>{static_cast<std::int64_t>(address)};
}

/// BadArgument when the length is not a whole number of units.
// uses-cert: stamp GOLD 63B9-2F1B-8700-66F7
platform::PlatformStatus whole(std::size_t length, std::size_t unit)
{
    if (length == 0 || length % unit != 0) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 9AD4-6B87-7A49-B483
platform::PlatformError errorOf(storage::FlashRefusal refusal) noexcept
{
    switch (refusal) {
    case storage::FlashRefusal::OtaRunning:
        return platform::PlatformError::OtaInProgress;
    case storage::FlashRefusal::IdentityChanged:
        return platform::PlatformError::WrongDevice;
    case storage::FlashRefusal::NotProbed:
    case storage::FlashRefusal::ReadFailed:
        break;
    }
    return platform::PlatformError::NotPowered;
}

// uses-cert: stamp GOLD CDAC-2EE4-AF7D-174A
platform::PlatformStatus U3BlockOps::read(std::uint64_t address,
                                          std::span<std::uint8_t> out)
{
    return storage::U3Address::make(offsetOf(address))
        .and_then([&](storage::U3Address from) { return io_.read(from, out); });
}

// uses-cert: stamp GOLD CC7B-34CB-AD39-1538
platform::PlatformStatus U3BlockOps::write(std::uint64_t address,
                                           std::span<const std::uint8_t> data)
{
    auto done = whole(data.size(), kBlockWriteBytes);
    auto open = done.and_then([&] { return session(); });
    for (std::size_t first = 0; open && first < data.size();
         first += kBlockWriteBytes) {
        done = storage::PageAddress::make(offsetOf(address + first))
                   .and_then([&](storage::PageAddress page) {
                       return open->program(
                           page, data.subspan(first, kBlockWriteBytes));
                   });
        if (!done) {
            return done;
        }
    }
    return open ? done : std::unexpected{open.error()};
}

// uses-cert: stamp GOLD 0C65-0FEE-8B9B-6D7F
platform::PlatformStatus U3BlockOps::erase(std::uint64_t address,
                                           std::size_t length)
{
    // One session per sector: no gate stays open across a long format.
    auto done = whole(length, kBlockEraseBytes);
    for (std::size_t first = 0; done && first < length;
         first += kBlockEraseBytes) {
        done = storage::SectorAddress::make(offsetOf(address + first))
                   .and_then([&](storage::SectorAddress sector) {
                       return session().and_then(
                           [&](storage::WriteSession open) {
                               return open.eraseSector(sector);
                           });
                   });
    }
    return done;
}

// uses-cert: stamp GOLD 561A-D1BE-DF0D-0972
platform::PlatformResult<storage::WriteSession> U3BlockOps::session()
{
    auto open = gate_.open();
    if (!open) {
        return std::unexpected{errorOf(open.error())};
    }
    return *open;
}

}  // namespace storage_shell
