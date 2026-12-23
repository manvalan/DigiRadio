// uses-cert: stamp-file GOLD 8F40-4AA5-8E36-CC7F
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

// uses-cert: stamp GOLD EEFD-3102-F240-705A
WifiStation::WifiStation(IEspWifiApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD CD84-7CDC-4690-17B5
std::expected<void, boot::BootError> WifiStation::connect(
    const boot::WifiCredentials& credentials)
{
    pending_.reset();
    const auto started = ensureStarted();
    if (!started) {
        return started;
    }
    if (!turn_.tryTake()) {
        pending_ = credentials;
        return {};
    }
    const auto joined = joinWith(credentials);
    turn_.release();
    return joined;
}

// uses-cert: stamp GOLD CFD6-7414-DAA7-11A8
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 270D-0B25-3253-BF39
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD E989-B8DC-0B27-0C4F
void WifiStation::tick(core::Instant<core::ms> now)
{
    if (pending_) {
        joinPendingIfFree();
        return;
    }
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
// uses-cert: stamp GOLD 4FCA-825F-BFA6-E1DF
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

// uses-cert: stamp GOLD 4269-CA0C-8675-C487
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

// uses-cert: stamp GOLD 7F90-E498-879A-856A
std::expected<void, boot::BootError> WifiStation::joinWith(
    const boot::WifiCredentials& credentials)
{
    return api_
        .configure(credentials.ssid(), credentials.password().reveal())
        .and_then([this] { return api_.join(); })
        .transform_error(connectFailed)
        .transform([this] { phase_ = Phase::JustJoined; });
}

/// The join stays due until the driver takes it. A put off or refused join
/// is no failed attempt: the backoff does not move.
// uses-cert: stamp GOLD DBC5-3AF7-8CE4-7660
void WifiStation::joinPendingIfFree()
{
    if (!turn_.tryTake()) {
        return;
    }
    if (joinWith(*pending_)) {
        pending_.reset();
    }
    turn_.release();
}

/// The first wait of a lost link counts from the sample that saw it lost.
// uses-cert: stamp GOLD 3B05-AA14-B7C4-3FA3
void WifiStation::armRetry(core::Instant<core::ms> now)
{
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
    phase_ = Phase::Waiting;
}

/// A refused join is not an error here: the next wait comes, then the next
/// join, and the confirm policy never confirms an image without a link.
/// A radio held by another leaves the retry due, for the next tick. The turn
/// covers the call only and is given back as soon as esp_wifi_connect
/// returns, not when the link is up: holding it until then would leave the
/// setup page without a scan for many seconds, and with wrong credentials
/// for ever.
// uses-cert: stamp GOLD 7E6C-B62B-46B7-44F5
void WifiStation::retryIfDue(core::Instant<core::ms> now)
{
    if (!isDue(now) || !turn_.tryTake()) {
        return;
    }
    static_cast<void>(api_.join());
    turn_.release();
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
}

// uses-cert: stamp GOLD 26EE-93C6-1F78-FC34
bool WifiStation::isDue(core::Instant<core::ms> now) const noexcept
{
    return now >= nextJoin_;
}

}  // namespace boot_shell
