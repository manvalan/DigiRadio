// uses-cert: stamp-file GOLD FEBF-309F-85AD-EAD3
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
// uses-cert: stamp GOLD 2013-6CC1-8FEC-8719
boot::BootError connectFailed(EspCode code) noexcept
{
    static_cast<void>(code);
    return boot::BootError::ConnectFailed;
}

/// True once the instant the retry waits for has come.
// uses-cert: stamp GOLD 563D-8A28-375E-40A9
bool isDue(core::Instant<core::ms> now,
           core::Instant<core::ms> due) noexcept
{
    return now >= due;
}

/// Only a join just asked, or still within its grace, is in flight: the
/// driver refuses new settings then, and the record holds that join. A
/// template because the phase is a private type of the station.
template <class StationPhase>
// uses-cert: stamp GOLD 858D-5C7E-E6AE-6A72
bool isInFlight(StationPhase phase) noexcept
{
    return phase == StationPhase::JustJoined || phase == StationPhase::Grace;
}

/// True when the record holds exactly this network and password.
// uses-cert: stamp GOLD 274F-03FE-265D-943A
bool isRecorded(const boot::JoinedNetworkRecord& record,
                const boot::WifiCredentials& credentials) noexcept
{
    const auto& held = record.credentials();
    return held && boot::sameNetwork(*held, credentials);
}

}  // namespace

// uses-cert: stamp GOLD DA1A-A4DD-5602-3398
WifiStation::WifiStation(IEspWifiApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD FA60-12AD-5FA0-AC12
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

// uses-cert: stamp GOLD EEE0-800B-FDA4-5213
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 4C65-6A09-70D2-2DDB
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD 2979-E483-8E10-0CC8
const boot::JoinedNetworkRecord& WifiStation::joined() const noexcept
{
    return joins_.accepted;
}

// uses-cert: stamp GOLD 0A73-EE04-8A64-14B2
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
// uses-cert: stamp GOLD 9457-386B-23D6-320D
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

// uses-cert: stamp GOLD 1489-26B7-E2B1-F61A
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
// uses-cert: stamp GOLD 4ED0-E175-9D9A-681A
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
// uses-cert: stamp GOLD D8D5-26A2-0E8C-B08C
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
// uses-cert: stamp GOLD CA80-F12C-85E3-C882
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
// uses-cert: stamp GOLD 6363-FD76-A7DD-413A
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
