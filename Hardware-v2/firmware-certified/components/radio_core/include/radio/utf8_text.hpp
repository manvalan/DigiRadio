// uses-cert: stamp-file GOLD 77CB-D4C8-9681-4FF3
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
// uses-cert: stamp GOLD FB04-451F-A918-76A4
template <std::size_t N>
class Utf8Text {
public:
    /// Adds one character, when it fits and nothing was cut before.
    // uses-cert: stamp GOLD 5BF1-D91D-2EBE-F54E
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
    // uses-cert: stamp GOLD 3ED6-499D-AE55-FEF2
    [[nodiscard]] std::string_view text() const noexcept
    {
        return {bytes_.data(), size_};
    }

    /// Whether there is no text.
    // uses-cert: stamp GOLD D33D-8B4C-F64A-4448
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    /// Same text.
    [[nodiscard]] bool operator==(const Utf8Text&) const = default;

private:
    std::array<char, N> bytes_{};
    std::size_t size_{0};
    bool cut_{false};
};

}  // namespace radio
