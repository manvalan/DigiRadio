// uses-cert: stamp-file GOLD 104B-06A3-B33E-0F7F
/// @file
/// Room for a stored secret while it is read, zeroed when it goes away.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace boot_shell {

/// A text buffer of N bytes that leaves only zeros behind.
// uses-cert: stamp GOLD CF98-86E2-C735-2584
template <std::size_t N>
class WipedText {
public:
    WipedText() noexcept = default;

    /// A second copy of a secret is never made.
    WipedText(const WipedText&) = delete;

    /// A second copy of a secret is never made.
    WipedText& operator=(const WipedText&) = delete;

    /// Zeroes the bytes.
    // uses-cert: stamp GOLD 2E4C-1C27-E048-72F2
    ~WipedText()
    {
        // Volatile writes: the optimizer may not drop them as dead stores.
        std::fill_n(static_cast<volatile char*>(bytes_.data()), N, '\0');
    }

    /// The bytes to read into.
    // uses-cert: stamp GOLD B2A9-919E-78BC-9F87
    [[nodiscard]] std::span<char> room() noexcept { return bytes_; }

    /// The same room, as the bytes a blob is read into.
    // uses-cert: stamp GOLD 5092-D2F2-2C77-2E09
    [[nodiscard]] std::span<std::uint8_t> octets() noexcept
    {
        return {reinterpret_cast<std::uint8_t*>(bytes_.data()), N};
    }

private:
    std::array<char, N> bytes_{};
};

}  // namespace boot_shell
