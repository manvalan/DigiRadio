// uses-cert: stamp-file GOLD 551A-B90D-6463-7925
/// @file
/// Valid UTF-8 text of fixed capacity.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

#include "radio/utf8_char.hpp"

namespace radio {

/// At most N bytes of UTF-8, always whole characters: once a character does
/// not fit, the text stays as it is.
// uses-cert: stamp GOLD 7852-586B-9419-70C9
template <std::size_t N>
class Utf8Text {
public:
    /// Adds one character, when it fits and nothing was cut before.
    // uses-cert: stamp GOLD 1366-05DE-CCF6-2EB4
    void push(char32_t codePoint) noexcept
    {
        const Utf8Char next = encodeUtf8(codePoint);
        cut_ = cut_ || size_ + next.size > N;
        if (cut_) {
            return;
        }
        std::copy_n(next.bytes.begin(), next.size, bytes_.begin() + size_);
        size_ += next.size;
    }

    /// The text, valid while this object lives.
    // uses-cert: stamp GOLD 6533-4635-E76E-5EB3
    [[nodiscard]] std::string_view text() const noexcept
    {
        return {bytes_.data(), size_};
    }

    /// Whether there is no text.
    // uses-cert: stamp GOLD 86FD-2FAC-91B1-0341
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    /// Same text.
    [[nodiscard]] bool operator==(const Utf8Text&) const = default;

private:
    std::array<char, N> bytes_{};
    std::size_t size_{0};
    bool cut_{false};
};

}  // namespace radio
