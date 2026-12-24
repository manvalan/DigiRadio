// uses-cert: stamp-file GOLD 371D-0EA8-D04F-24B2
/// @file
/// Announcement of the board on the local network.
#include "composition/mdns_periodic.hpp"

namespace composition {

// uses-cert: stamp GOLD 0510-BB1B-0C95-D8F2
MdnsPeriodic::MdnsPeriodic(net_shell::IMdnsApi& api, const IStaMac& mac,
                           const boot::NetworkStackStatusCell& stack) noexcept
    : api_{api}, mac_{mac}, stack_{stack}
{
}

// uses-cert: stamp GOLD FDDC-2948-61A3-53B3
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

// uses-cert: stamp GOLD 2335-B5B8-C1BA-0AC4
bool MdnsPeriodic::published() const noexcept
{
    return announcer_.has_value() && announcer_->published();
}

// uses-cert: stamp GOLD 8DF5-08BF-E4FE-32B9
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
