// uses-cert: stamp-file GOLD 6B38-D1A2-5C2E-88FD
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
// uses-cert: stamp GOLD 6A37-DF21-D971-BDF4
class MdnsAnnouncer {
public:
    /// Announces the address through the seam, which must outlive this.
    MdnsAnnouncer(IMdnsApi& api, const MacAddress& mac);

    /// Starts the responder, sets the hostname and publishes the service.
    [[nodiscard]] std::expected<void, MdnsError> announce();

    /// To call after an IP change or a roaming: sets the hostname again, or
    /// does the whole announcement when it has not succeeded yet.
    [[nodiscard]] std::expected<void, MdnsError> reannounce();

    /// The hostname announced, without ".local".
    [[nodiscard]] const std::string& hostname() const noexcept;

private:
    [[nodiscard]] std::expected<void, MdnsError> applyHostname();
    [[nodiscard]] std::expected<void, MdnsError> publishService();

    IMdnsApi& api_;
    std::string hostname_;
    bool announced_ = false;
};

}  // namespace net_shell
