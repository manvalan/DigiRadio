// uses-cert: stamp-file GOLD 0436-A75A-6EC0-8F6E
/// @file
/// Words of the button.
#include "button/button_words.hpp"

#include <cstddef>

#include "button/button_constants.hpp"

namespace button {

// uses-cert: stamp GOLD 19EB-004E-F1FA-775D
std::string_view wordOf(ToggleOutcome outcome) noexcept
{
    return kToggleWords[static_cast<std::size_t>(outcome)];
}

}  // namespace button
