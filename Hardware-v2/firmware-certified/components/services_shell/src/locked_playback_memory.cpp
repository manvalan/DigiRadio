// uses-cert: stamp-file GOLD 1C33-B018-197A-EBFF
/// @file
/// Every call of the playback memory under one lock.

#include "svc_shell/locked_playback_memory.hpp"

#include <cstdint>
#include <expected>
#include <mutex>

namespace svc_shell {

// uses-cert: stamp GOLD 2E31-E4A1-7194-755E
LockedPlaybackMemory::LockedPlaybackMemory(svc::IKeyValueStore& store)
    : memory_(store)
{
}

// uses-cert: stamp GOLD EF62-5059-D887-2159
std::expected<void, svc::PlaybackLoadError> LockedPlaybackMemory::load()
{
    const std::scoped_lock lock(mutex_);
    return memory_.load();
}

// uses-cert: stamp GOLD 44D6-9F73-AC8E-E220
std::expected<void, svc::StoreError> LockedPlaybackMemory::tick(
    core::Instant<core::ms> now)
{
    const std::scoped_lock lock(mutex_);
    return memory_.tick(now);
}

// uses-cert: stamp GOLD 2CB2-1A9A-54FD-519F
std::expected<void, svc::PlaybackError> LockedPlaybackMemory::chooseStation(
    const svc::TuneTarget& target, core::Instant<core::ms> now)
{
    const std::scoped_lock lock(mutex_);
    return memory_.chooseStation(target, now);
}

// uses-cert: stamp GOLD 163F-D359-1A6A-E153
std::expected<void, svc::PlaybackError> LockedPlaybackMemory::chooseVolume(
    core::VolumeLevel volume, core::Instant<core::ms> now)
{
    const std::scoped_lock lock(mutex_);
    return memory_.chooseVolume(volume, now);
}

// uses-cert: stamp GOLD 43CB-D4C1-63A5-FAC4
std::expected<void, svc::PlaybackError> LockedPlaybackMemory::chooseSource(
    svc::AudioSource source, core::Instant<core::ms> now)
{
    const std::scoped_lock lock(mutex_);
    return memory_.chooseSource(source, now);
}

// uses-cert: stamp GOLD B4A7-B5EA-8078-B279
svc::PlaybackState LockedPlaybackMemory::current() const
{
    const std::scoped_lock lock(mutex_);
    return memory_.current();
}

// uses-cert: stamp GOLD 4C14-64F1-9A2C-8C09
svc::PlaybackStatus LockedPlaybackMemory::status() const
{
    const std::scoped_lock lock(mutex_);
    return memory_.status();
}

}  // namespace svc_shell
