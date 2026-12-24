// uses-cert: stamp-file GOLD 07FF-3653-5E86-4208
/// @file
/// The one port through which the filesystem moves bytes to and from U3.
#pragma once

#include <cstdint>
#include <span>

#include "platform/platform_error.hpp"
#include "storage/jedec_id.hpp"
#include "storage/u3_address.hpp"

namespace storage {

/// Reads, programs and erases kU3FsRegion of U3, and nothing else: every
/// address is a type that only exists inside the region. A program or an
/// erase answers OK only once it reads back right.
// uses-cert: stamp GOLD E08B-9D08-B410-F187
class IFlashIo {
public:
    /// Implementations are released through this interface.
    virtual ~IFlashIo() = default;

    /// Fills out from the address on. BadArgument when out runs past the
    /// region.
    [[nodiscard]] virtual platform::PlatformStatus read(
        U3Address from, std::span<std::uint8_t> out) = 0;

    /// Programs one page or less from its start and reads it back. Empty
    /// data or more than a page is BadArgument; a wrong read back is
    /// Driver.
    [[nodiscard]] virtual platform::PlatformStatus program(
        PageAddress at, std::span<const std::uint8_t> data) = 0;

    /// Erases the sector and reads it back erased; a byte left is Driver.
    [[nodiscard]] virtual platform::PlatformStatus eraseSector(
        SectorAddress at) = 0;

    /// The JEDEC ID that the part answers now.
    [[nodiscard]] virtual platform::PlatformResult<JedecId> identity() = 0;

protected:
    IFlashIo() = default;
    IFlashIo(const IFlashIo&) = delete;
    IFlashIo& operator=(const IFlashIo&) = delete;
};

}  // namespace storage
