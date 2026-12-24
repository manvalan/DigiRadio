// uses-cert: stamp-file GOLD 4368-DA33-F074-1321
/// @file
/// Check of a text that will be shown to the listener.
#pragma once

#include <string_view>

namespace svc {

/// True when the text is well-formed UTF-8 with no control character.
[[nodiscard]] bool isPrintableUtf8(std::string_view text) noexcept;

}  // namespace svc
