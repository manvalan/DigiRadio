// uses-cert: stamp-file GOLD F4BA-C097-099C-3390
/// @file
/// The escapes of the legacy JSON, one piece at a time.

#include "svc/legacy_text.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "svc/legacy_text_constants.hpp"

namespace svc {

namespace {

/// Some bytes of the result and the stored characters they came from.
// uses-cert: stamp GOLD 5E2E-F70B-B02B-DC15
struct Piece {
    std::string bytes;
    std::size_t used;
};

/// The code of the \u escape that starts the text, if it is a whole one.
// uses-cert: stamp GOLD BB1C-BA32-0143-BD0A
std::optional<char32_t> unicodeCode(std::string_view text) noexcept
{
    if (!text.starts_with(kUnicodePrefix) ||
        text.size() < kUnicodeEscapeChars) {
        return std::nullopt;
    }
    const char* first = text.data() + kUnicodePrefixChars;
    const char* last = first + kUnicodeDigits;
    unsigned code = 0;
    if (std::from_chars(first, last, code, kHexBase).ptr != last) {
        return std::nullopt;
    }
    return code;
}

/// The code written in UTF-8.
// uses-cert: stamp GOLD 3D73-DE83-251F-E2B5
std::string utf8Of(char32_t code)
{
    const auto writing = *std::ranges::find_if(
        kUtf8Writings,
        [code](const Utf8Writing& form) { return code < form.limit; });
    unsigned shift = writing.tails * kUtf8TailBits;
    std::string bytes(1, static_cast<char>(writing.lead | (code >> shift)));
    while (shift != 0) {
        shift -= kUtf8TailBits;
        bytes.push_back(static_cast<char>(kUtf8TailMark |
                                          ((code >> shift) & kUtf8TailMask)));
    }
    return bytes;
}

/// The code of a surrogate pair that starts the text, if there is one.
// uses-cert: stamp GOLD F3C6-BA34-EA89-DAC8
std::optional<char32_t> pairCode(std::string_view text) noexcept
{
    const auto high = unicodeCode(text);
    if (!high || *high < kHighSurrogateFirst || *high >= kLowSurrogateFirst) {
        return std::nullopt;
    }
    const auto low = unicodeCode(text.substr(kUnicodeEscapeChars));
    if (!low || *low < kLowSurrogateFirst || *low >= kSurrogateEnd) {
        return std::nullopt;
    }
    return kSupplementaryFirst +
           ((*high - kHighSurrogateFirst) << kSurrogateBits) +
           (*low - kLowSurrogateFirst);
}

/// The \u escape or pair that starts the text, if it is well formed.
// uses-cert: stamp GOLD 309F-B66F-3B79-6465
std::optional<Piece> unicodePiece(std::string_view text)
{
    if (const auto code = pairCode(text)) {
        return Piece{utf8Of(*code), kUnicodeEscapeChars * 2};
    }
    if (const auto code = unicodeCode(text)) {
        return Piece{utf8Of(*code), kUnicodeEscapeChars};
    }
    return std::nullopt;
}

/// The one-letter escape that starts the text, if it is a known one.
// uses-cert: stamp GOLD D123-38F3-9924-A487
std::optional<Piece> letterPiece(std::string_view text)
{
    if (text.size() == 1 || text.front() != '\\') {
        return std::nullopt;
    }
    const auto escape =
        std::ranges::find(kLegacyEscapes, text[1], &LegacyEscape::letter);
    if (escape == kLegacyEscapes.end()) {
        return std::nullopt;
    }
    return Piece{std::string(1, escape->value), 2};
}

/// What the first characters of the text stand for.
// uses-cert: stamp GOLD AB2E-A6C4-C78D-2270
Piece firstPiece(std::string_view text)
{
    if (const auto letter = letterPiece(text)) {
        return *letter;
    }
    if (const auto unicode = unicodePiece(text)) {
        return *unicode;
    }
    return Piece{std::string(text.substr(0, 1)), 1};
}

}  // namespace

// uses-cert: stamp GOLD 9BC2-17DA-DF40-28A1
std::string unescapeLegacyText(std::string_view raw)
{
    std::string text;
    while (!raw.empty()) {
        const Piece piece = firstPiece(raw);
        text += piece.bytes;
        raw.remove_prefix(piece.used);
    }
    return text;
}

}  // namespace svc
