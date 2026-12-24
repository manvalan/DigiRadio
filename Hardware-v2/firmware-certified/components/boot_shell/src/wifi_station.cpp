// uses-cert: stamp-file GOLD C351-3C75-B4A2-84FA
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

/// No join in flight and no retry to wait for: a join put off is made at
/// once.
template <class StationPhase>
// uses-cert: stamp GOLD 45DE-7CA2-EA8B-08B6
bool isIdle(StationPhase phase) noexcept
{
    return phase == StationPhase::NotJoined
           || phase == StationPhase::Online;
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

// uses-cert: stamp GOLD 7C81-1E0F-A991-8285
WifiStation::WifiStation(IEspWifiApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD 463B-BF7B-FFAC-C769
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

// uses-cert: stamp GOLD B987-4B6C-F9F4-B4AB
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD CCB6-B23B-E44A-DE42
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD D9FF-A196-4894-89D6
const boot::JoinedNetworkRecord& WifiStation::joined() const noexcept
{
    return joins_.accepted;
}

// uses-cert: stamp GOLD 4FDC-626E-0870-85F5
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
// uses-cert: stamp GOLD 2CB4-941B-967F-53CD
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

// uses-cert: stamp GOLD 59D6-E607-3B5E-D812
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
// uses-cert: stamp GOLD 45F5-765E-6EB3-A5B5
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
// uses-cert: stamp GOLD 5079-09CE-16F0-C1F3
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
// uses-cert: stamp GOLD DE4E-E036-2A5A-B8F2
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
// uses-cert: stamp GOLD 5B87-6F8E-CE2B-A8BC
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
