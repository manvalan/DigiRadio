// uses-cert: stamp-file GOLD 8700-CD39-CBDD-B188
/// @file
/// Announcement of the board on the local network, from the services loop.
#pragma once

#include <optional>

#include "boot/network_stack_status.hpp"
#include "composition/sta_mac.hpp"
#include "core/periodic.hpp"
#include "net_shell/mdns_announcer.hpp"
#include "net_shell/mdns_api.hpp"

namespace composition {

/// Announces igiradio-XXXXXX.local and its HTTP service once the network
/// stack runs, and tries again at every tick until it succeeds. The
/// responder then follows the address changes by itself, so a published
/// announcement is never repeated. Without the station address nothing is
/// announced: the name would not be the one of the board.
// uses-cert: stamp GOLD 08CF-8C3C-A263-BBCB
class MdnsPeriodic final : public core::IPeriodic {
public:
    /// The responder, the address reader and the stack status must outlive
    /// the work.
    MdnsPeriodic(net_shell::IMdnsApi& api, const IStaMac& mac,
                 const boot::NetworkStackStatusCell& stack) noexcept;

    /// Announces, unless it is done or the stack did not start.
    void tick(core::Instant<core::ms> now) override;

    /// Whether the announcement succeeded.
    [[nodiscard]] bool published() const noexcept;

private:
    /// Builds the announcer the first time the address is read.
    [[nodiscard]] bool haveAnnouncer();

    net_shell::IMdnsApi& api_;
    const IStaMac& mac_;
    const boot::NetworkStackStatusCell& stack_;
    std::optional<net_shell::MdnsAnnouncer> announcer_;
};

}  // namespace composition
