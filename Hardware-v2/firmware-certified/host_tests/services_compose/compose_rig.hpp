// uses-cert: stamp-file GOLD BB8C-92B8-AD7E-0D20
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
// uses-cert: stamp GOLD 2D23-520D-440F-03A1
struct StoreRig {
    RecordingStore kv;
    legacy_test::FakeLegacyStations legacy;
    svc::StationStore stations{kv};
    svc::StationMigration migration{kv, legacy, stations};
    compose::StationLoadWatch watch{migration};
    svc_shell::LockedPlaybackMemory playback{kv};
};

}  // namespace compose_test
