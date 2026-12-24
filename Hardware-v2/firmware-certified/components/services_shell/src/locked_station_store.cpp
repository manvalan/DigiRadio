// uses-cert: stamp-file GOLD 6515-E19D-DA6E-3688
/// @file
/// Every call of the station store under one lock.

#include "svc_shell/locked_station_store.hpp"

#include <expected>
#include <mutex>
#include <utility>
#include <vector>

namespace svc_shell {

// uses-cert: stamp GOLD 9E08-16A3-DACC-9248
LockedStationStore::LockedStationStore(svc::IKeyValueStore& store)
    : store_(store)
{
}

// uses-cert: stamp GOLD D4DC-000A-9398-66E2
std::expected<void, svc::StationLoadError> LockedStationStore::load()
{
    const std::scoped_lock lock(mutex_);
    return store_.load();
}

// uses-cert: stamp GOLD 32ED-FC8C-DC4C-6B71
svc::StationListCondition LockedStationStore::condition() const
{
    const std::scoped_lock lock(mutex_);
    return store_.condition();
}

// uses-cert: stamp GOLD 0D68-76FF-F0C6-4F2C
std::vector<svc::Station> LockedStationStore::list() const
{
    const std::scoped_lock lock(mutex_);
    return store_.list();
}

// uses-cert: stamp GOLD 4D11-95D6-6157-03B6
std::expected<void, svc::StationListError> LockedStationStore::add(
    svc::Station station)
{
    const std::scoped_lock lock(mutex_);
    return store_.add(std::move(station));
}

// uses-cert: stamp GOLD F81F-7A9B-3383-811B
std::expected<void, svc::StationListError> LockedStationStore::removeAt(
    svc::PresetIndex index)
{
    const std::scoped_lock lock(mutex_);
    return store_.removeAt(index);
}

// uses-cert: stamp GOLD 14A4-9212-5A6E-3609
std::expected<void, svc::StationListError> LockedStationStore::reorder(
    svc::PresetIndex from, svc::PresetIndex to)
{
    const std::scoped_lock lock(mutex_);
    return store_.reorder(from, to);
}

std::expected<void, svc::StationListError>
// uses-cert: stamp GOLD 8EDE-9D8D-427F-4013
LockedStationStore::resetUnreadable(svc::ResetConfirmation confirmation)
{
    const std::scoped_lock lock(mutex_);
    return store_.resetUnreadable(confirmation);
}

}  // namespace svc_shell
