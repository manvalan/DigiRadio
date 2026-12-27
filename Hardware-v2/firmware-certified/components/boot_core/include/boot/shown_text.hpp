// uses-cert: stamp-file GOLD F559-541E-38C8-C1E1
/// @file
/// A text told by a module, made fit to be shown.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace boot {

/// The first most characters of the text, each one outside printable ASCII,
/// and each quote or backslash, replaced by kShownStandIn: what comes out is
/// written to JSON as it is, with no escape.
[[nodiscard]] std::string shownText(std::string_view text, std::size_t most);

}  // namespace boot
