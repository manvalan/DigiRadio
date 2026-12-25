// uses-cert: stamp-file GOLD E738-5435-97EB-A654
/// @file
/// The settle time, the compare, the single write and the read back.

#include "boot/safe_network_mirror_job.hpp"

#include "boot/safe_mirror_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 3CC7-601C-FDFB-85D8
SafeNetworkMirrorJob::SafeNetworkMirrorJob(
    const MirrorJobParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 7A98-D1A3-55DB-57D7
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

// uses-cert: stamp GOLD 90D0-1B43-B73A-A3D8
void SafeNetworkMirrorJob::restart() noexcept
{
    upSince_.reset();
    done_ = false;
    parts_.status.set(MirrorOutcome::NotSettled);
}

/// Another join proves nothing about its network yet.
// uses-cert: stamp GOLD 01B4-2C57-463F-560F
void SafeNetworkMirrorJob::follow(JoinGeneration generation) noexcept
{
    if (generation != seen_) {
        seen_ = generation;
        restart();
    }
}

// uses-cert: stamp GOLD 929C-4483-9F1A-F278
void SafeNetworkMirrorJob::mark(core::Instant<core::ms> now) noexcept
{
    if (!upSince_) {
        upSince_ = now;
    }
}

// uses-cert: stamp GOLD 3A80-4F5C-0149-192B
bool SafeNetworkMirrorJob::settled(core::Instant<core::ms> now) const noexcept
{
    return now - *upSince_ >= kMirrorSettle;
}

/// An update leaves the copy for a later tick; every other end is final
/// until the link drops or another join is made.
// uses-cert: stamp GOLD DA36-C39F-675F-B556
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
// uses-cert: stamp GOLD E9BB-6FF1-8865-D879
void SafeNetworkMirrorJob::replace(const SafeCopyCredentials& image)
{
    const SafeCopyState held = stateOf(image.network());
    if (held == SafeCopyState::Same) {
        keepSame(image.network());
    } else if (!MirrorDecision::shouldCopy(held, parts_.store.newer.read(),
                                           LinkProven::Yes)) {
        parts_.status.set(MirrorOutcome::SafeKept);
    } else if (storeFailed_) {
        parts_.status.set(MirrorOutcome::StoreFailed);
    } else {
        write(image);
    }
}

/// Nothing to write in the safe namespace. A mark that cannot be cleared
/// stays for the next link.
// uses-cert: stamp GOLD F070-E00E-9890-4890
void SafeNetworkMirrorJob::keepSame(const WifiCredentials& network)
{
    parts_.status.set(MirrorOutcome::SameAlready);
    if (MirrorDecision::clearsMark(SafeCopyState::Same,
                                   parts_.store.newer.read(),
                                   savedAs(network), LinkProven::Yes)) {
        static_cast<void>(parts_.store.newer.clear());
    }
}

/// A production store that cannot be read says nothing: not the saved one.
// uses-cert: stamp GOLD E2FD-AA2B-569A-C37A
JoinedProduction SafeNetworkMirrorJob::savedAs(
    const WifiCredentials& network) const
{
    const auto saved = parts_.store.production.read();
    return saved && sameNetwork(*saved, network) ? JoinedProduction::Yes
                                                 : JoinedProduction::No;
}

/// A mark that cannot be cleared lets one more copy replace the network.
// uses-cert: stamp GOLD 49DA-0B15-6389-76D5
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
// uses-cert: stamp GOLD C6F4-D337-9438-E1BC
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
