// uses-cert: stamp-file GOLD 0EB5-F1DA-7CA0-7A7D
/// @file
/// Implementation of the fake Wi-Fi station seam of the boot-shell tests.
#include "fake_esp_wifi_api.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell_test {

// uses-cert: stamp GOLD B9CF-C3F1-D959-A6CA
boot_shell::EspResult<void> FakeEspWifiApi::startStation()
{
    state.calls.emplace_back("start");
    return boot_shell::statusOf(state.faults.start);
}

// uses-cert: stamp GOLD DF25-7D35-089E-8787
boot_shell::EspResult<void> FakeEspWifiApi::setTxPowerQuarterDbm(
    std::int8_t quarterDbm)
{
    state.calls.push_back("power:" + std::to_string(quarterDbm));
    state.txQuarterDbm = quarterDbm;
    return boot_shell::statusOf(state.faults.power);
}

// uses-cert: stamp GOLD 93E1-F8FF-E2FD-E131
boot_shell::EspResult<void> FakeEspWifiApi::configure(std::string_view ssid,
                                                      std::string_view password)
{
    state.calls.push_back("configure:" + std::string(ssid));
    state.configuredSsid = std::string(ssid);
    state.configuredPassword = std::string(password);
    return boot_shell::statusOf(state.faults.configure);
}

// uses-cert: stamp GOLD 1F10-4C7B-AC91-E834
boot_shell::EspResult<void> FakeEspWifiApi::join()
{
    state.calls.emplace_back("join");
    return boot_shell::statusOf(state.faults.join);
}

// uses-cert: stamp GOLD 43A9-70B9-A759-5063
std::string FakeEspWifiApi::ipAddress() const
{
    return state.ip;
}

// uses-cert: stamp GOLD 3CF4-A262-A683-51BC
void FakeEspWifiApi::setAddress(std::string address)
{
    state.ip = std::move(address);
}

// uses-cert: stamp GOLD A2B1-613A-727E-3782
void FakeEspWifiApi::clearAddress()
{
    state.ip.clear();
}

}  // namespace boot_shell_test
