// uses-cert: stamp-file GOLD BF51-0A26-81F8-EF79
/// @file
/// The basic character table of RDS (EN 50067 annex E, EBU Latin), one
/// UTF-8 glyph per byte value, as transcribed by redsea b16943e
/// (src/text/rdsstring.cc). The DAB label table (TS 101 756) is not shared:
/// no certified code holds it yet.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace radio {

/// Values a byte can take.
inline constexpr std::size_t kEbuCodes = 256;

/// Longest glyph of the table, in UTF-8 bytes.
inline constexpr std::size_t kEbuMaxGlyphBytes = 3;

/// The glyph of every byte value.
inline constexpr std::array<std::string_view, kEbuCodes> kEbuLatin = {
    " ", " ", " ", " ", " ", " ", " ", " ",
    " ", " ", "\n", " ", " ", "\r", " ", " ",
    " ", " ", " ", " ", " ", " ", " ", " ",
    " ", " ", " ", " ", " ", " ", " ", "\u00AD",
    " ", "!", "\"", "#", "¤", "%", "&", "'",
    "(", ")", "*", "+", ",", "-", ".", "/",
    "0", "1", "2", "3", "4", "5", "6", "7",
    "8", "9", ":", ";", "<", "=", ">", "?",
    "@", "A", "B", "C", "D", "E", "F", "G",
    "H", "I", "J", "K", "L", "M", "N", "O",
    "P", "Q", "R", "S", "T", "U", "V", "W",
    "X", "Y", "Z", "[", "\\", "]", "―", "_",
    "‖", "a", "b", "c", "d", "e", "f", "g",
    "h", "i", "j", "k", "l", "m", "n", "o",
    "p", "q", "r", "s", "t", "u", "v", "w",
    "x", "y", "z", "{", "|", "}", "¯", " ",
    "á", "à", "é", "è", "í", "ì", "ó", "ò",
    "ú", "ù", "Ñ", "Ç", "Ş", "β", "¡", "Ĳ",
    "â", "ä", "ê", "ë", "î", "ï", "ô", "ö",
    "û", "ü", "ñ", "ç", "ş", "ǧ", "ı", "ĳ",
    "ª", "α", "©", "‰", "Ǧ", "ě", "ň", "ő",
    "π", "€", "£", "$", "←", "↑", "→", "↓",
    "º", "¹", "²", "³", "±", "İ", "ń", "ű",
    "µ", "¿", "÷", "°", "¼", "½", "¾", "§",
    "Á", "À", "É", "È", "Í", "Ì", "Ó", "Ò",
    "Ú", "Ù", "Ř", "Č", "Š", "Ž", "Ð", "Ŀ",
    "Â", "Ä", "Ê", "Ë", "Î", "Ï", "Ô", "Ö",
    "Û", "Ü", "ř", "č", "š", "ž", "đ", "ŀ",
    "Ã", "Å", "Æ", "Œ", "ŷ", "Ý", "Õ", "Ø",
    "Þ", "Ŋ", "Ŕ", "Ć", "Ś", "Ź", "Ŧ", "ð",
    "ã", "å", "æ", "œ", "ŵ", "ý", "õ", "ø",
    "þ", "ŋ", "ŕ", "ć", "ś", "ź", "ŧ", " ",
};

}  // namespace radio
