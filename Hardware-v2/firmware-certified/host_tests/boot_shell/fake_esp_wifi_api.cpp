// uses-cert: stamp-file GOLD DF57-D2D9-0969-2ECE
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

// uses-cert: stamp GOLD 5700-AE82-3285-9A5B
boot_shell::EspResult<void> FakeEspWifiApi::startStation()
{
    state.calls.emplace_back("start");
    return boot_shell::statusOf(state.faults.start);
}

// uses-cert: stamp GOLD FD9A-8466-C1E0-F8FB
boot_shell::EspResult<void> FakeEspWifiApi::setTxPowerQuarterDbm(
    std::int8_t quarterDbm)
{
    state.calls.push_back("power:" + std::to_string(quarterDbm));
    state.txQuarterDbm = quarterDbm;
    return boot_shell::statusOf(state.faults.power);
}

// uses-cert: stamp GOLD F734-9E43-A57E-3847
boot_shell::EspResult<void> FakeEspWifiApi::configure(std::string_view ssid,
                                                      std::string_view password)
{
    state.calls.push_back("configure:" + std::string(ssid));
    state.configuredSsid = std::string(ssid);
    state.configuredPassword = std::string(password);
    return boot_shell::statusOf(state.faults.configure);
}

// uses-cert: stamp GOLD 7E4F-1F93-EF76-15D4
boot_shell::EspResult<void> FakeEspWifiApi::join()
{
    state.calls.emplace_back("join");
    return boot_shell::statusOf(state.faults.join);
}

// uses-cert: stamp GOLD D166-32B5-EAC8-CE83
boot_shell::EspResult<void> FakeEspWifiApi::joinAfter(std::uint32_t delayMs)
{
    state.calls.push_back("joinAfter:" + std::to_string(delayMs));
    return boot_shell::statusOf(state.faults.joinAfter);
}

// uses-cert: stamp GOLD 7388-3F4A-3554-C953
void FakeEspWifiApi::subscribe(boot_shell::IWifiLinkListener& listener)
{
    state.calls.emplace_back("subscribe");
    state.listener = &listener;
}

// uses-cert: stamp GOLD 535E-5BCD-3D90-A8AA
std::string FakeEspWifiApi::ipAddress() const
{
    return state.ip;
}

// uses-cert: stamp GOLD 3B2D-FC91-375B-B883
void FakeEspWifiApi::raiseLinkUp(std::string address)
{
    state.ip = std::move(address);
    if (state.listener != nullptr) {
        state.listener->onLinkUp();
    }
}

// uses-cert: stamp GOLD BA92-3EBC-5554-A6A2
void FakeEspWifiApi::raiseLinkDown()
{
    state.ip.clear();
    if (state.listener != nullptr) {
        state.listener->onLinkDown();
    }
}

}  // namespace boot_shell_test
