// uses-cert: stamp-file GOLD 8432-1F7F-1D9C-F959
/// @file
/// Lets the tests compare the value of a health section with a text.
#pragma once

#include <optional>
#include <string>

#include "boot/section_value.hpp"

namespace boot_test {

/// The text of the value, or nullopt when there is none.
// uses-cert: stamp GOLD A2AB-A8FC-75F8-4639
inline std::optional<std::string> textOf(
    const std::optional<boot::SectionValue>& value)
{
    if (!value.has_value()) {
        return std::nullopt;
    }
    return std::string(value->text());
}

}  // namespace boot_test
