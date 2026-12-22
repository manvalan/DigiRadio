// uses-cert: stamp-file GOLD BCFA-223F-DCF2-604C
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
// uses-cert: stamp GOLD 062F-BE2B-A83A-4AEC
template <std::size_t N>
class Secret {
public:
    /// The secret holding the text, or TooLong.
    // uses-cert: stamp GOLD F7AE-0D3B-BBB8-68B5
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
    // uses-cert: stamp GOLD 5061-30D8-F30F-DE63
    Secret(Secret &&other) noexcept { take(other); }

    /// Replaces the text with the one of the source, which is zeroed.
    // uses-cert: stamp GOLD C5CA-D76C-6DB4-D058
    Secret &operator=(Secret &&other) noexcept
    {
        if (this != &other) {
            take(other);
        }
        return *this;
    }

    /// Zeroes the bytes.
    // uses-cert: stamp GOLD F9D3-2528-9721-B3F3
    ~Secret() { wipe(); }

    /// The text, for the one consumer that needs it; it lives as long as
    /// this object holds it.
    // uses-cert: stamp GOLD 8D07-0D9B-24C7-3C84
    [[nodiscard]] std::string_view view() const noexcept
    {
        return {buffer_.data(), length_};
    }

    /// Bytes of the text.
    // uses-cert: stamp GOLD 8909-8AD7-8F4C-6305
    [[nodiscard]] Size<bytes> length() const noexcept
    {
        return sizeOf(view());
    }

private:
    Secret() noexcept = default;

    // uses-cert: stamp GOLD 696B-2E12-867F-D34C
    void take(Secret &other) noexcept
    {
        buffer_ = other.buffer_;
        length_ = other.length_;
        other.wipe();
    }

    // uses-cert: stamp GOLD 53C7-8DF0-71F7-430E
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
