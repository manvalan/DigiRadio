// uses-cert: stamp-file GOLD E4DE-C6D7-7BFC-847B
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

// uses-cert: stamp GOLD 1128-972F-643C-2407
boot_shell::EspResult<void> FakeEspWifiApi::startStation()
{
    state.calls.emplace_back("start");
    return boot_shell::statusOf(state.faults.start);
}

// uses-cert: stamp GOLD E738-A523-4E4C-D430
boot_shell::EspResult<void> FakeEspWifiApi::setTxPowerQuarterDbm(
    std::int8_t quarterDbm)
{
    state.calls.push_back("power:" + std::to_string(quarterDbm));
    state.txQuarterDbm = quarterDbm;
    return boot_shell::statusOf(state.faults.power);
}

// uses-cert: stamp GOLD 9930-914D-9BF1-A382
boot_shell::EspResult<void> FakeEspWifiApi::configure(std::string_view ssid,
                                                      std::string_view password)
{
    state.calls.push_back("configure:" + std::string(ssid));
    state.configuredSsid = std::string(ssid);
    state.configuredPassword = std::string(password);
    return boot_shell::statusOf(state.faults.configure);
}

// uses-cert: stamp GOLD E4C8-583B-96F4-8C97
boot_shell::EspResult<void> FakeEspWifiApi::join()
{
    state.calls.emplace_back("join");
    state.failure = boot::JoinFailureCause::None;
    return boot_shell::statusOf(state.faults.join);
}

// uses-cert: stamp GOLD 4AAA-8D0A-7355-A53C
std::string FakeEspWifiApi::ipAddress() const
{
    ++addressAsks;
    return state.ip;
}

// uses-cert: stamp GOLD E525-F897-10E6-465B
void FakeEspWifiApi::setAddress(std::string address)
{
    state.ip = std::move(address);
}

// uses-cert: stamp GOLD 4729-4ABB-12AD-D8D8
void FakeEspWifiApi::clearAddress()
{
    state.ip.clear();
}

// uses-cert: stamp GOLD 8022-FEB2-B65D-D96A
boot::JoinFailureCause FakeEspWifiApi::joinFailure() const
{
    return state.failure;
}

}  // namespace boot_shell_test
