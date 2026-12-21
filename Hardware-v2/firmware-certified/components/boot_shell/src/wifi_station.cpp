// uses-cert: stamp-file GOLD DCDD-ECDA-6F5F-F421
/// @file
/// Wi-Fi station: start once, configure, subscribe, join; retries by backoff.

#include "boot_shell/wifi_station.hpp"

#include <cstdint>
#include <expected>
#include <string>

#include "boot/boot_error.hpp"
#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

namespace {

/// Error every failed station command turns into on connect.
// uses-cert: stamp GOLD E5D3-C5EA-9D07-84B3
boot::BootError connectFailed(EspCode code) noexcept
{
    static_cast<void>(code);
    return boot::BootError::ConnectFailed;
}

}  // namespace

// uses-cert: stamp GOLD E8E6-75F5-C9FE-45C8
WifiStation::WifiStation(IEspWifiApi& api) noexcept : api_(api) {}

// uses-cert: stamp GOLD 947C-1975-80E7-6AF2
std::expected<void, boot::BootError> WifiStation::connect(
    const boot::WifiCredentials& credentials)
{
    return ensureStarted()
        .and_then([&] { return applyCredentials(credentials); })
        .and_then([this] { return joinNetwork(); });
}

// uses-cert: stamp GOLD 8837-E744-2F70-E299
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD EB81-4669-FFCB-F930
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD 604C-970D-B1C6-1A5C
void WifiStation::onLinkUp()
{
    policy_.recordSuccess();
}

// uses-cert: stamp GOLD 557B-A0A6-B96A-1F9E
void WifiStation::onLinkDown()
{
    // A failed schedule is not retried here: the station stays down, the
    // health snapshot reports no Wi-Fi, and the confirm policy never
    // confirms an image without a link.
    static_cast<void>(api_.joinAfter(policy_.nextDelayMs()));
    policy_.recordFailure();
}

// uses-cert: stamp GOLD A7AE-5552-929A-846E
std::expected<void, boot::BootError> WifiStation::ensureStarted()
{
    if (started_) {
        return {};
    }
    return api_.startStation()
        .transform_error(connectFailed)
        .and_then([this] {
            return api_.setTxPowerQuarterDbm(boot::kWifiTxPowerQuarterDbm)
                .transform_error(connectFailed);
        })
        .transform([this] { started_ = true; });
}

// uses-cert: stamp GOLD 76AB-A74D-FAC4-9498
std::expected<void, boot::BootError> WifiStation::applyCredentials(
    const boot::WifiCredentials& credentials)
{
    return api_
        .configure(credentials.ssid(), credentials.password().reveal())
        .transform_error(connectFailed);
}

// uses-cert: stamp GOLD 32A8-6938-8A6C-FD7F
std::expected<void, boot::BootError> WifiStation::joinNetwork()
{
    api_.subscribe(*this);
    return api_.join().transform_error(connectFailed);
}

}  // namespace boot_shell
