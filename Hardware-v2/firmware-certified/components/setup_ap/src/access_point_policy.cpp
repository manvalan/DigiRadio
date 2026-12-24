// uses-cert: stamp-file GOLD 3BD0-A580-D46E-5341
/// @file
/// Delays before opening and closing the access point.

#include "setup_ap/access_point_policy.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD DF4E-F1AC-865C-A46B
AccessPointPolicy::AccessPointPolicy(const ApTiming& timing) noexcept
    : timing_(timing)
{
}

// uses-cert: stamp GOLD 2E2E-C26B-DA9C-F7D3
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

// uses-cert: stamp GOLD 4376-C19D-D16A-8277
void AccessPointPolicy::onFailure(core::Instant<core::ms> now) noexcept
{
    failedAt_ = now;
}

// uses-cert: stamp GOLD 1E54-8152-B05B-368F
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

// uses-cert: stamp GOLD A93F-15EC-3BB9-ABDD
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

// uses-cert: stamp GOLD 7DD3-8004-0B34-5C27
ApCommand AccessPointPolicy::decideOpen(
    core::Instant<core::ms> now) const noexcept
{
    if (upSince_ && now - *upSince_ >= timing_.linger) {
        return ApCommand::Close;
    }
    return ApCommand::Keep;
}

// uses-cert: stamp GOLD 260B-4F58-4898-2124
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
