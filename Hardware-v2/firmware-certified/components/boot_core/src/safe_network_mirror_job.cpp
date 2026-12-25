// uses-cert: stamp-file GOLD E32B-F390-619F-0E55
/// @file
/// The settle time, the compare, the single write and the read back.

#include "boot/safe_network_mirror_job.hpp"

#include "boot/safe_mirror_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 5C44-ACDC-1D7F-8541
SafeNetworkMirrorJob::SafeNetworkMirrorJob(
    const MirrorJobParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD B2B8-1622-8F32-147A
void SafeNetworkMirrorJob::tick(core::Instant<core::ms> now)
{
    const auto& network = parts_.joined.credentials();
    if (!parts_.station.isConnected() || !network || !parts_.joined.proven()
        || !parts_.link.carries(*network)) {
        restart();
        return;
    }
    follow(parts_.joined.generation());
    mark(now);
    if (!done_ && settled(now)) {
        copy(*network);
    }
}

// uses-cert: stamp GOLD D8AC-3133-FFEE-8B25
void SafeNetworkMirrorJob::restart() noexcept
{
    upSince_.reset();
    done_ = false;
    parts_.status.set(MirrorOutcome::NotSettled);
}

/// Another join proves nothing about its network yet.
// uses-cert: stamp GOLD E266-D9EC-5CEA-B18E
void SafeNetworkMirrorJob::follow(JoinGeneration generation) noexcept
{
    if (generation != seen_) {
        seen_ = generation;
        restart();
    }
}

// uses-cert: stamp GOLD 7F34-E04A-FA5D-4381
void SafeNetworkMirrorJob::mark(core::Instant<core::ms> now) noexcept
{
    if (!upSince_) {
        upSince_ = now;
    }
}

// uses-cert: stamp GOLD 2D92-8BEE-0F2F-DF46
bool SafeNetworkMirrorJob::settled(core::Instant<core::ms> now) const noexcept
{
    return now - *upSince_ >= kMirrorSettle;
}

/// An update leaves the copy for a later tick; every other end is final
/// until the link drops or another join is made.
// uses-cert: stamp GOLD C5D5-8DBD-FE19-D5F8
void SafeNetworkMirrorJob::copy(const WifiCredentials& network)
{
    if (parts_.ota.inProgress()) {
        parts_.status.set(MirrorOutcome::OtaInProgress);
        return;
    }
    done_ = true;
    const auto image = SafeCopyCredentials::make(network.ssid(),
                                                 network.password().reveal());
    if (!image) {
        parts_.status.set(image.error());
        return;
    }
    replace(*image);
}

/// The link is proven here: tick() calls no sooner.
// uses-cert: stamp GOLD 20D2-70F7-98E5-350A
void SafeNetworkMirrorJob::replace(const SafeCopyCredentials& image)
{
    const SafeCopyState held = stateOf(image.network());
    if (held == SafeCopyState::Same) {
        parts_.status.set(MirrorOutcome::SameAlready);
    } else if (!MirrorDecision::shouldCopy(held, parts_.store.newer.read(),
                                           LinkProven::Yes)) {
        parts_.status.set(MirrorOutcome::SafeKept);
    } else if (storeFailed_) {
        parts_.status.set(MirrorOutcome::StoreFailed);
    } else {
        write(image);
    }
}

/// A mark that cannot be cleared lets one more copy replace the network.
// uses-cert: stamp GOLD F4BD-43A5-DB3B-822F
void SafeNetworkMirrorJob::write(const SafeCopyCredentials& image)
{
    storeFailed_ = !parts_.store.mirror.store(image) ||
                   stateOf(image.network()) != SafeCopyState::Same;
    if (storeFailed_) {
        parts_.status.set(MirrorOutcome::StoreFailed);
        return;
    }
    static_cast<void>(parts_.store.newer.clear());
    parts_.status.set(MirrorOutcome::Copied);
}

/// A storage that cannot be read may hold a network, so it counts as another
/// one; anything else that reads as no network is nothing to keep.
// uses-cert: stamp GOLD 9D2F-5608-A9EC-9D9A
SafeCopyState SafeNetworkMirrorJob::stateOf(
    const WifiCredentials& network) const
{
    const auto held = parts_.store.safe.read();
    if (held) {
        return sameNetwork(*held, network) ? SafeCopyState::Same
                                           : SafeCopyState::Different;
    }
    return held.error() == CredError::StoreUnavailable
               ? SafeCopyState::Different
               : SafeCopyState::Missing;
}

}  // namespace boot
