// uses-cert: stamp-file GOLD 5EA5-8E4D-B305-1BB4
/// @file
/// The stores of the radio over fakes, as the composition builds them.
#pragma once

#include "compose/station_load_watch.hpp"
#include "services/fake_legacy_stations.hpp"
#include "services_compose/recording_store.hpp"
#include "svc/station_migration.hpp"
#include "svc/station_store.hpp"
#include "svc_shell/locked_playback_memory.hpp"

namespace compose_test {

/// Station list with its migration, watched, and the playback memory.
// uses-cert: stamp GOLD B450-BE67-111D-D752
struct StoreRig {
    /// The NVS of the services.
    RecordingStore kv;
    /// The NVS of the legacy firmware.
    legacy_test::FakeLegacyStations legacy;
    /// The saved stations.
    svc::StationStore stations{kv};
    /// The import of the legacy list.
    svc::StationMigration migration{kv, legacy, stations};
    /// What the boot and the reloader load through.
    compose::StationLoadWatch watch{migration};
    /// What was playing.
    svc_shell::LockedPlaybackMemory playback{kv};
};

}  // namespace compose_test
