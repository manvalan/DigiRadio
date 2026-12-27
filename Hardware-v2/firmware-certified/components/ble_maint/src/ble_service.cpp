// uses-cert: stamp-file GOLD D6F9-0B7C-05CE-7043
/// @file
/// Maintenance service: record, transport and advertising.

#include "ble_maint/ble_service.hpp"

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

namespace {

/// The state that follows a failure to load the record.
// uses-cert: stamp GOLD 7B1D-274C-AC79-C281
BleState stateAfterLoadFailure(StoreError error) noexcept
{
    return error == StoreError::Corrupt ? BleState::RecordCorrupt
                                        : BleState::StoreUnreadable;
}

}  // namespace

// uses-cert: stamp GOLD 7795-7D7C-3FC6-27B0
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD E975-FAA7-3A63-8074
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 7318-C8B1-E184-64A3
void BleService::setState(BleState state)
{
    state_ = state;
    parts_.status.set(state);
}

// uses-cert: stamp GOLD F9B1-062E-0119-A31F
void BleService::tick(core::Instant<core::ms> now)
{
    if (state_ == BleState::Stopped) {
        return;
    }
    if (schedule_.isDue(state_, now)) {
        checkRecord(now);
    }
    if (state_ == BleState::Running) {
        refreshAdvertising(now);
    }
}

// uses-cert: stamp GOLD 94EC-ACDA-7B3F-EAA8
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    setState(BleState::Stopped);
}

// uses-cert: stamp GOLD 656A-57AB-7C41-4C97
void BleService::checkRecord(core::Instant<core::ms> now)
{
    schedule_.checked(now);
    const auto loaded = parts_.store.load();
    parts_.recordHealth.note(loaded);
    const bool usable = loaded && loaded->has_value();
    // A start that failed may have left a stack up.
    if (!usable && state_ == BleState::TransportFailed) {
        parts_.transport.stop();
    }
    if (state_ == BleState::Running) {
        followRecord(loaded, now);
    } else if (!loaded) {
        setState(stateAfterLoadFailure(loaded.error()));
    } else if (!usable) {
        setState(BleState::NoPassword);
    } else {
        startTransport(**loaded, now);
    }
}

// uses-cert: stamp GOLD E4F3-4961-B63E-59D1
void BleService::startTransport(const PasswordRecord& record,
                                core::Instant<core::ms> now)
{
    const auto started = parts_.transport.start(record);
    if (!started) {
        failStack(started.error(), now);
        return;
    }
    setState(BleState::Running);
    lastMode_.reset();
    startedRecord_ = record.serialize();
}

// uses-cert: stamp GOLD A1B3-4237-42BD-D4CC
void BleService::followRecord(
    const std::expected<std::optional<PasswordRecord>, StoreError>& loaded,
    core::Instant<core::ms> now)
{
    if (!loaded) {
        if (loaded.error() == StoreError::ReadFailed) {
            misses_ = 0;
        } else {
            noteMiss(stateAfterLoadFailure(loaded.error()));
        }
        return;
    }
    if (!loaded->has_value()) {
        noteMiss(BleState::NoPassword);
        return;
    }
    misses_ = 0;
    if ((*loaded)->serialize() != startedRecord_) {
        parts_.transport.stop();
        startTransport(**loaded, now);
    }
}

// uses-cert: stamp GOLD 15DF-6EDB-6315-42A0
void BleService::failStack(TransportError error, core::Instant<core::ms> now)
{
    parts_.status.countStackFailure();
    setState(error == TransportError::NoEventLoop ? BleState::NoEventLoop
                                                  : BleState::TransportFailed);
    schedule_.stackFailed(now);
}

// uses-cert: stamp GOLD EFD1-DF6B-614C-A47B
void BleService::noteMiss(BleState reason)
{
    if (++misses_ < kBleMissesBeforeClose) {
        return;
    }
    parts_.transport.stop();
    setState(reason);
    misses_ = 0;
}

// uses-cert: stamp GOLD 269B-295F-8348-B69E
void BleService::refreshAdvertising(core::Instant<core::ms> now)
{
    const AdvertisingMode mode = wantedMode();
    if (lastMode_ == mode) {
        return;
    }
    const auto advertised =
        parts_.transport.advertise(mode, policy_.interval(mode));
    if (!advertised) {
        if (advertised.error() != TransportError::NotReady) {
            parts_.transport.stop();
            failStack(advertised.error(), now);
        }
        return;
    }
    schedule_.stackUp();
    parts_.status.clearStackFailures();
    lastMode_ = mode;
    parts_.status.set(mode == AdvertisingMode::Off ? BleState::Locked
                                                   : BleState::Running);
}

// uses-cert: stamp GOLD 064F-A415-81BD-CEF4
AdvertisingMode BleService::wantedMode() const
{
    if (parts_.gate.admit() == SessionVerdict::Wait) {
        return AdvertisingMode::Off;
    }
    const LinkState link =
        parts_.link.isConnected() ? LinkState::Up : LinkState::Down;
    return policy_.modeFor(PasswordState::Present, link);
}

}  // namespace ble_maint
