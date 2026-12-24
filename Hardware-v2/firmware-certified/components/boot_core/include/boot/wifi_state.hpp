// uses-cert: stamp-file GOLD DE9B-7541-1F68-D6B0
/// @file
/// The Wi-Fi state that the health card names.
#pragma once

#include <cstdint>

namespace boot {

/// Where the Wi-Fi of the board is, as the health card names it.
enum class WifiState : std::uint8_t {
    /// The station has joined the network.
    Connected,
    /// The station has credentials and has not joined yet.
    Connecting,
    /// There are no credentials to join with.
    NoCredentials,
    /// The network stack did not start.
    StackError,
};

}  // namespace boot
