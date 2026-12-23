// uses-cert: stamp-file GOLD 9F28-10E4-69DB-AE32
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

/// True once the instant the retry waits for has come.
// uses-cert: stamp GOLD 0B7D-D1E1-A9CE-2639
bool isDue(core::Instant<core::ms> now,
           core::Instant<core::ms> due) noexcept
{
    return now >= due;
}

}  // namespace

// uses-cert: stamp GOLD 60E7-9280-F55E-281E
WifiStation::WifiStation(IEspWifiApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD 28CD-5225-3DC9-59A1
std::expected<void, boot::BootError> WifiStation::connect(
    const boot::WifiCredentials& credentials)
{
    joins_.pending.reset();
    const auto started = ensureStarted();
    if (!started) {
        return started;
    }
    if (!turn_.tryTake()) {
        joins_.pending = credentials;
        return {};
    }
    const auto joined = joinWith(credentials);
    turn_.release();
    return joined;
}

// uses-cert: stamp GOLD C02C-DAB6-DB25-A190
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 3DA8-9FDF-B4F1-E1D5
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD C2A5-72A0-0E50-DAAA
void WifiStation::tick(core::Instant<core::ms> now)
{
    if (joins_.pending) {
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
// uses-cert: stamp GOLD 4369-A2AB-6E2E-3BDC
void WifiStation::advance(core::Instant<core::ms> now)
{
    switch (phase_) {
    case Phase::JustJoined:
        nextJoin_ = now + boot::kWifiFirstJoinGrace;
        phase_ = Phase::Grace;
        break;
    case Phase::Grace:
        if (isDue(now, nextJoin_)) {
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

// uses-cert: stamp GOLD 42DB-2334-D1FF-4383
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

// uses-cert: stamp GOLD FE9F-F122-88E1-8672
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
// uses-cert: stamp GOLD BF6D-9596-6F0F-716A
void WifiStation::joinPendingIfFree()
{
    if (!turn_.tryTake()) {
        return;
    }
    if (joinWith(*joins_.pending)) {
        joins_.pending.reset();
    }
    turn_.release();
}

/// The first wait of a lost link counts from the sample that saw it lost.
// uses-cert: stamp GOLD 4002-5CEE-7A42-2EC6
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
// uses-cert: stamp GOLD 347D-197B-DD6C-8B81
void WifiStation::retryIfDue(core::Instant<core::ms> now)
{
    if (!isDue(now, nextJoin_) || !turn_.tryTake()) {
        return;
    }
    static_cast<void>(api_.join());
    turn_.release();
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
}

}  // namespace boot_shell
