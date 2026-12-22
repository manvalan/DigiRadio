// uses-cert: stamp-file GOLD 8CB2-86C6-A599-6E50
/// @file
/// Member names and values of the JSON of the Bluetooth commands.
#pragma once

#include <array>
#include <string_view>
#include <utility>

#include "bt1058/a2dp_tracker.hpp"

namespace bt1058 {

/// Member with the state of the module, named as on the health card.
constexpr char kJsonBtStateField[] = "bt";

/// Member with the A2DP state.
constexpr char kJsonA2dpField[] = "a2dp";

/// Member with the pairing window.
constexpr char kJsonPairingField[] = "pairing";

/// Pairing value of a request that was taken.
constexpr char kJsonPairingRequested[] = "requested";

/// Error code of a bt-pair refused because the module is not Ready.
constexpr char kErrorBtNotReady[] = "bt_not_ready";

/// Names of the A2DP states, in the order of A2dpState.
constexpr auto kA2dpNames = std::to_array<std::string_view>(
    {"unknown", "unsupported", "standby", "connecting", "connected",
     "streaming", "paused"});
static_assert(kA2dpNames.size() ==
              std::to_underlying(A2dpState::Paused) + 1U);

}  // namespace bt1058
