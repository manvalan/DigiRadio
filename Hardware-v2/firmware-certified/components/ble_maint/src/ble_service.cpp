// uses-cert: stamp-file GOLD 5ECF-F088-6DDC-D020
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

// uses-cert: stamp GOLD 4CB1-D68A-16BB-E850
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD 64F7-984B-F8BB-8B7E
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD DF4C-1524-1D91-9429
void BleService::setState(BleState state)
{
    state_ = state;
    parts_.status.set(state);
}

// uses-cert: stamp GOLD F4D9-71A3-1FFC-5154
void BleService::tick(core::Instant<core::ms> now)
{
    if (state_ == BleState::Stopped) {
        return;
    }
    parts_.window.sample(now);
    if (schedule_.isDue(state_, now)) {
        checkRecord(now);
    }
    if (state_ == BleState::Running) {
        refreshAdvertising(now);
    }
}

// uses-cert: stamp GOLD 5531-EFC2-6310-7833
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    setState(BleState::Stopped);
}

// uses-cert: stamp GOLD 8FEE-663C-25D4-84EB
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

// uses-cert: stamp GOLD 7B07-179F-1804-E950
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

// uses-cert: stamp GOLD 68B3-38D6-61ED-5B85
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

// uses-cert: stamp GOLD 99DB-77D5-89E1-AA25
void BleService::failStack(TransportError error, core::Instant<core::ms> now)
{
    parts_.status.countStackFailure();
    setState(error == TransportError::NoEventLoop ? BleState::NoEventLoop
                                                  : BleState::TransportFailed);
    schedule_.stackFailed(now);
}

// uses-cert: stamp GOLD BA17-5B52-D5DB-6283
void BleService::noteMiss(BleState reason)
{
    if (++misses_ < kBleMissesBeforeClose) {
        return;
    }
    parts_.transport.stop();
    setState(reason);
    misses_ = 0;
}

// uses-cert: stamp GOLD CD36-2F93-04DB-E6FC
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

// uses-cert: stamp GOLD 1E89-8821-F1F3-A7DC
AdvertisingMode BleService::wantedMode() const
{
    if (parts_.gate.admit() == SessionVerdict::Wait) {
        return AdvertisingMode::Off;
    }
    return policy_.modeFor(PasswordState::Present,
                           parts_.window.decision().state);
}

}  // namespace ble_maint
