// uses-cert: stamp-file GOLD 953B-7D30-2A1C-4F75
/// @file
/// Decoding of the bytes of a DAB text into characters and into UTF-8.
#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <span>

#include "radio/dab_charset.hpp"
#include "radio/text_constants.hpp"
#include "radio/utf8_text.hpp"

namespace radio {

/// The characters of a text, control codes included: what the positions of
/// DL Plus count.
// uses-cert: stamp GOLD 1F52-F45E-C0AF-F214
class CodePoints {
public:
    /// Adds a character; ignored when full.
    void push(char32_t codePoint) noexcept;

    /// The characters in order.
    [[nodiscard]] std::span<const char32_t> view() const noexcept;

private:
    std::array<char32_t, kMaxTextCodePoints> items_{};
    std::size_t size_{0};
};

/// The characters of raw; U+FFFD for bytes that are no character. What is
/// past kMaxTextCodePoints is left out.
[[nodiscard]] CodePoints decodeCodePoints(std::span<const std::byte> raw,
                                          DabCharset charset) noexcept;

/// What a character shows: a space for a line break or a headline end,
/// nothing for padding and word break, otherwise itself.
[[nodiscard]] std::optional<char32_t> displayed(char32_t codePoint) noexcept;

/// The characters as text to show, cut between characters at N bytes.
template <std::size_t N>
// uses-cert: stamp GOLD 553B-E446-9468-D5C0
[[nodiscard]] Utf8Text<N> toUtf8(std::span<const char32_t> points) noexcept
{
    Utf8Text<N> text;
    for (const char32_t point : points) {
        if (const auto shown = displayed(point)) {
            text.push(*shown);
        }
    }
    return text;
}

/// The bytes of a DAB text as text to show.
template <std::size_t N>
// uses-cert: stamp GOLD 0056-241B-9A9B-E067
[[nodiscard]] Utf8Text<N> decodeText(std::span<const std::byte> raw,
                                     DabCharset charset) noexcept
{
    return toUtf8<N>(decodeCodePoints(raw, charset).view());
}

}  // namespace radio
