// uses-cert: stamp-file GOLD 1743-0DF8-4417-23C7
/// @file
/// ASCII texts: letters compared without their case, blanks, numbers.

#include "stream/ascii_text.hpp"

#include <algorithm>
#include <charconv>

#include "stream/stream_constants.hpp"

namespace stream {

namespace {

/// The letter in lower case; any other character as it is.
// uses-cert: stamp GOLD A432-A99A-CBF2-170D
char lowered(char character) noexcept
{
    if (character < 'A' || character > 'Z') {
        return character;
    }
    return static_cast<char>(character - 'A' + 'a');
}

}  // namespace

// uses-cert: stamp GOLD EDB3-B6D3-9240-1DF7
bool equalsIgnoringCase(std::string_view left,
                        std::string_view right) noexcept
{
    return std::ranges::equal(left, right, {}, lowered, lowered);
}

// uses-cert: stamp GOLD D9B8-CCC5-0B67-F10F
bool startsWithIgnoringCase(std::string_view text,
                            std::string_view prefix) noexcept
{
    return equalsIgnoringCase(text.substr(0, prefix.size()), prefix);
}

// uses-cert: stamp GOLD 48CA-FBFC-BE0E-C088
std::string_view trimmed(std::string_view text) noexcept
{
    const std::size_t first = text.find_first_not_of(kBlankChars);
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(kBlankChars) - first + 1);
}

// uses-cert: stamp GOLD 2AB2-FFC6-D3FC-832E
std::optional<std::uint32_t> decimal(std::string_view digits) noexcept
{
    std::uint32_t number = 0;
    const char* const end = digits.data() + digits.size();
    const auto [stop, error] = std::from_chars(digits.data(), end, number);
    if (error != std::errc{} || stop != end) {
        return std::nullopt;
    }
    return number;
}

}  // namespace stream
