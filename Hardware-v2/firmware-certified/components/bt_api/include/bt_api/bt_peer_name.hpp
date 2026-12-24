// uses-cert: stamp-file GOLD C404-79FE-8BAE-CB18
/// @file
/// The name of a speaker as the API takes it.
#pragma once

#include <string_view>

#include "api/bluetooth_views.hpp"

namespace bt_api {

/// The name, or an empty one when the module told a name the API refuses.
[[nodiscard]] api::BtPeerName peerNameOf(std::string_view text);

}  // namespace bt_api
