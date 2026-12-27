// uses-cert: stamp-file GOLD E14A-9EBE-D4B4-2E57
/// @file
/// Members of the scan answers that json_keys.hpp has no room for.
#pragma once

#include <string_view>

namespace api::keys {

/// A DAB service whose ensemble list never settled: the list is partial.
inline constexpr std::string_view kPartial = "partial";

}  // namespace api::keys
