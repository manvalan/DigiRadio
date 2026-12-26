// uses-cert: stamp-file GOLD 979C-2622-E1CE-46D2
/// @file
/// The fake ports and gate under the real endpoints of net_api.
#pragma once

#include "fake_audio_control.hpp"
#include "fake_diag_source.hpp"
#include "fake_last_station.hpp"
#include "fake_listen_start.hpp"
#include "fake_station_reset.hpp"
#include "fake_station_store.hpp"
#include "fake_stored_audio_profile.hpp"
#include "fake_tuner_control.hpp"
#include "endpoint_test_support.hpp"

namespace net_shell_test {

/// The ports only the listening commands use.
// uses-cert: stamp GOLD A098-9420-A58C-0C1A
struct RecallPorts {
    api_test::FakeStoredAudioProfile profile;
    api_test::FakeLastStation last;
    api_test::ListenWorld listen;
};

/// The fake ports and gate under the real endpoints.
// uses-cert: stamp GOLD 4B98-7029-1D8C-5B3E
struct Ports {
    api_test::FakeTunerControl tuner;
    api_test::FakeAudioControl audio;
    api_test::FakeStationStore stations;
    api_test::FakeStationReset reset;
    api_test::FakeDiagSource diag;
    api_test::FakeCommandGate gate;
    RecallPorts recall;
};

}  // namespace net_shell_test
