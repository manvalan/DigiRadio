// uses-cert: stamp-file GOLD A15F-E2A5-468D-DC0A
/// @file
/// Every call of the station store under one lock.

#include "svc_shell/locked_station_store.hpp"

#include <expected>
#include <mutex>
#include <utility>
#include <vector>

namespace svc_shell {

// uses-cert: stamp GOLD 94C3-485D-7D15-93A4
LockedStationStore::LockedStationStore(svc::IKeyValueStore& store)
    : store_(store)
{
}

// uses-cert: stamp GOLD 0CBD-5F06-CD83-53D5
std::expected<void, svc::StationLoadError> LockedStationStore::load()
{
    const std::scoped_lock lock(mutex_);
    return store_.load();
}

// uses-cert: stamp GOLD 523B-9848-7333-AA0E
svc::StationListCondition LockedStationStore::condition() const
{
    const std::scoped_lock lock(mutex_);
    return store_.condition();
}

// uses-cert: stamp GOLD DF12-0929-B90A-A7CF
std::vector<svc::Station> LockedStationStore::list() const
{
    const std::scoped_lock lock(mutex_);
    return store_.list();
}

// uses-cert: stamp GOLD 5E2F-11EE-8F9E-977C
std::expected<void, svc::StationListError> LockedStationStore::add(
    svc::Station station)
{
    const std::scoped_lock lock(mutex_);
    return store_.add(std::move(station));
}

// uses-cert: stamp GOLD 049B-C893-7DCA-E500
std::expected<void, svc::StationListError> LockedStationStore::removeAt(
    svc::PresetIndex index)
{
    const std::scoped_lock lock(mutex_);
    return store_.removeAt(index);
}

// uses-cert: stamp GOLD 1198-1C64-9E9F-F4AF
std::expected<void, svc::StationListError> LockedStationStore::reorder(
    svc::PresetIndex from, svc::PresetIndex to)
{
    const std::scoped_lock lock(mutex_);
    return store_.reorder(from, to);
}

std::expected<void, svc::StationListError>
// uses-cert: stamp GOLD 001F-B750-4270-9821
LockedStationStore::resetUnreadable(svc::ResetConfirmation confirmation)
{
    const std::scoped_lock lock(mutex_);
    return store_.resetUnreadable(confirmation);
}

}  // namespace svc_shell
