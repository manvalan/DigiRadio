// uses-cert: stamp-file GOLD 2CDF-4C2C-69EC-0254
/// @file
/// The pieces of the roaming that the board health tests drive together.
#pragma once

#include "../boot_core/roaming_fakes.hpp"
#include "boot/roaming_service.hpp"
#include "boot_shell/esp_wifi_roaming.hpp"
#include "fake_esp_roaming_api.hpp"

namespace boot_shell_test {

/// Fake seam, the adapter over it, a fake update state and the service.
// uses-cert: stamp GOLD 3311-01BD-9F48-1B7B
struct RoamingRig {
    /// Seam the test sets.
    FakeEspRoamingApi api;
    /// Adapter over the seam.
    boot_shell::EspWifiRoaming radio{api};
    /// Update state of the service.
    roam_test::FakeOta update;
    /// Status the service publishes and the health source reads.
    boot::WifiStatusCell status;
    /// The service that publishes to the cell.
    boot::RoamingService service{radio, update, status};
};

}  // namespace boot_shell_test
