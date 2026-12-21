// uses-cert: stamp-file GOLD 8437-21CE-2B8A-EC15
/// @file
/// Announces the radio on the local network, so that the app finds it.
#pragma once

#include <expected>
#include <string>

#include "net_shell/mdns_api.hpp"
#include "net_shell/mdns_constants.hpp"

namespace net_shell {

/// Step of the announcement that failed.
enum class MdnsError {
    /// The responder did not start.
    InitFailed,
    /// The hostname was refused.
    HostnameFailed,
    /// The service was refused.
    ServiceFailed,
};

/// "igiradio-" and the last three bytes of the address in hexadecimal.
[[nodiscard]] std::string mdnsHostname(const MacAddress& mac);

/// Publishes <hostname>.local and the _http._tcp service on port 80, with
/// the hostname as instance name. A failure leaves the radio working and
/// reachable by address: the caller reports it (log, health) and goes on
/// with the boot, never stopping or restarting it.
// uses-cert: stamp GOLD 67E5-C37F-68EF-9B33
class MdnsAnnouncer {
public:
    /// Announces the address through the seam, which must outlive this.
    MdnsAnnouncer(IMdnsApi& api, const MacAddress& mac);

    /// Starts the responder, sets the hostname and publishes the service.
    /// Once that has succeeded, it succeeds without calling the responder,
    /// which follows the address changes by itself.
    [[nodiscard]] std::expected<void, MdnsError> announce();

    /// Whether an announcement has succeeded.
    [[nodiscard]] bool published() const noexcept;

    /// The hostname announced, without ".local".
    [[nodiscard]] const std::string& hostname() const noexcept;

private:
    [[nodiscard]] std::expected<void, MdnsError> applyHostname();
    [[nodiscard]] std::expected<void, MdnsError> publishService();

    IMdnsApi& api_;
    std::string hostname_;
    bool published_ = false;
};

}  // namespace net_shell
