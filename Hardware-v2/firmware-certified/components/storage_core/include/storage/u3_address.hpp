// uses-cert: stamp-file GOLD FCD8-4EE6-256C-543C
/// @file
/// Addresses inside the region of U3 that the filesystem owns. None can be
/// built outside kU3FsRegion, so no command can reach another byte.
#pragma once

#include <expected>

#include "core/point.hpp"
#include "platform/platform_error.hpp"

namespace storage {

/// A byte of kU3FsRegion.
// uses-cert: stamp GOLD B1FE-5F3A-7E73-4ED4
class U3Address {
public:
    /// The address, or BadArgument outside kU3FsRegion.
    [[nodiscard]] static platform::PlatformResult<U3Address> make(
        core::FlashOffset offset) noexcept;

    /// Where the byte is on U3.
    // uses-cert: stamp GOLD 0A3D-2EA8-AC13-9ACA
    [[nodiscard]] core::FlashOffset offset() const noexcept
    {
        return offset_;
    }

    /// Whether length bytes from here on stay inside kU3FsRegion.
    [[nodiscard]] bool holds(core::Size<core::bytes> length) const noexcept;

private:
    // uses-cert: stamp GOLD 5810-81B3-BB4A-2D1A
    explicit U3Address(core::FlashOffset offset) noexcept : offset_{offset}
    {
    }

    core::FlashOffset offset_;
};

/// The first byte of a program page of kU3FsRegion.
// uses-cert: stamp GOLD 79D0-C31C-DD42-2CA4
class PageAddress {
public:
    /// The address, or BadArgument when it is outside the region or not on
    /// a page boundary.
    [[nodiscard]] static platform::PlatformResult<PageAddress> make(
        core::FlashOffset offset) noexcept;

    /// The same byte as a plain address.
    // uses-cert: stamp GOLD 6DE3-DA72-1919-C211
    [[nodiscard]] U3Address address() const noexcept { return address_; }

private:
    // uses-cert: stamp GOLD B1A5-6C41-B4FF-9A0E
    explicit PageAddress(U3Address address) noexcept : address_{address} {}

    U3Address address_;
};

/// The first byte of an erase sector of kU3FsRegion.
// uses-cert: stamp GOLD 2C5C-E1D6-1D4C-1612
class SectorAddress {
public:
    /// The address, or BadArgument when it is outside the region or not on
    /// a sector boundary.
    [[nodiscard]] static platform::PlatformResult<SectorAddress> make(
        core::FlashOffset offset) noexcept;

    /// The same byte as a plain address.
    // uses-cert: stamp GOLD D466-1FC1-0067-4C0D
    [[nodiscard]] U3Address address() const noexcept { return address_; }

private:
    // uses-cert: stamp GOLD D47B-A692-264A-86EA
    explicit SectorAddress(U3Address address) noexcept : address_{address}
    {
    }

    U3Address address_;
};

}  // namespace storage
