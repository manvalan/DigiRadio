// uses-cert: stamp-file GOLD 746C-6FBB-DCEE-1804
/// @file
/// The member of /api/tuner/signal that says how old the last tune is.
#pragma once

#include <string_view>

namespace api::keys {

/// Milliseconds since the last tune that worked; null before any.
constexpr std::string_view kMsSinceTune = "ms_since_tune";

}  // namespace api::keys
