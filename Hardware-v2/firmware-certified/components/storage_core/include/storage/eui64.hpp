// uses-cert: stamp-file GOLD 2975-A05D-EB08-B3B6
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
// uses-cert: stamp GOLD 0382-CE15-9E92-D3CD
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
    // uses-cert: stamp GOLD F5E3-E640-A60A-B4FD
    explicit Eui64(
        const std::array<std::uint8_t, kEui64Bytes>& bytes) noexcept
        : bytes_{bytes}
    {
    }

    std::array<std::uint8_t, kEui64Bytes> bytes_;
};

}  // namespace storage
