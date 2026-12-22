// uses-cert: stamp-file GOLD 62D9-1184-C345-7467
/// @file
/// Fake of the MAC seam of the boot shell.
#pragma once

#include "boot_shell/esp_mac_api.hpp"
#include "safe_ap_test_constants.hpp"

namespace boot_shell_test {

/// Answers what the test chose.
// uses-cert: stamp GOLD 4BA1-4EA4-8A2F-A886
class FakeEspMacApi final : public boot_shell::IEspMacApi {
public:
    /// MAC of the softAP answered, or the failure.
    boot_shell::EspResult<core::MacAddress> mac =
        core::MacAddress{kFirstMac};

    /// The scripted address.
    [[nodiscard]] boot_shell::EspResult<core::MacAddress>
    // uses-cert: stamp GOLD 53E0-8E3A-5B42-7BD1
    softApMac() const override
    {
        return mac;
    }
};

}  // namespace boot_shell_test
