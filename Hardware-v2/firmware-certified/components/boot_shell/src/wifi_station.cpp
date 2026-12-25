// uses-cert: stamp-file GOLD AA66-9F35-8B47-1D63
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

/// No join in flight and no retry to wait for: a join put off is made at
/// once.
template <class StationPhase>
// uses-cert: stamp GOLD F798-4737-8AB1-8459
bool isIdle(StationPhase phase) noexcept
{
    return phase == StationPhase::NotJoined
           || phase == StationPhase::Online;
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

// uses-cert: stamp GOLD B0A7-F059-A843-0BAA
WifiStation::WifiStation(IEspWifiApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD ACEF-0A4E-3F7C-9F15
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

// uses-cert: stamp GOLD 63D5-947C-6889-5C33
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 1785-ADCF-D9BB-3108
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD CD42-1133-E946-2AF6
const boot::JoinedNetworkRecord& WifiStation::joined() const noexcept
{
    return joins_.accepted;
}

// uses-cert: stamp GOLD 733D-48B6-1C7B-6A00
void WifiStation::tick(core::Instant<core::ms> now)
{
    if (!isConnected()) {
        joins_.accepted.sawLinkDown();
    }
    if (joins_.pending && isIdle(phase_)) {
        joinPendingIfFree(now);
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
// uses-cert: stamp GOLD AC96-7D13-8518-48F4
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

// uses-cert: stamp GOLD D5AA-62E4-BD09-1134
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
// uses-cert: stamp GOLD F3A6-3C58-3611-02D0
std::expected<void, boot::BootError> WifiStation::joinWith(
    const boot::WifiCredentials& credentials)
{
    const auto link =
        isConnected() ? boot::LinkAtJoin::Up : boot::LinkAtJoin::Down;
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
    joins_.accepted.keep(credentials, link);
    return {};
}

/// The join stays due until the driver takes it. A put off join is no
/// failed attempt, and neither is a refused one, unless the link is already
/// lost: then the join goes on waiting with the retries.
// uses-cert: stamp GOLD EFF9-46DF-01A0-4253
void WifiStation::joinPendingIfFree(core::Instant<core::ms> now)
{
    if (!turn_.tryTake()) {
        return;
    }
    if (joinWith(*joins_.pending)) {
        joins_.pending.reset();
    } else if (phase_ == Phase::Online && !isConnected()) {
        armRetry(now);
    }
    turn_.release();
}

/// The first wait of a lost link counts from the sample that saw it lost.
// uses-cert: stamp GOLD 7D36-FF24-C616-51BB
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
/// for ever. A join put off takes the place of the retry, so that the driver
/// is never given settings more often than the backoff allows.
// uses-cert: stamp GOLD 8420-76BB-0B07-47FF
void WifiStation::retryIfDue(core::Instant<core::ms> now)
{
    if (!isDue(now, nextJoin_) || !turn_.tryTake()) {
        return;
    }
    if (!joins_.pending) {
        static_cast<void>(api_.join());
    } else if (joinWith(*joins_.pending)) {
        joins_.pending.reset();
    }
    turn_.release();
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
}

}  // namespace boot_shell
