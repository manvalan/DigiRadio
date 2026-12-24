// uses-cert: stamp-file GOLD A64C-DC58-99F4-65DF
/// @file
/// Seam over the mDNS responder.
#pragma once

#include <cstdint>
#include <string>

#include "boot_shell/esp_values.hpp"

namespace net_shell {

/// One service to announce. The pointers need to live during the call only.
// uses-cert: stamp GOLD 007D-9BF8-6ED9-05F8
struct MdnsService {
    /// Name shown to who browses.
    const char* instance;
    /// Service type, such as "_http".
    const char* type;
    /// Protocol, such as "_tcp".
    const char* proto;
    /// Port of the service.
    std::uint16_t port;
};

/// The mDNS responder of the board.
// uses-cert: stamp GOLD 58CA-0817-9285-77A2
class IMdnsApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IMdnsApi() = default;

    /// Starts the responder. Succeeds when it is already running.
    [[nodiscard]] virtual boot_shell::EspResult<void> init() = 0;

    /// Sets the name answered as <name>.local; setting it again announces it
    /// anew.
    [[nodiscard]] virtual boot_shell::EspResult<void> setHostname(
        const std::string& hostname) = 0;

    /// Publishes a service.
    [[nodiscard]] virtual boot_shell::EspResult<void> addService(
        const MdnsService& service) = 0;
};

}  // namespace net_shell
