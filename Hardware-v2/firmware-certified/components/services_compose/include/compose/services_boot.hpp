// uses-cert: stamp-file GOLD AED6-C70E-2216-D24D
/// @file
/// The start-up loads of the services, each one on its own.
#pragma once

#include <cstdint>

#include "svc/station_store_port.hpp"
#include "svc_shell/locked_playback_memory.hpp"

namespace compose {

/// The stores the boot loads; all must outlive it.
// uses-cert: stamp GOLD 0C84-464B-3170-CF4A
struct BootStores {
    /// The station list, behind its legacy migration.
    svc::IStationLoad& stations;
    /// The playback state.
    svc_shell::LockedPlaybackMemory& playback;
};

/// How one load went; the health card tells why.
enum class LoadOutcome : std::uint8_t { Ready, Failed };

/// How every load of the boot went.
// uses-cert: stamp GOLD 5FED-B4CC-9FC7-07C9
struct BootReport {
    LoadOutcome stations;
    LoadOutcome playback;
};

/// Loads the stored state in order. A failed load never stops the others:
/// the radio starts with what it could read.
// uses-cert: stamp GOLD 67B8-B258-0AC5-9A9C
class ServicesBoot {
public:
    /// Nothing is read until run.
    explicit ServicesBoot(BootStores stores) noexcept;

    /// Stations first, then the playback state.
    [[nodiscard]] BootReport run();

private:
    /// Imports the legacy list when due and loads the stations.
    [[nodiscard]] LoadOutcome loadStations();

    /// Loads the playback state.
    [[nodiscard]] LoadOutcome loadPlayback();

    BootStores stores_;
};

}  // namespace compose
