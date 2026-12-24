// uses-cert: stamp-file GOLD 44D5-0893-04CE-0FE2
/// @file
/// Typed values of the image store tests, from raw numbers.
#pragma once

#include <cstdint>

#include "core/ids.hpp"
#include "core/quantity.hpp"
#include "radio/store_types.hpp"

namespace radio_test {

/// A number of bytes.
// uses-cert: stamp GOLD 716F-73FD-38BE-BC82
[[nodiscard]] constexpr core::Size<core::bytes> sizeOf(
    std::uint64_t count) noexcept
{
    return core::Size<core::bytes>{static_cast<std::int64_t>(count)};
}

/// A position in the store.
// uses-cert: stamp GOLD 3AF0-A0B1-0842-E686
[[nodiscard]] constexpr radio::StoreOffset storeAt(
    std::uint64_t count) noexcept
{
    return radio::StoreOffset{sizeOf(count)};
}

/// A position in an image.
// uses-cert: stamp GOLD B96E-4D3C-410B-A6F1
[[nodiscard]] constexpr radio::ImageOffset imageAt(
    std::uint64_t count) noexcept
{
    return radio::ImageOffset{sizeOf(count)};
}

/// A check value.
// uses-cert: stamp GOLD 7D27-581A-DA28-E921
[[nodiscard]] constexpr core::Crc32 crcOf(std::uint32_t value) noexcept
{
    return core::Crc32{value};
}

}  // namespace radio_test
