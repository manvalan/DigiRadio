// uses-cert: stamp-file GOLD 5986-60FC-3551-A1E4
/// @file
/// Lets the tests compare the value of a health section with a text.
#pragma once

#include <optional>
#include <string>

#include "boot/section_value.hpp"

namespace boot_test {

/// The text of the value, or nullopt when there is none.
// uses-cert: stamp GOLD 1310-A215-C471-C62A
inline std::optional<std::string> textOf(
    const std::optional<boot::SectionValue>& value)
{
    if (!value.has_value()) {
        return std::nullopt;
    }
    return std::string(value->text());
}

}  // namespace boot_test
