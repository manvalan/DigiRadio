// uses-cert: stamp-file GOLD 70BD-787E-C82F-2DF3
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
