// uses-cert: stamp-file GOLD 1A26-73FC-91D5-5806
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
// uses-cert: stamp GOLD FE76-798C-048D-8789
template <std::size_t N>
class WipedText {
public:
    WipedText() noexcept = default;

    /// A second copy of a secret is never made.
    WipedText(const WipedText&) = delete;

    /// A second copy of a secret is never made.
    WipedText& operator=(const WipedText&) = delete;

    /// Zeroes the bytes.
    // uses-cert: stamp GOLD 7F63-FB11-CB07-165C
    ~WipedText()
    {
        // Volatile writes: the optimizer may not drop them as dead stores.
        std::fill_n(static_cast<volatile char*>(bytes_.data()), N, '\0');
    }

    /// The bytes to read into.
    // uses-cert: stamp GOLD 1FED-0973-D48E-70C0
    [[nodiscard]] std::span<char> room() noexcept { return bytes_; }

    /// The same room, as the bytes a blob is read into.
    // uses-cert: stamp GOLD 0972-BD0F-8162-0FB5
    [[nodiscard]] std::span<std::uint8_t> octets() noexcept
    {
        return {reinterpret_cast<std::uint8_t*>(bytes_.data()), N};
    }

private:
    std::array<char, N> bytes_{};
};

}  // namespace boot_shell
