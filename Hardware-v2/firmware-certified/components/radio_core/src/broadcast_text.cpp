// uses-cert: stamp-file GOLD E5A0-72FF-9560-C0CE
/// @file
/// EBU Latin to UTF-8.

#include "radio/broadcast_text.hpp"

#include <algorithm>
#include <cstdint>

#include "radio/ebu_latin_constants.hpp"
#include "radio/utf8_char.hpp"

namespace radio {

namespace {

/// The character of a byte as RDS reads it.
// uses-cert: stamp GOLD BACA-5048-4C38-2C16
char32_t rdsCharacter(std::byte each) noexcept
{
    const auto code = std::to_integer<std::uint8_t>(each);
    const auto* other = std::ranges::lower_bound(kRdsLatin, code, {},
                                                 &RdsLatinOverride::byte);
    return other != kRdsLatin.end() && other->byte == code
               ? other->codePoint
               : kEbuLatin[code];
}

}  // namespace

// uses-cert: stamp GOLD 9AF3-95CB-177B-9B4E
std::size_t ebuLatinToUtf8(std::span<const std::byte> text,
                           std::span<char> out) noexcept
{
    std::size_t written = 0;
    std::size_t shown = 0;
    for (const std::byte each : text) {
        const char32_t point = rdsCharacter(each);
        const Utf8Char glyph = encodeUtf8(point);
        std::copy_n(glyph.bytes.begin(), glyph.size,
                    out.subspan(written).begin());
        written += glyph.size;
        if (point != U' ' && point != U'\r' && point != U'\n') {
            shown = written;
        }
    }
    return shown;
}

}  // namespace radio
