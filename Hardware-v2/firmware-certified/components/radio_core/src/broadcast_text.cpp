// uses-cert: stamp-file GOLD 4E5F-F2B0-9DBE-0377
/// @file
/// EBU Latin to UTF-8.

#include "radio/broadcast_text.hpp"

namespace radio {

// uses-cert: stamp GOLD 104B-57B1-934B-7B8E
std::size_t ebuLatinToUtf8(std::span<const std::byte> text,
                           std::span<char> out) noexcept
{
    std::size_t written = 0;
    std::size_t shown = 0;
    for (const std::byte each : text) {
        const std::string_view glyph =
            kEbuLatin[std::to_integer<std::size_t>(each)];
        std::ranges::copy(glyph, out.subspan(written).begin());
        written += glyph.size();
        if (glyph.find_first_not_of(" \r\n") != std::string_view::npos) {
            shown = written;
        }
    }
    return shown;
}

}  // namespace radio
