// uses-cert: stamp-file GOLD AF69-AB64-D9CA-FD1A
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

/// Tells the plan why the recorded join failed, when the driver said so.
template <class StationJoins>
// uses-cert: stamp GOLD 3F09-13D2-36B8-F384
void tellFailure(const StationJoins& joins, boot::JoinFailureCause cause)
{
    const auto& tried = joins.accepted.credentials();
    if (cause != boot::JoinFailureCause::None && tried) {
        joins.plan->noteFailure({*tried, cause});
    }
}

/// Asks the plan for the network of the next attempt; one other than the
/// recorded one is put down to be joined. A join already waiting wins. A
/// template because the joins are a private type of the station.
template <class StationJoins>
// uses-cert: stamp GOLD C390-B014-97CB-07FC
void offerPlanned(StationJoins& joins, boot::JoinFailureCause failure)
{
    if (joins.plan == nullptr || joins.pending) {
        return;
    }
    tellFailure(joins, failure);
    joins.plan->survey();
    const auto choice = joins.plan->choice();
    if (choice && !isRecorded(joins.accepted, *choice)) {
        joins.pending = choice;
    }
}

}  // namespace

// uses-cert: stamp GOLD 0190-978D-8565-3954
WifiStation::WifiStation(IEspWifiApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD FDC6-4B14-DD8D-E296
void WifiStation::follow(boot::IJoinPlan& plan) noexcept
{
    joins_.plan = &plan;
}

// uses-cert: stamp GOLD A044-1423-7FB3-88CD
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

// uses-cert: stamp GOLD D080-C880-82D1-4BC0
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 777B-0640-9F0C-6240
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD 4B24-B1D3-AFCD-981D
const boot::JoinedNetworkRecord& WifiStation::joined() const noexcept
{
    return joins_.accepted;
}

// uses-cert: stamp GOLD F6FA-381F-008B-653A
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
        backoff_.policy.recordSuccess();
        phase_ = Phase::Online;
        return;
    }
    advance(now);
}

/// A link that is not up moves the station along: the first sample starts
/// the grace, the end of the grace or a lost link arms the first retry, an
/// armed retry joins again once it is due.
// uses-cert: stamp GOLD 6CDD-48BA-B3C0-358B
void WifiStation::advance(core::Instant<core::ms> now)
{
    switch (phase_) {
    case Phase::JustJoined:
        backoff_.next = now + boot::kWifiFirstJoinGrace;
        phase_ = Phase::Grace;
        break;
    case Phase::Grace:
        if (!isDue(now, backoff_.next)) {
            break;
        }
        [[fallthrough]];
    case Phase::Online:
        backoff_.wait(now);
        phase_ = Phase::Waiting;
        break;
    case Phase::Waiting:
        retryIfDue(now);
        break;
    case Phase::NotJoined:
        break;
    }
}

// uses-cert: stamp GOLD 0C1F-3C45-EE3B-58DC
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
// uses-cert: stamp GOLD B938-735A-D3AD-49F3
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
// uses-cert: stamp GOLD 8A0D-22B0-4B94-690E
void WifiStation::joinPendingIfFree(core::Instant<core::ms> now)
{
    if (!turn_.tryTake()) {
        return;
    }
    if (joinWith(*joins_.pending)) {
        joins_.pending.reset();
    } else if (phase_ == Phase::Online && !isConnected()) {
        backoff_.wait(now);
        phase_ = Phase::Waiting;
    }
    turn_.release();
}

/// The first wait of a lost link counts from the sample that saw it lost.
// uses-cert: stamp GOLD 6EF6-5501-8313-1C82
void WifiStation::Backoff::wait(core::Instant<core::ms> now)
{
    next = now + policy.nextDelay();
    policy.recordFailure();
}

/// The plan looks around first, in turns of its own.
/// A refused join is not an error here: the next wait comes, then the next
/// join, and the confirm policy never confirms an image without a link.
/// A radio held by another leaves the retry due, for the next tick. The turn
/// covers the call only and is given back as soon as esp_wifi_connect
/// returns, not when the link is up: holding it until then would leave the
/// setup page without a scan for many seconds, and with wrong credentials
/// for ever. A join put off takes the place of the retry, so that the driver
/// is never given settings more often than the backoff allows.
// uses-cert: stamp GOLD 8BFF-1BB5-D9DE-7658
void WifiStation::retryIfDue(core::Instant<core::ms> now)
{
    if (!isDue(now, backoff_.next)) {
        return;
    }
    offerPlanned(joins_, api_.joinFailure());
    if (!turn_.tryTake()) {
        return;
    }
    if (!joins_.pending) {
        static_cast<void>(api_.join());
    } else if (joinWith(*joins_.pending)) {
        joins_.pending.reset();
    }
    turn_.release();
    backoff_.wait(now);
}

}  // namespace boot_shell
