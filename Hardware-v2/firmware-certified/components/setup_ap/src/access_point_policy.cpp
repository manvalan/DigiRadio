// uses-cert: stamp-file GOLD C0DE-0B35-101C-33F7
/// @file
/// Delays before opening and closing the access point.

#include "setup_ap/access_point_policy.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD 7E7D-5B0E-34E8-493D
AccessPointPolicy::AccessPointPolicy(const ApTiming& timing) noexcept
    : timing_(timing)
{
}

// uses-cert: stamp GOLD 8983-F9C5-08C5-28F9
ApCommand AccessPointPolicy::decide(const NetworkObservation& network,
                                    ApState state,
                                    core::Instant<core::ms> now) noexcept
{
    trackLink(network.link, now);
    return decideClosed(network, now);
}

// uses-cert: stamp GOLD D5D8-51A6-0A92-C65D
void AccessPointPolicy::trackLink(core::LinkState link,
                                  core::Instant<core::ms> now) noexcept
{
    if (link == core::LinkState::Up) {
        downSince_.reset();
    } else if (!downSince_) {
        downSince_ = now;
    }
}

// uses-cert: stamp GOLD F966-8528-1C8A-3122
ApCommand AccessPointPolicy::decideClosed(
    const NetworkObservation& network,
    core::Instant<core::ms> now) const noexcept
{
    if (!downSince_) {
        return ApCommand::Keep;
    }
    const bool unset = network.presence == boot::CredentialPresence::Missing;
    if (unset || now - *downSince_ >= timing_.openAfter) {
        return ApCommand::Open;
    }
    return ApCommand::Keep;
}

}  // namespace setup_ap
