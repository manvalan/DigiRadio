// uses-cert: stamp-file GOLD 1495-2A32-8E88-6E6E
/// @file
/// Every call of the playback memory under one lock.

#include "svc_shell/locked_playback_memory.hpp"

#include <cstdint>
#include <expected>
#include <mutex>

namespace svc_shell {

// uses-cert: stamp GOLD EB9D-A7CE-0ABA-8580
LockedPlaybackMemory::LockedPlaybackMemory(svc::IKeyValueStore& store)
    : memory_(store)
{
}

// uses-cert: stamp GOLD 7787-66BF-AD31-BEB9
std::expected<void, svc::PlaybackLoadError> LockedPlaybackMemory::load()
{
    const std::scoped_lock lock(mutex_);
    return memory_.load();
}

// uses-cert: stamp GOLD 85C1-02A2-87DF-F6B8
std::expected<void, svc::StoreError> LockedPlaybackMemory::tick(
    core::Instant<core::ms> now)
{
    const std::scoped_lock lock(mutex_);
    return memory_.tick(now);
}

// uses-cert: stamp GOLD 2D47-375C-429B-461B
std::expected<void, svc::PlaybackError> LockedPlaybackMemory::chooseStation(
    const svc::TuneTarget& target, core::Instant<core::ms> now)
{
    const std::scoped_lock lock(mutex_);
    return memory_.chooseStation(target, now);
}

// uses-cert: stamp GOLD 9E51-2B05-9246-13AA
std::expected<void, svc::PlaybackError> LockedPlaybackMemory::chooseVolume(
    core::VolumeLevel volume, core::Instant<core::ms> now)
{
    const std::scoped_lock lock(mutex_);
    return memory_.chooseVolume(volume, now);
}

// uses-cert: stamp GOLD F0D5-BC2A-C115-8F30
std::expected<void, svc::PlaybackError> LockedPlaybackMemory::chooseSource(
    svc::AudioSource source, core::Instant<core::ms> now)
{
    const std::scoped_lock lock(mutex_);
    return memory_.chooseSource(source, now);
}

// uses-cert: stamp GOLD E2F9-B29C-B909-7085
svc::PlaybackState LockedPlaybackMemory::current() const
{
    const std::scoped_lock lock(mutex_);
    return memory_.current();
}

// uses-cert: stamp GOLD 1073-BBA0-CE45-EA7F
svc::PlaybackStatus LockedPlaybackMemory::status() const
{
    const std::scoped_lock lock(mutex_);
    return memory_.status();
}

}  // namespace svc_shell
