// uses-cert: stamp-file GOLD CB4D-02B5-8A9C-241D
/// @file
/// The two places the home Wi-Fi credentials are stored in.
#pragma once

#include <cstdint>

namespace boot {

/// Store the station takes its credentials from.
enum class CredentialOrigin : std::uint8_t {
    /// Written by the production firmware (wifi_prod).
    Production,
    /// Written from the access point of the safe image; only read here.
    Safe,
};

}  // namespace boot
