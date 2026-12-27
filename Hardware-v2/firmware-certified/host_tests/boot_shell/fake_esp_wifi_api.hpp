// uses-cert: stamp-file GOLD 2BFC-C280-CE95-6434
/// @file
/// Fake Wi-Fi station seam of the boot-shell tests. Every call is recorded
/// in order, and the link events are raised by the test itself.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_wifi_api.hpp"

namespace boot_shell_test {

/// Failures the fake returns for each Wi-Fi call.
// uses-cert: stamp GOLD 4621-A28D-4AEC-439F
struct WifiFaults {
    /// Code returned by startStation.
    boot_shell::EspCode start = boot_shell::kEspOk;

    /// Code returned by setTxPowerQuarterDbm.
    boot_shell::EspCode power = boot_shell::kEspOk;

    /// Code returned by configure.
    boot_shell::EspCode configure = boot_shell::kEspOk;

    /// Code returned by join.
    boot_shell::EspCode join = boot_shell::kEspOk;
};

/// Everything the tests set and read on the fake Wi-Fi seam.
// uses-cert: stamp GOLD 3677-A835-BE99-F3A8
struct WifiState {
    /// Failures of the calls.
    WifiFaults faults;

    /// One entry per call, in order, such as "join".
    std::vector<std::string> calls;

    /// Address the station reports; empty when it has none.
    std::string ip;

    /// Network name given to the last configure.
    std::string configuredSsid;

    /// Passphrase given to the last configure.
    std::string configuredPassword;

    /// Why the link ended since the last join; a join forgets it.
    boot::JoinFailureCause failure = boot::JoinFailureCause::None;

    /// Transmit power given to the last setTxPowerQuarterDbm.
    std::int8_t txQuarterDbm = 0;
};

/// Wi-Fi station seam backed by a WifiState.
// uses-cert: stamp GOLD F677-49EE-1DE7-7DE8
class FakeEspWifiApi final : public boot_shell::IEspWifiApi {
public:
    /// Everything the tests set and read on this fake.
    WifiState state;

    /// Times the address was asked.
    mutable std::size_t addressAsks = 0;

    /// Starts the network interface; the fault, when set, is returned.
    [[nodiscard]] boot_shell::EspResult<void> startStation() override;

    /// Sets the transmit power and records it.
    [[nodiscard]] boot_shell::EspResult<void> setTxPowerQuarterDbm(
        std::int8_t quarterDbm) override;

    /// Stores the network settings and records them.
    [[nodiscard]] boot_shell::EspResult<void> configure(
        std::string_view ssid, std::string_view password) override;

    /// Why the link ended since the last join.
    [[nodiscard]] boot::JoinFailureCause joinFailure() const override;

    /// Records a join that starts now.
    [[nodiscard]] boot_shell::EspResult<void> join() override;

    /// Address the station reports.
    [[nodiscard]] std::string ipAddress() const override;

    /// Test setup: the station holds the address from now on.
    void setAddress(std::string address);

    /// Test setup: the station holds no address from now on.
    void clearAddress();
};

}  // namespace boot_shell_test
