// uses-cert: stamp-file GOLD 0AC2-1104-BE81-0C3E
/// @file
/// The EUI-64 identity of a board, read from its EEPROM.
#pragma once

#include <array>
#include <cstdint>
#include <span>

#include "platform/platform_error.hpp"
#include "storage/eui64_constants.hpp"

namespace storage {

/// An EUI-64 that came from a real read. It can only be built through
/// parse, so holding one proves that it was not blank.
// uses-cert: stamp GOLD E0AA-2221-3248-429B
class Eui64 {
public:
    /// The identity held by the bytes. All FF or all 00 is what a blank or
    /// unanswered read looks like, not a real read, so it fails with
    /// BadArgument and never becomes a value.
    [[nodiscard]] static platform::PlatformResult<Eui64> parse(
        std::span<const std::uint8_t, kEui64Bytes> raw);

    /// Lower case "xx:xx:xx:xx:xx:xx:xx:xx" with a terminating NUL.
    [[nodiscard]] std::array<char, kEui64TextSize> toText() const noexcept;

    /// The bytes, most significant first.
    [[nodiscard]] const std::array<std::uint8_t, kEui64Bytes>& bytes()
        const noexcept;

private:
    /// Takes bytes that parse has checked.
    // uses-cert: stamp GOLD D00B-4DD8-064C-F658
    explicit Eui64(
        const std::array<std::uint8_t, kEui64Bytes>& bytes) noexcept
        : bytes_{bytes}
    {
    }

    std::array<std::uint8_t, kEui64Bytes> bytes_;
};

}  // namespace storage
