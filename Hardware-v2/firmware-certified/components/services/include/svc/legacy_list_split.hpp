// uses-cert: stamp-file GOLD 4DCB-078B-7C63-FFAB
/// @file
/// The station objects of the legacy text, without reading them.
#pragma once

#include <optional>
#include <string_view>
#include <vector>

namespace svc {

/// The objects of {"stations":[...]}, braces included, or nothing when the
/// text is not exactly that structure. They point into the text.
[[nodiscard]] std::optional<std::vector<std::string_view>> splitLegacyList(
    std::string_view json);

}  // namespace svc
