// uses-cert: stamp-file GOLD CD13-04DC-1118-B95B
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

// uses-cert: stamp GOLD 7030-B2EF-0EF9-973A
WifiStation::WifiStation(IEspWifiApi& api) noexcept : api_(api) {}

// uses-cert: stamp GOLD 8148-2132-AB70-DFCF
std::expected<void, boot::BootError> WifiStation::connect(
    const boot::WifiCredentials& credentials)
{
    return ensureStarted()
        .and_then([&] { return applyCredentials(credentials); })
        .and_then([this] { return joinNetwork(); });
}

// uses-cert: stamp GOLD F58E-B290-FE8F-A159
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 484E-54DE-9D1F-E7CC
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD 7352-37A5-01F5-4CB5
void WifiStation::tick(core::Instant<core::ms> now)
{
    if (phase_ == Phase::NotJoined) {
        return;
    }
    if (isConnected()) {
        policy_.recordSuccess();
        phase_ = Phase::Online;
        return;
    }
    advance(now);
}

/// A link that is not up moves the station along: the first sample starts
/// the grace, the end of the grace or a lost link arms the first retry, an
/// armed retry joins again once it is due.
// uses-cert: stamp GOLD 4328-D34F-BF12-CB72
void WifiStation::advance(core::Instant<core::ms> now)
{
    switch (phase_) {
    case Phase::JustJoined:
        nextJoin_ = now + boot::kWifiFirstJoinGrace;
        phase_ = Phase::Grace;
        break;
    case Phase::Grace:
        if (isDue(now)) {
            armRetry(now);
        }
        break;
    case Phase::Online:
        armRetry(now);
        break;
    case Phase::Waiting:
        retryIfDue(now);
        break;
    case Phase::NotJoined:
        break;
    }
}

// uses-cert: stamp GOLD 38A2-BBB6-A9D5-460D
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

// uses-cert: stamp GOLD C965-808A-F738-43E7
std::expected<void, boot::BootError> WifiStation::applyCredentials(
    const boot::WifiCredentials& credentials)
{
    return api_
        .configure(credentials.ssid(), credentials.password().reveal())
        .transform_error(connectFailed);
}

// uses-cert: stamp GOLD 5B02-C99C-B5A9-A1F6
std::expected<void, boot::BootError> WifiStation::joinNetwork()
{
    return api_.join().transform_error(connectFailed).transform([this] {
        phase_ = Phase::JustJoined;
    });
}

/// The first wait of a lost link counts from the sample that saw it lost.
// uses-cert: stamp GOLD FA0A-356D-CF20-2360
void WifiStation::armRetry(core::Instant<core::ms> now)
{
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
    phase_ = Phase::Waiting;
}

/// A refused join is not an error here: the next wait comes, then the next
/// join, and the confirm policy never confirms an image without a link.
// uses-cert: stamp GOLD 0201-EC76-2062-1F6A
void WifiStation::retryIfDue(core::Instant<core::ms> now)
{
    if (!isDue(now)) {
        return;
    }
    static_cast<void>(api_.join());
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
}

// uses-cert: stamp GOLD A813-E8C7-2AAF-EB47
bool WifiStation::isDue(core::Instant<core::ms> now) const noexcept
{
    return now >= nextJoin_;
}

}  // namespace boot_shell
