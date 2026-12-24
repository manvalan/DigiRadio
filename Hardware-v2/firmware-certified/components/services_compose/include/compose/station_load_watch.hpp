// uses-cert: stamp-file GOLD 8411-F357-D4C8-2F82
/// @file
/// Says when the station list is no longer written by the services task.
#pragma once

#include <atomic>
#include <expected>

#include "svc/station_store_port.hpp"

namespace compose {

/// Stands in front of the loader the boot and the reloader use. The reloader
/// stops once the list is no longer NotLoaded: from then on the services
/// task does not write it, and another task may read the store.
// uses-cert: stamp GOLD C178-3E9B-1AB8-83F3
class StationLoadWatch final : public svc::IStationLoad {
public:
    /// The loader must outlive the watch.
    explicit StationLoadWatch(svc::IStationLoad& loader) noexcept;

    /// Loads through the loader and records whether the list is settled.
    [[nodiscard]] std::expected<void, svc::StationLoadError> load() override;

    /// The condition the loader reports; for the loading task only.
    [[nodiscard]] svc::StationListCondition condition() const override;

    /// True once a load left the list Loaded or Unreadable; any task may ask.
    [[nodiscard]] bool settled() const noexcept;

private:
    svc::IStationLoad& loader_;
    std::atomic<bool> settled_{false};
};

}  // namespace compose
