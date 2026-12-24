// uses-cert: stamp-file GOLD DB19-ADB9-FCF1-7FB3
/// @file
/// The station list behind a mutex, for the tasks that share it.
#pragma once

#include <expected>
#include <mutex>
#include <vector>

#include "svc/key_value_store.hpp"
#include "svc/station_list.hpp"
#include "svc/station_store.hpp"
#include "svc/station_store_port.hpp"

namespace svc_shell {

/// svc::StationStore made safe between the HTTP and the services tasks.
/// The lock is held for a whole call, NVS access included: releasing it
/// around the write would let a second change start from the old list and
/// leave the saved bytes and the list in memory different.
// uses-cert: stamp GOLD 976D-7902-33CA-297A
class LockedStationStore final : public svc::IStationStore,
                                 public svc::IStationReset,
                                 public svc::IStationLoad {
public:
    /// Starts not loaded. The key-value store must outlive this one.
    explicit LockedStationStore(svc::IKeyValueStore& store);

    /// As svc::StationStore::load.
    [[nodiscard]] std::expected<void, svc::StationLoadError> load() override;

    /// As svc::StationStore::condition.
    [[nodiscard]] svc::StationListCondition condition() const override;

    /// A copy of the stations, taken under the lock.
    [[nodiscard]] std::vector<svc::Station> list() const override;

    /// As svc::StationStore::add.
    [[nodiscard]] std::expected<void, svc::StationListError> add(
        svc::Station station) override;

    /// As svc::StationStore::removeAt.
    [[nodiscard]] std::expected<void, svc::StationListError> removeAt(
        svc::PresetIndex index) override;

    /// As svc::StationStore::reorder.
    [[nodiscard]] std::expected<void, svc::StationListError> reorder(
        svc::PresetIndex from, svc::PresetIndex to) override;

    /// As svc::StationStore::resetUnreadable.
    [[nodiscard]] std::expected<void, svc::StationListError> resetUnreadable(
        svc::ResetConfirmation confirmation) override;

private:
    svc::StationStore store_;
    mutable std::mutex mutex_;
};

}  // namespace svc_shell
