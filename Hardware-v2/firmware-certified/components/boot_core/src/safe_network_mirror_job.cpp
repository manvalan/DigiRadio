// uses-cert: stamp-file GOLD 6176-3B70-F6E5-70BE
/// @file
/// The settle time, the compare, the single write and the read back.

#include "boot/safe_network_mirror_job.hpp"

#include "boot/safe_mirror_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 7A2B-9985-AC5A-32CB
SafeNetworkMirrorJob::SafeNetworkMirrorJob(
    const MirrorJobParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD D5BA-BD37-198D-451E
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

// uses-cert: stamp GOLD DD52-1D17-352D-C4E6
void SafeNetworkMirrorJob::restart() noexcept
{
    upSince_.reset();
    done_ = false;
    parts_.status.set(MirrorOutcome::NotSettled);
}

/// Another join proves nothing about its network yet.
// uses-cert: stamp GOLD D2A4-91C3-1514-1F4D
void SafeNetworkMirrorJob::follow(JoinGeneration generation) noexcept
{
    if (generation != seen_) {
        seen_ = generation;
        restart();
    }
}

// uses-cert: stamp GOLD D24C-7A34-F8C9-252A
void SafeNetworkMirrorJob::mark(core::Instant<core::ms> now) noexcept
{
    if (!upSince_) {
        upSince_ = now;
    }
}

// uses-cert: stamp GOLD 0CB6-9DBC-2EE1-B101
bool SafeNetworkMirrorJob::settled(core::Instant<core::ms> now) const noexcept
{
    return now - *upSince_ >= kMirrorSettle;
}

/// An update leaves the copy for a later tick; every other end is final
/// until the link drops or another join is made.
// uses-cert: stamp GOLD F925-4AD0-E036-84C8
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
    } else if (holds(network)) {
        parts_.status.set(MirrorOutcome::SameAlready);
    } else if (storeFailed_) {
        parts_.status.set(MirrorOutcome::StoreFailed);
    } else {
        write(*image);
    }
}

// uses-cert: stamp GOLD 9779-5CC9-52FC-1909
void SafeNetworkMirrorJob::write(const SafeCopyCredentials& image)
{
    storeFailed_ = !parts_.mirror.store(image) || !holds(image.network());
    parts_.status.set(storeFailed_ ? MirrorOutcome::StoreFailed
                                   : MirrorOutcome::Copied);
}

/// A namespace that cannot be read holds no network.
// uses-cert: stamp GOLD 6F6F-2CF1-57FD-5CF5
bool SafeNetworkMirrorJob::holds(const WifiCredentials& network) const
{
    const auto held = parts_.safe.read();
    return held && sameNetwork(*held, network);
}

}  // namespace boot
