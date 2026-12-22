// uses-cert: stamp-file GOLD 911E-A2A2-1D01-63F9
/// @file
/// Reading the factory identifier of a memory chip.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>

#include "core/id_constants.hpp"
#include "core/ids.hpp"

namespace core {

/// Why the bytes read are not an identifier.
enum class IdError : std::uint8_t {
    /// Every byte is 0x00 or every byte is 0xFF: nothing was read.
    Blank
};

/// The identifier held by the bytes, unless the read is blank.
// uses-cert: stamp GOLD 522E-46D0-3F39-274C
[[nodiscard]] constexpr std::expected<Eui64, IdError> parseEui64(
    const std::array<std::uint8_t, kEui64Length> &raw) noexcept
{
    const auto holds = [&raw](std::uint8_t filler) {
        return std::ranges::count(raw, filler) == kEui64Length;
    };
    if (holds(0) || holds(kErasedByte)) {
        return std::unexpected(IdError::Blank);
    }
    return Eui64(raw);
}

}  // namespace core
