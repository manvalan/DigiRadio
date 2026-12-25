// uses-cert: stamp-file GOLD 49AD-3569-9726-28E4
/// @file
/// A network the board has stored, and where it was stored.
#pragma once

#include <cstdint>

#include "boot/wifi_credentials.hpp"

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

}  // namespace boot
