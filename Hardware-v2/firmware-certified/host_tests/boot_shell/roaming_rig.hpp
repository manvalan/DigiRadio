// uses-cert: stamp-file GOLD A3E1-8139-86E4-63C9
/// @file
/// The pieces of the roaming that the board health tests drive together.
#pragma once

#include "../boot_core/roaming_fakes.hpp"
#include "boot/roaming_service.hpp"
#include "boot_shell/esp_wifi_roaming.hpp"
#include "fake_esp_roaming_api.hpp"

namespace boot_shell_test {

/// Fake seam, the adapter over it, a fake update state and the service.
// uses-cert: stamp GOLD D659-CAC3-C6BC-E7F5
struct RoamingRig {
    /// Seam the test sets.
    FakeEspRoamingApi api;
    /// Turn of the radio.
    boot_shell::ScanTurn turn;
    /// Adapter over the seam.
    boot_shell::EspWifiRoaming radio{api, turn};
    /// Update state of the service.
    roam_test::FakeOta update;
    /// Status the service publishes and the health source reads.
    boot::WifiStatusCell status;
    /// The service that publishes to the cell.
    boot::RoamingService service{radio, update, status};
};

}  // namespace boot_shell_test
