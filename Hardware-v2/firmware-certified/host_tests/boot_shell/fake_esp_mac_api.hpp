// uses-cert: stamp-file GOLD A374-C002-BE83-1C0A
/// @file
/// Fake of the MAC seam of the boot shell.
#pragma once

#include "boot_shell/esp_mac_api.hpp"
#include "safe_ap_test_constants.hpp"

namespace boot_shell_test {

/// Answers what the test chose.
// uses-cert: stamp GOLD 6999-0810-D570-8805
class FakeEspMacApi final : public boot_shell::IEspMacApi {
public:
    /// MAC of the softAP answered, or the failure.
    boot_shell::EspResult<core::MacAddress> mac =
        core::MacAddress{kFirstMac};

    /// The scripted address.
    [[nodiscard]] boot_shell::EspResult<core::MacAddress>
    // uses-cert: stamp GOLD 12B7-9316-3702-F1E2
    softApMac() const override
    {
        return mac;
    }
};

}  // namespace boot_shell_test
