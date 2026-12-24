// uses-cert: stamp-file GOLD F54D-716E-FF7F-0310
/// @file
/// Text values of the JSON the legacy firmware stored.
#pragma once

#include <string>
#include <string_view>

namespace svc {

/// The text with its escapes resolved, as the legacy firmware showed it.
/// An escape it did not understand stays as it is.
[[nodiscard]] std::string unescapeLegacyText(std::string_view raw);

}  // namespace svc
