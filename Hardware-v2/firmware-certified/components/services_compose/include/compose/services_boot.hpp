// uses-cert: stamp-file GOLD 4E3B-2983-4A0F-2A3E
/// @file
/// The start-up loads of the services, each one on its own.
#pragma once

#include <cstdint>

#include "svc/station_store_port.hpp"
#include "svc_shell/locked_playback_memory.hpp"

namespace compose {

/// The stores the boot loads; all must outlive it.
// uses-cert: stamp GOLD 8B53-CD3D-7DEA-6C5F
struct BootStores {
    /// The station list, behind its legacy migration.
    svc::IStationLoad& stations;
    /// The playback state.
    svc_shell::LockedPlaybackMemory& playback;
};

/// How one load went; the health card tells why.
enum class LoadOutcome : std::uint8_t { Ready, Failed };

/// How every load of the boot went.
// uses-cert: stamp GOLD 08F7-4305-9D32-33AB
struct BootReport {
    /// The station list, migration included.
    LoadOutcome stations;
    /// The playback state.
    LoadOutcome playback;
};

/// Loads the stored state in order. A failed load never stops the others:
/// the radio starts with what it could read.
// uses-cert: stamp GOLD D752-1AA5-792E-564D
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
