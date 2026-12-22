// uses-cert: stamp-file GOLD 8476-AC1D-A1D0-02DB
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
// uses-cert: stamp GOLD 0649-06EE-66E3-9A12
struct BootReport {
    /// The station list, migration included.
    LoadOutcome stations;
    /// The playback state.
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
