// uses-cert: stamp-file GOLD 7C7A-7D16-0DFD-EA61
/// @file
/// Delays before opening and closing the access point.

#include "setup_ap/access_point_policy.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD 5BD4-2FE8-7100-8773
AccessPointPolicy::AccessPointPolicy(const ApTiming& timing) noexcept
    : timing_(timing)
{
}

// uses-cert: stamp GOLD 24D2-93F1-8BF8-4D12
ApCommand AccessPointPolicy::decide(const NetworkObservation& network,
                                    ApState state,
                                    core::Instant<core::ms> now) noexcept
{
    trackLink(network.link, now);
    if (network.update == UpdateActivity::Running) {
        return ApCommand::Keep;
    }
    if (state == ApState::On) {
        return decideOpen(now);
    }
    if (state == ApState::Failed) {
        return decideFailed(network, now);
    }
    return decideClosed(network, now);
}

// uses-cert: stamp GOLD 3CCB-7812-DC7D-50EA
void AccessPointPolicy::onFailure(core::Instant<core::ms> now) noexcept
{
    failedAt_ = now;
}

// uses-cert: stamp GOLD 9D17-EDC6-7B16-D205
void AccessPointPolicy::trackLink(core::LinkState link,
                                  core::Instant<core::ms> now) noexcept
{
    if (link == core::LinkState::Up) {
        downSince_.reset();
        upSince_ = upSince_.value_or(now);
    } else {
        upSince_.reset();
        downSince_ = downSince_.value_or(now);
    }
}

// uses-cert: stamp GOLD 81C7-D5CA-299E-C688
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

// uses-cert: stamp GOLD 498C-3BBF-A09F-D4D7
ApCommand AccessPointPolicy::decideOpen(
    core::Instant<core::ms> now) const noexcept
{
    if (upSince_ && now - *upSince_ >= timing_.linger) {
        return ApCommand::Close;
    }
    return ApCommand::Keep;
}

// uses-cert: stamp GOLD 3C8E-23E1-DBCF-9C70
ApCommand AccessPointPolicy::decideFailed(
    const NetworkObservation& network,
    core::Instant<core::ms> now) const noexcept
{
    // Back on the network: whatever the failed opening left is closed.
    if (network.link == core::LinkState::Up) {
        return decideOpen(now);
    }
    if (failedAt_ && now - *failedAt_ < timing_.retryAfter) {
        return ApCommand::Keep;
    }
    return decideClosed(network, now);
}

}  // namespace setup_ap
