// uses-cert: stamp-file GOLD DCE7-8A4B-A44A-C7FF
/// @file
/// Fake Wi-Fi station seam of the boot-shell tests. Every call is recorded
/// in order, and the link events are raised by the test itself.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_wifi_api.hpp"
#include "boot_shell/wifi_link_listener.hpp"

namespace boot_shell_test {

/// Failures the fake returns for each Wi-Fi call.
// uses-cert: stamp GOLD 0D7A-0187-FA53-DFB4
struct WifiFaults {
    /// Code returned by startStation.
    boot_shell::EspCode start = boot_shell::kEspOk;

    /// Code returned by setTxPowerQuarterDbm.
    boot_shell::EspCode power = boot_shell::kEspOk;

    /// Code returned by configure.
    boot_shell::EspCode configure = boot_shell::kEspOk;

    /// Code returned by join.
    boot_shell::EspCode join = boot_shell::kEspOk;

    /// Code returned by joinAfter.
    boot_shell::EspCode joinAfter = boot_shell::kEspOk;
};

/// Everything the tests set and read on the fake Wi-Fi seam.
// uses-cert: stamp GOLD 53E3-C1D8-DD14-8267
struct WifiState {
    /// Failures of the calls.
    WifiFaults faults;

    /// One entry per call, in order, such as "join" or "joinAfter:1000".
    std::vector<std::string> calls;

    /// Address the station reports; empty when it has none.
    std::string ip;

    /// Network name given to the last configure.
    std::string configuredSsid;

    /// Passphrase given to the last configure.
    std::string configuredPassword;

    /// Transmit power given to the last setTxPowerQuarterDbm.
    std::int8_t txQuarterDbm = 0;

    /// Listener the station reports its link events to, when subscribed.
    boot_shell::IWifiLinkListener* listener = nullptr;
};

/// Wi-Fi station seam backed by a WifiState.
// uses-cert: stamp GOLD F992-698B-2E65-BCF8
class FakeEspWifiApi final : public boot_shell::IEspWifiApi {
public:
    /// Everything the tests set and read on this fake.
    WifiState state;

    /// Starts the network interface; the fault, when set, is returned.
    [[nodiscard]] boot_shell::EspResult<void> startStation() override;

    /// Sets the transmit power and records it.
    [[nodiscard]] boot_shell::EspResult<void> setTxPowerQuarterDbm(
        std::int8_t quarterDbm) override;

    /// Stores the network settings and records them.
    [[nodiscard]] boot_shell::EspResult<void> configure(
        std::string_view ssid, std::string_view password) override;

    /// Records a join that starts now.
    [[nodiscard]] boot_shell::EspResult<void> join() override;

    /// Records a join that starts after the delay.
    [[nodiscard]] boot_shell::EspResult<void> joinAfter(
        std::uint32_t delayMs) override;

    /// Keeps the listener that receives the link events.
    void subscribe(boot_shell::IWifiLinkListener& listener) override;

    /// Address the station reports.
    [[nodiscard]] std::string ipAddress() const override;

    /// Test event: the station got the address and reports it.
    void raiseLinkUp(std::string address);

    /// Test event: the station lost the network.
    void raiseLinkDown();
};

}  // namespace boot_shell_test
