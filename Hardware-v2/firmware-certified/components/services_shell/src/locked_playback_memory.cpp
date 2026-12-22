// uses-cert: stamp-file GOLD 953C-4DCB-5D26-47BF
/// @file
/// Every call of the playback memory under one lock.

#include "svc_shell/locked_playback_memory.hpp"

#include <cstdint>
#include <expected>
#include <mutex>

namespace svc_shell {

// uses-cert: stamp GOLD EB28-8C31-D62C-024C
LockedPlaybackMemory::LockedPlaybackMemory(svc::IKeyValueStore& store)
    : memory_(store)
{
}

// uses-cert: stamp GOLD D310-8A9A-6D9C-8782
std::expected<void, svc::PlaybackLoadError> LockedPlaybackMemory::load()
{
    const std::scoped_lock lock(mutex_);
    return memory_.load();
}

// uses-cert: stamp GOLD D248-BF34-F93E-9C23
std::expected<void, svc::StoreError> LockedPlaybackMemory::tick(
    std::uint32_t nowMs)
{
    const std::scoped_lock lock(mutex_);
    return memory_.tick(nowMs);
}

// uses-cert: stamp GOLD FEBF-85A1-25FB-FF7A
std::expected<void, svc::PlaybackError> LockedPlaybackMemory::chooseStation(
    const svc::TuneTarget& target, std::uint32_t nowMs)
{
    const std::scoped_lock lock(mutex_);
    return memory_.chooseStation(target, nowMs);
}

// uses-cert: stamp GOLD E6E7-CF0C-BE8B-A069
std::expected<void, svc::PlaybackError> LockedPlaybackMemory::chooseVolume(
    int volumeDb, std::uint32_t nowMs)
{
    const std::scoped_lock lock(mutex_);
    return memory_.chooseVolume(volumeDb, nowMs);
}

// uses-cert: stamp GOLD 5994-5183-3A33-5681
std::expected<void, svc::PlaybackError> LockedPlaybackMemory::chooseSource(
    svc::AudioSource source, std::uint32_t nowMs)
{
    const std::scoped_lock lock(mutex_);
    return memory_.chooseSource(source, nowMs);
}

// uses-cert: stamp GOLD 2BE1-84CE-E011-D718
svc::PlaybackState LockedPlaybackMemory::current() const
{
    const std::scoped_lock lock(mutex_);
    return memory_.current();
}

// uses-cert: stamp GOLD EC3D-5D17-ED4B-E8F4
svc::PlaybackStatus LockedPlaybackMemory::status() const
{
    const std::scoped_lock lock(mutex_);
    return memory_.status();
}

}  // namespace svc_shell
