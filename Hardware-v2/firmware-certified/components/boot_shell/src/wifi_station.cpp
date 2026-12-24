// uses-cert: stamp-file GOLD B16A-467A-402B-CA20
/// @file
/// Wi-Fi station: start once, configure, join; the link is sampled by tick.

#include "boot_shell/wifi_station.hpp"

#include <cstdint>
#include <expected>
#include <string>

#include "boot/boot_error.hpp"
#include "boot/safe_copy_credentials.hpp"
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

/// Only a join just asked, or still within its grace, is in flight: the
/// driver refuses new settings then, and the record holds that join. A
/// template because the phase is a private type of the station.
template <class StationPhase>
// uses-cert: stamp GOLD 77F3-23FC-CC16-B173
bool isInFlight(StationPhase phase) noexcept
{
    return phase == StationPhase::JustJoined || phase == StationPhase::Grace;
}

/// True when the record holds exactly this network and password.
// uses-cert: stamp GOLD A663-9BD4-7E28-D4B3
bool isRecorded(const boot::JoinedNetworkRecord& record,
                const boot::WifiCredentials& credentials) noexcept
{
    const auto& held = record.credentials();
    return held && boot::sameNetwork(*held, credentials);
}

}  // namespace

// uses-cert: stamp GOLD 2C0A-5316-DC8A-D661
WifiStation::WifiStation(IEspWifiApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD 7939-A4DA-295B-768C
std::expected<void, boot::BootError> WifiStation::connect(
    const boot::WifiCredentials& credentials)
{
    joins_.pending.reset();
    const auto started = ensureStarted();
    if (!started) {
        return started;
    }
    if (isInFlight(phase_)) {
        if (!isRecorded(joins_.accepted, credentials)) {
            joins_.pending = credentials;
        }
        return {};
    }
    if (!turn_.tryTake()) {
        joins_.pending = credentials;
        return {};
    }
    const auto joined = joinWith(credentials);
    turn_.release();
    return joined;
}

// uses-cert: stamp GOLD 8A9B-4282-6FD0-83B4
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 68C6-16B1-D805-C057
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD 000C-71A5-2E16-6B51
const boot::JoinedNetworkRecord& WifiStation::joined() const noexcept
{
    return joins_.accepted;
}

// uses-cert: stamp GOLD 283C-6A23-15A8-7A9D
void WifiStation::tick(core::Instant<core::ms> now)
{
    if (joins_.pending && !isInFlight(phase_)) {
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
// uses-cert: stamp GOLD E656-F255-ABC6-B719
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

// uses-cert: stamp GOLD B661-92B7-B189-05DD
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

/// The record follows the settings of the driver: refused settings leave it
/// as it was, settings taken with a refused join empty it.
// uses-cert: stamp GOLD A2D9-B6AA-6A50-3019
std::expected<void, boot::BootError> WifiStation::joinWith(
    const boot::WifiCredentials& credentials)
{
    const auto configured = api_.configure(credentials.ssid(),
                                           credentials.password().reveal());
    if (!configured) {
        return std::unexpected(connectFailed(configured.error()));
    }
    const auto joined = api_.join();
    if (!joined) {
        joins_.accepted.forget();
        return std::unexpected(connectFailed(joined.error()));
    }
    phase_ = Phase::JustJoined;
    joins_.accepted.keep(credentials);
    return {};
}

/// The join stays due until the driver takes it. A put off or refused join
/// is no failed attempt: the backoff does not move.
// uses-cert: stamp GOLD 25BA-8ADB-A5B3-F093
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
// uses-cert: stamp GOLD B1BC-E240-8E14-E1A8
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
// uses-cert: stamp GOLD D9B9-3D49-C00E-93F1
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
