// uses-cert: stamp-file GOLD 0F32-7980-729A-09F6
/// @file
/// A text told by a module, made fit to be shown.

#include "boot/shown_text.hpp"

#include "boot/shown_text_constants.hpp"

namespace boot {

namespace {

/// Whether the character is written as it is, with no escape.
// uses-cert: stamp GOLD BC60-84E0-4B59-99C2
[[nodiscard]] constexpr bool isShown(char character) noexcept
{
    return character >= kShownFirst && character <= kShownLast &&
           character != kShownQuote && character != kShownBackslash;
}

}  // namespace

// uses-cert: stamp GOLD 5BE4-95F4-8795-BE48
std::string shownText(std::string_view text, std::size_t most)
{
    std::string shown{text.substr(0, most)};
    for (char& character : shown) {
        if (!isShown(character)) {
            character = kShownStandIn;
        }
    }
    return shown;
}

}  // namespace boot
