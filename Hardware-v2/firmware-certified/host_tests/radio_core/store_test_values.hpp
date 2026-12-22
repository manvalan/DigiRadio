// uses-cert: stamp-file GOLD 6C7C-510B-50BD-B214
/// @file
/// Typed values of the image store tests, from raw numbers.
#pragma once

#include <cstdint>

#include "core/ids.hpp"
#include "core/quantity.hpp"
#include "radio/store_types.hpp"

namespace radio_test {

/// A number of bytes.
// uses-cert: stamp GOLD 73AD-BEA1-6323-E1B9
[[nodiscard]] constexpr core::Size<core::bytes> sizeOf(
    std::uint64_t count) noexcept
{
    return core::Size<core::bytes>{static_cast<std::int64_t>(count)};
}

/// A position in the store.
// uses-cert: stamp GOLD 5B43-26DA-17B9-4979
[[nodiscard]] constexpr radio::StoreOffset storeAt(
    std::uint64_t count) noexcept
{
    return radio::StoreOffset{sizeOf(count)};
}

/// A position in an image.
// uses-cert: stamp GOLD 73E7-D2AC-475C-31C3
[[nodiscard]] constexpr radio::ImageOffset imageAt(
    std::uint64_t count) noexcept
{
    return radio::ImageOffset{sizeOf(count)};
}

/// A check value.
// uses-cert: stamp GOLD 514C-7873-DDCC-3E65
[[nodiscard]] constexpr core::Crc32 crcOf(std::uint32_t value) noexcept
{
    return core::Crc32{value};
}

}  // namespace radio_test
