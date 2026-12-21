// uses-cert: stamp-file GOLD CA30-BCDD-A15E-F840
/// @file
/// The pieces of the roaming that the board health tests drive together.
#pragma once

#include "../boot_core/roaming_fakes.hpp"
#include "boot/roaming_service.hpp"
#include "boot_shell/esp_wifi_roaming.hpp"
#include "fake_esp_roaming_api.hpp"

namespace boot_shell_test {

/// Fake seam, the adapter over it, a fake update state and the service.
// uses-cert: stamp GOLD A696-AE29-769B-9663
struct RoamingRig {
    /// Seam the test sets.
    FakeEspRoamingApi api;
    /// Adapter over the seam.
    boot_shell::EspWifiRoaming radio{api};
    /// Update state of the service.
    roam_test::FakeOta update;
    /// The service that the health source reads.
    boot::RoamingService service{radio, update};
};

}  // namespace boot_shell_test
