// uses-cert: stamp-file GOLD BE1E-BEE5-1DE4-A866
/// @file
/// Addresses inside the region of U3 that the filesystem owns. None can be
/// built outside kU3FsRegion, so no command can reach another byte.
#pragma once

#include <expected>

#include "core/point.hpp"
#include "platform/platform_error.hpp"

namespace storage {

/// A byte of kU3FsRegion.
// uses-cert: stamp GOLD C386-545E-1EF9-49BD
class U3Address {
public:
    /// The address, or BadArgument outside kU3FsRegion.
    [[nodiscard]] static platform::PlatformResult<U3Address> make(
        core::FlashOffset offset) noexcept;

    /// Where the byte is on U3.
    // uses-cert: stamp GOLD F004-5C27-5193-AC18
    [[nodiscard]] core::FlashOffset offset() const noexcept
    {
        return offset_;
    }

    /// Whether length bytes from here on stay inside kU3FsRegion.
    [[nodiscard]] bool holds(core::Size<core::bytes> length) const noexcept;

private:
    // uses-cert: stamp GOLD CBEA-A342-CF24-0D40
    explicit U3Address(core::FlashOffset offset) noexcept : offset_{offset}
    {
    }

    core::FlashOffset offset_;
};

/// The first byte of a program page of kU3FsRegion.
// uses-cert: stamp GOLD 21E0-1706-0A51-072D
class PageAddress {
public:
    /// The address, or BadArgument when it is outside the region or not on
    /// a page boundary.
    [[nodiscard]] static platform::PlatformResult<PageAddress> make(
        core::FlashOffset offset) noexcept;

    /// The same byte as a plain address.
    // uses-cert: stamp GOLD 01F1-5DAA-1782-AE91
    [[nodiscard]] U3Address address() const noexcept { return address_; }

private:
    // uses-cert: stamp GOLD 250A-9BCE-14D7-94A0
    explicit PageAddress(U3Address address) noexcept : address_{address} {}

    U3Address address_;
};

/// The first byte of an erase sector of kU3FsRegion.
// uses-cert: stamp GOLD C94D-3E2B-94D1-D928
class SectorAddress {
public:
    /// The address, or BadArgument when it is outside the region or not on
    /// a sector boundary.
    [[nodiscard]] static platform::PlatformResult<SectorAddress> make(
        core::FlashOffset offset) noexcept;

    /// The same byte as a plain address.
    // uses-cert: stamp GOLD 2C70-FD54-ECDD-E792
    [[nodiscard]] U3Address address() const noexcept { return address_; }

private:
    // uses-cert: stamp GOLD B936-B60D-039F-1EBA
    explicit SectorAddress(U3Address address) noexcept : address_{address}
    {
    }

    U3Address address_;
};

}  // namespace storage
