// uses-cert: stamp-file GOLD B939-22A5-59E6-6211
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

// uses-cert: stamp GOLD 180E-A96E-470B-F70A
boot_shell::EspResult<void> FakeEspWifiApi::startStation()
{
    state.calls.emplace_back("start");
    return boot_shell::statusOf(state.faults.start);
}

// uses-cert: stamp GOLD 72A3-1A04-FB70-C4B8
boot_shell::EspResult<void> FakeEspWifiApi::setTxPowerQuarterDbm(
    std::int8_t quarterDbm)
{
    state.calls.push_back("power:" + std::to_string(quarterDbm));
    state.txQuarterDbm = quarterDbm;
    return boot_shell::statusOf(state.faults.power);
}

// uses-cert: stamp GOLD 05ED-568D-10AF-7875
boot_shell::EspResult<void> FakeEspWifiApi::configure(std::string_view ssid,
                                                      std::string_view password)
{
    state.calls.push_back("configure:" + std::string(ssid));
    state.configuredSsid = std::string(ssid);
    state.configuredPassword = std::string(password);
    return boot_shell::statusOf(state.faults.configure);
}

// uses-cert: stamp GOLD C122-C87B-C40B-762F
boot_shell::EspResult<void> FakeEspWifiApi::join()
{
    state.calls.emplace_back("join");
    state.failure = boot::JoinFailureCause::None;
    return boot_shell::statusOf(state.faults.join);
}

// uses-cert: stamp GOLD 3242-F7B0-CA20-3753
std::string FakeEspWifiApi::ipAddress() const
{
    return state.ip;
}

// uses-cert: stamp GOLD 3186-1271-D70F-2E1A
void FakeEspWifiApi::setAddress(std::string address)
{
    state.ip = std::move(address);
}

// uses-cert: stamp GOLD 657B-5BC5-AF9A-DE2C
void FakeEspWifiApi::clearAddress()
{
    state.ip.clear();
}

// uses-cert: stamp GOLD DC3B-D9EC-1011-E18A
boot::JoinFailureCause FakeEspWifiApi::joinFailure() const
{
    return state.failure;
}

}  // namespace boot_shell_test
