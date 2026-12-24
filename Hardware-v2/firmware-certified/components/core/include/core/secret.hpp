// uses-cert: stamp-file GOLD AAE5-A08E-6F4B-D529
/// @file
/// A secret text that leaves no copy behind.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string_view>

#include "core/quantity.hpp"
#include "core/text_size.hpp"

namespace core {

/// Why a secret was refused.
enum class SecretError : std::uint8_t {
    /// Longer than the secret can hold.
    TooLong
};

/// A secret text of at most N bytes, such as a passphrase. It moves but
/// never copies, and its bytes are zeroed when it leaves them.
// uses-cert: stamp GOLD B9A0-77E0-7581-4186
template <std::size_t N>
class Secret {
public:
    /// The secret holding the text, or TooLong.
    // uses-cert: stamp GOLD 1C5E-236C-A73F-6183
    [[nodiscard]] static std::expected<Secret, SecretError> make(
        std::string_view text) noexcept
    {
        if (text.size() > N) {
            return std::unexpected(SecretError::TooLong);
        }
        Secret secret;
        std::ranges::copy(text, secret.buffer_.begin());
        secret.length_ = text.size();
        return secret;
    }

    /// A second copy of a secret is never made.
    Secret(const Secret &) = delete;

    /// A second copy of a secret is never made.
    Secret &operator=(const Secret &) = delete;

    /// Takes the text and zeroes it in the source.
    // uses-cert: stamp GOLD C3AC-48F2-FAE4-1AD8
    Secret(Secret &&other) noexcept { take(other); }

    /// Replaces the text with the one of the source, which is zeroed.
    // uses-cert: stamp GOLD FA9E-0555-4CDC-A8A3
    Secret &operator=(Secret &&other) noexcept
    {
        if (this != &other) {
            take(other);
        }
        return *this;
    }

    /// Zeroes the bytes.
    // uses-cert: stamp GOLD 9708-9E56-3CF3-59EA
    ~Secret() { wipe(); }

    /// The text, for the one consumer that needs it; it lives as long as
    /// this object holds it.
    // uses-cert: stamp GOLD 8581-96C1-541E-3D37
    [[nodiscard]] std::string_view view() const noexcept
    {
        return {buffer_.data(), length_};
    }

    /// Bytes of the text.
    // uses-cert: stamp GOLD D633-BD1E-6B67-A625
    [[nodiscard]] Size<bytes> length() const noexcept
    {
        return sizeOf(view());
    }

private:
    Secret() noexcept = default;

    // uses-cert: stamp GOLD 9BCD-2AD7-0A36-46E7
    void take(Secret &other) noexcept
    {
        buffer_ = other.buffer_;
        length_ = other.length_;
        other.wipe();
    }

    // uses-cert: stamp GOLD DE3F-4613-F8DA-C07D
    void wipe() noexcept
    {
        // Volatile writes: the optimizer may not drop them as dead stores.
        std::fill_n(static_cast<volatile char *>(buffer_.data()), N, '\0');
        length_ = 0;
    }

    std::array<char, N> buffer_{};
    std::size_t length_{0};
};

}  // namespace core
