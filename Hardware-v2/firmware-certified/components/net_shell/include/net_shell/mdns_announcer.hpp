// uses-cert: stamp-file GOLD 6717-6D17-4815-B04C
/// @file
/// Announces the radio on the local network, so that the app finds it.
#pragma once

#include <cstdint>
#include <expected>
#include <string>

#include "net_shell/mdns_api.hpp"
#include "net_shell/mdns_constants.hpp"

namespace net_shell {

/// Step of the announcement that failed.
/// How far the announcement has gone. The responder is started once: a
/// retry after a refused hostname or service starts from the next step.
enum class MdnsStep : std::uint8_t {
    /// Nothing done yet.
    Idle,
    /// The responder runs; hostname or service still to publish.
    Started,
    /// Hostname and service published.
    Published,
};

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
// uses-cert: stamp GOLD 7AB6-BB3F-DFBA-5E7C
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
    [[nodiscard]] std::expected<void, MdnsError> start();
    [[nodiscard]] std::expected<void, MdnsError> applyHostname();
    [[nodiscard]] std::expected<void, MdnsError> publishService();

    IMdnsApi& api_;
    std::string hostname_;
    MdnsStep step_ = MdnsStep::Idle;
};

}  // namespace net_shell
