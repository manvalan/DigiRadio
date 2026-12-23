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

// uses-cert: stamp GOLD 8DDA-BE96-F9FF-0366
WifiStation::WifiStation(IEspWifiApi& api) noexcept : api_(api) {}

// uses-cert: stamp GOLD 1513-BFA8-5C54-E942
std::expected<void, boot::BootError> WifiStation::connect(
    const boot::WifiCredentials& credentials)
{
    return ensureStarted()
        .and_then([&] { return applyCredentials(credentials); })
        .and_then([this] { return joinNetwork(); });
}

// uses-cert: stamp GOLD 4323-5160-B23C-04DA
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD C1C6-6E6E-C3FB-38C8
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD 2A09-891E-52E3-FA32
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
// uses-cert: stamp GOLD 68E4-6EBB-488A-6A95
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

// uses-cert: stamp GOLD 41CB-4967-2316-0981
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

// uses-cert: stamp GOLD 6547-15C9-BA29-6D4A
std::expected<void, boot::BootError> WifiStation::applyCredentials(
    const boot::WifiCredentials& credentials)
{
    return api_
        .configure(credentials.ssid(), credentials.password().reveal())
        .transform_error(connectFailed);
}

// uses-cert: stamp GOLD 6274-2336-FCF2-38D7
std::expected<void, boot::BootError> WifiStation::joinNetwork()
{
    return api_.join().transform_error(connectFailed).transform([this] {
        phase_ = Phase::JustJoined;
    });
}

/// The first wait of a lost link counts from the sample that saw it lost.
// uses-cert: stamp GOLD 0C3C-5A4F-C5F4-CD94
void WifiStation::armRetry(core::Instant<core::ms> now)
{
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
    phase_ = Phase::Waiting;
}

/// A refused join is not an error here: the next wait comes, then the next
/// join, and the confirm policy never confirms an image without a link.
// uses-cert: stamp GOLD A380-2E15-477D-5007
void WifiStation::retryIfDue(core::Instant<core::ms> now)
{
    if (!isDue(now)) {
        return;
    }
    static_cast<void>(api_.join());
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
}

// uses-cert: stamp GOLD 1184-886F-7F12-477C
bool WifiStation::isDue(core::Instant<core::ms> now) const noexcept
{
    return now >= nextJoin_;
}

}  // namespace boot_shell
