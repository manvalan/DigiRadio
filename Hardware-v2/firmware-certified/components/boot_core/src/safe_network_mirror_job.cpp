// uses-cert: stamp-file GOLD C7A8-4717-2242-F36A
/// @file
/// The settle time, the compare, the single write and the read back.

#include "boot/safe_network_mirror_job.hpp"

#include "boot/safe_mirror_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 79F8-CB50-548D-E5F8
SafeNetworkMirrorJob::SafeNetworkMirrorJob(
    const MirrorJobParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 01B8-8842-EF7B-2FF4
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

// uses-cert: stamp GOLD 821D-8B4A-3B23-B697
void SafeNetworkMirrorJob::restart() noexcept
{
    upSince_.reset();
    done_ = false;
    parts_.status.set(MirrorOutcome::NotSettled);
}

/// Another join proves nothing about its network yet.
// uses-cert: stamp GOLD E8A0-2D2F-788E-EC54
void SafeNetworkMirrorJob::follow(JoinGeneration generation) noexcept
{
    if (generation != seen_) {
        seen_ = generation;
        restart();
    }
}

// uses-cert: stamp GOLD BD6C-B4F6-10B9-8856
void SafeNetworkMirrorJob::mark(core::Instant<core::ms> now) noexcept
{
    if (!upSince_) {
        upSince_ = now;
    }
}

// uses-cert: stamp GOLD 9920-C539-4594-4B6F
bool SafeNetworkMirrorJob::settled(core::Instant<core::ms> now) const noexcept
{
    return now - *upSince_ >= kMirrorSettle;
}

/// An update leaves the copy for a later tick; every other end is final
/// until the link drops or another join is made.
// uses-cert: stamp GOLD B1F1-4902-F77A-9165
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

// uses-cert: stamp GOLD 6A5B-D931-0150-15F0
void SafeNetworkMirrorJob::write(const SafeCopyCredentials& image)
{
    storeFailed_ = !parts_.mirror.store(image) || !holds(image.network());
    parts_.status.set(storeFailed_ ? MirrorOutcome::StoreFailed
                                   : MirrorOutcome::Copied);
}

/// A namespace that cannot be read holds no network.
// uses-cert: stamp GOLD 80F9-A6C7-2FB8-7CBB
bool SafeNetworkMirrorJob::holds(const WifiCredentials& network) const
{
    const auto held = parts_.safe.read();
    return held && sameNetwork(*held, network);
}

}  // namespace boot
