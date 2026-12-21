// uses-cert: stamp-file GOLD 80C8-9E40-3C8D-8108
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

// uses-cert: stamp GOLD 0EB2-A165-F707-0975
WifiStation::WifiStation(IEspWifiApi& api) noexcept : api_(api) {}

// uses-cert: stamp GOLD B8A7-B96F-6409-3C6D
std::expected<void, boot::BootError> WifiStation::connect(
    const boot::WifiCredentials& credentials)
{
    return ensureStarted()
        .and_then([&] { return applyCredentials(credentials); })
        .and_then([this] { return joinNetwork(); });
}

// uses-cert: stamp GOLD 209B-498C-776E-F2F6
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 57BE-A413-7B78-B43A
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD 4747-1E01-FAC6-9649
void WifiStation::tick(std::uint32_t nowMs)
{
    if (phase_ == Phase::NotJoined) {
        return;
    }
    if (isConnected()) {
        policy_.recordSuccess();
        phase_ = Phase::Online;
        return;
    }
    advance(nowMs);
}

/// A link that is not up moves the station along: the first sample starts
/// the grace, the end of the grace or a lost link arms the first retry, an
/// armed retry joins again once it is due.
// uses-cert: stamp GOLD 75E7-B8D7-E50F-4A82
void WifiStation::advance(std::uint32_t nowMs)
{
    switch (phase_) {
    case Phase::JustJoined:
        nextJoinMs_ = nowMs + boot::kWifiFirstJoinGraceMs;
        phase_ = Phase::Grace;
        break;
    case Phase::Grace:
        if (isDue(nowMs)) {
            armRetry(nowMs);
        }
        break;
    case Phase::Online:
        armRetry(nowMs);
        break;
    case Phase::Waiting:
        retryIfDue(nowMs);
        break;
    case Phase::NotJoined:
        break;
    }
}

// uses-cert: stamp GOLD FCAC-396A-5C4F-CC78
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

// uses-cert: stamp GOLD AADD-50E5-BB15-1A43
std::expected<void, boot::BootError> WifiStation::applyCredentials(
    const boot::WifiCredentials& credentials)
{
    return api_
        .configure(credentials.ssid(), credentials.password().reveal())
        .transform_error(connectFailed);
}

// uses-cert: stamp GOLD 8C42-64D8-7EAC-1491
std::expected<void, boot::BootError> WifiStation::joinNetwork()
{
    return api_.join().transform_error(connectFailed).transform([this] {
        phase_ = Phase::JustJoined;
    });
}

/// The first wait of a lost link counts from the sample that saw it lost.
// uses-cert: stamp GOLD E5EA-5F90-CAB5-66A8
void WifiStation::armRetry(std::uint32_t nowMs)
{
    nextJoinMs_ = nowMs + policy_.nextDelayMs();
    policy_.recordFailure();
    phase_ = Phase::Waiting;
}

/// A refused join is not an error here: the next wait comes, then the next
/// join, and the confirm policy never confirms an image without a link.
// uses-cert: stamp GOLD E605-4EBC-8283-470B
void WifiStation::retryIfDue(std::uint32_t nowMs)
{
    if (!isDue(nowMs)) {
        return;
    }
    static_cast<void>(api_.join());
    nextJoinMs_ = nowMs + policy_.nextDelayMs();
    policy_.recordFailure();
}

/// The difference is read as signed so that the uptime wrap does not stall
/// the wait.
// uses-cert: stamp GOLD B560-8FFC-13C4-964E
bool WifiStation::isDue(std::uint32_t nowMs) const noexcept
{
    return static_cast<std::int32_t>(nowMs - nextJoinMs_) >= 0;
}

}  // namespace boot_shell
