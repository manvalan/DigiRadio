// uses-cert: stamp-file GOLD EE97-12F5-D77A-5109
/// @file
/// Periodic retry of a station list that could not be loaded.
#pragma once

#include <cstdint>
#include <optional>

#include "boot/periodic.hpp"
#include "svc/station_store_port.hpp"

namespace svc_shell {

/// Loads the list again while it is NotLoaded, at most once per period. An
/// Unreadable list is not retried: only the listener resets it.
// uses-cert: stamp GOLD 3EE6-24F1-2119-B8B7
class StationReloader final : public boot::IPeriodic {
public:
    /// Works on the loader, which must outlive the reloader.
    explicit StationReloader(svc::IStationLoad& load) noexcept;

    /// Tries a load when one is due at this uptime.
    void tick(std::uint32_t nowMs) override;

private:
    svc::IStationLoad& load_;
    std::optional<std::uint32_t> lastMs_;
};

}  // namespace svc_shell
