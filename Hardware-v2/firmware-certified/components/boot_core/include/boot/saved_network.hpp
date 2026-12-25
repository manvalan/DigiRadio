// uses-cert: stamp-file GOLD D0D0-4E34-D2E4-D8CF
/// @file
/// A network the board has stored, and where it was stored.
#pragma once

#include <cstdint>

#include "boot/wifi_credentials.hpp"
#include "core/quantity.hpp"

namespace boot {

/// The namespace a saved network comes from.
enum class CredentialOrigin : std::uint8_t {
    /// The one of the production firmware.
    Production,
    /// The one the safe image uses.
    SafeCopy
};

/// A stored network and its origin.
// uses-cert: stamp GOLD E2C5-77FF-762D-5DD7
struct SavedNetwork {
    /// Name and password.
    WifiCredentials credentials;
    /// Where it is stored.
    CredentialOrigin origin;
};

/// A saved network that a scan heard.
// uses-cert: stamp GOLD 6D6C-5AEA-CBDF-0023
struct HeardNetwork {
    /// Which saved network it is.
    CredentialOrigin origin;
    /// Signal of its strongest node.
    core::Level<core::dBm> rssi{0};
};

}  // namespace boot
