// uses-cert: stamp-file GOLD BE0F-8B01-74A0-ED6E
/// @file
/// Periodic retry of a station list that could not be loaded.
#pragma once

#include <optional>

#include "core/periodic.hpp"
#include "core/point.hpp"
#include "svc/station_store_port.hpp"

namespace svc_shell {

/// Loads the list again while it is NotLoaded, at most once per period. An
/// Unreadable list is not retried: only the listener resets it.
// uses-cert: stamp GOLD 711E-B63E-094E-E98E
class StationReloader final : public core::IPeriodic {
public:
    /// Works on the loader, which must outlive the reloader.
    explicit StationReloader(svc::IStationLoad& load) noexcept;

    /// Tries a load when one is due at this uptime.
    void tick(core::Instant<core::ms> now) override;

private:
    svc::IStationLoad& load_;
    std::optional<core::Instant<core::ms>> last_;
};

}  // namespace svc_shell
