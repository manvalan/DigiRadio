// uses-cert: stamp-file GOLD 021B-DEAE-73D1-072D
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

// uses-cert: stamp GOLD F14E-E0F4-7E7F-82D5
boot_shell::EspResult<void> FakeEspWifiApi::startStation()
{
    state.calls.emplace_back("start");
    return boot_shell::statusOf(state.faults.start);
}

// uses-cert: stamp GOLD 8387-03B6-E9D6-19F0
boot_shell::EspResult<void> FakeEspWifiApi::setTxPowerQuarterDbm(
    std::int8_t quarterDbm)
{
    state.calls.push_back("power:" + std::to_string(quarterDbm));
    state.txQuarterDbm = quarterDbm;
    return boot_shell::statusOf(state.faults.power);
}

// uses-cert: stamp GOLD 4DF6-188D-10FB-5C26
boot_shell::EspResult<void> FakeEspWifiApi::configure(std::string_view ssid,
                                                      std::string_view password)
{
    state.calls.push_back("configure:" + std::string(ssid));
    state.configuredSsid = std::string(ssid);
    state.configuredPassword = std::string(password);
    return boot_shell::statusOf(state.faults.configure);
}

// uses-cert: stamp GOLD 3275-53D9-A9C2-ACF3
boot_shell::EspResult<void> FakeEspWifiApi::join()
{
    state.calls.emplace_back("join");
    return boot_shell::statusOf(state.faults.join);
}

// uses-cert: stamp GOLD B6DB-C7A9-2CAB-72BD
std::string FakeEspWifiApi::ipAddress() const
{
    return state.ip;
}

// uses-cert: stamp GOLD 60AC-2A46-EB3B-2EA0
void FakeEspWifiApi::setAddress(std::string address)
{
    state.ip = std::move(address);
}

// uses-cert: stamp GOLD 8D24-698F-FD24-5385
void FakeEspWifiApi::clearAddress()
{
    state.ip.clear();
}

}  // namespace boot_shell_test
