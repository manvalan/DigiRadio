// uses-cert: stamp-file GOLD 811A-B181-056F-5AAD
/// @file
/// Wi-Fi station: start once, configure, join; the link is sampled by tick.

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

// uses-cert: stamp GOLD D40B-AB55-6444-1FAC
WifiStation::WifiStation(IEspWifiApi& api) noexcept : api_(api) {}

// uses-cert: stamp GOLD F336-C4F1-F7C4-CB50
std::expected<void, boot::BootError> WifiStation::connect(
    const boot::WifiCredentials& credentials)
{
    return ensureStarted()
        .and_then([&] { return applyCredentials(credentials); })
        .and_then([this] { return joinNetwork(); });
}

// uses-cert: stamp GOLD 6985-64F2-265D-517B
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 8194-7E1D-23FA-C06F
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD 681E-5E49-6EE9-37F0
void WifiStation::tick(std::uint32_t nowMs)
{
    if (!joined_) {
        return;
    }
    if (isConnected()) {
        policy_.recordSuccess();
        retryArmed_ = false;
        return;
    }
    if (retryArmed_) {
        retryIfDue(nowMs);
    } else {
        armRetry(nowMs);
    }
}

// uses-cert: stamp GOLD C0B9-B874-59A6-5114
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

// uses-cert: stamp GOLD 609E-8803-5D57-CA48
std::expected<void, boot::BootError> WifiStation::applyCredentials(
    const boot::WifiCredentials& credentials)
{
    return api_
        .configure(credentials.ssid(), credentials.password().reveal())
        .transform_error(connectFailed);
}

// uses-cert: stamp GOLD 01D8-E51D-5EC5-90DB
std::expected<void, boot::BootError> WifiStation::joinNetwork()
{
    return api_.join().transform_error(connectFailed).transform([this] {
        joined_ = true;
        retryArmed_ = false;
    });
}

/// The first wait of a lost link counts from the sample that saw it lost.
// uses-cert: stamp GOLD 71BB-322B-F023-5CCC
void WifiStation::armRetry(std::uint32_t nowMs)
{
    nextJoinMs_ = nowMs + policy_.nextDelayMs();
    policy_.recordFailure();
    retryArmed_ = true;
}

/// A refused join is not an error here: the next wait comes, then the next
/// join, and the confirm policy never confirms an image without a link. The
/// difference is read as signed so that the uptime wrap does not stall it.
// uses-cert: stamp GOLD 7603-D35B-8DD0-B08B
void WifiStation::retryIfDue(std::uint32_t nowMs)
{
    if (static_cast<std::int32_t>(nowMs - nextJoinMs_) < 0) {
        return;
    }
    static_cast<void>(api_.join());
    nextJoinMs_ = nowMs + policy_.nextDelayMs();
    policy_.recordFailure();
}

}  // namespace boot_shell
