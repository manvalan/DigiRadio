// uses-cert: stamp-file GOLD 7082-D306-EED4-3931
/// @file
/// Announcement of the board on the local network.
#include "composition/mdns_periodic.hpp"

namespace composition {

// uses-cert: stamp GOLD C02C-CB27-31BE-DC36
MdnsPeriodic::MdnsPeriodic(net_shell::IMdnsApi& api, const IStaMac& mac,
                           const boot::NetworkStackStatusCell& stack) noexcept
    : api_{api}, mac_{mac}, stack_{stack}
{
}

// uses-cert: stamp GOLD 9AC2-99AA-15A5-C8AE
void MdnsPeriodic::tick(core::Instant<core::ms> /*now*/)
{
    if (published() || stack_.get() != boot::NetworkStackStatus::Started) {
        return;
    }
    if (haveAnnouncer()) {
        // A failure is tried again at the next tick: nothing to keep.
        static_cast<void>(announcer_->announce());
    }
}

// uses-cert: stamp GOLD 7792-CF44-E92B-4E73
bool MdnsPeriodic::published() const noexcept
{
    return announcer_.has_value() && announcer_->published();
}

// uses-cert: stamp GOLD E645-E438-0CA5-D89E
bool MdnsPeriodic::haveAnnouncer()
{
    if (!announcer_.has_value()) {
        const auto mac = mac_.read();
        if (mac.has_value()) {
            announcer_.emplace(api_, *mac);
        }
    }
    return announcer_.has_value();
}

}  // namespace composition
