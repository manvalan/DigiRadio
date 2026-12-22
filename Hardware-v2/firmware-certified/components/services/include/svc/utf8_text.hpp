// uses-cert: stamp-file GOLD 91AC-4DDB-2018-4E7C
/// @file
/// Check of a text that will be shown to the listener.
#pragma once

#include <string_view>

namespace svc {

/// True when the text is well-formed UTF-8 with no control character.
[[nodiscard]] bool isPrintableUtf8(std::string_view text) noexcept;

}  // namespace svc
