// uses-cert: stamp-file GOLD 829A-B385-FE3A-A343
/// @file
/// Maintenance service: record, transport and advertising.

#include "ble_maint/ble_service.hpp"

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

namespace {

/// The state that follows a failure to load the record.
// uses-cert: stamp GOLD 6EE6-E2FA-AA81-333F
BleState stateAfterLoadFailure(StoreError error) noexcept
{
    return error == StoreError::Corrupt ? BleState::RecordCorrupt
                                        : BleState::StoreUnreadable;
}

}  // namespace

// uses-cert: stamp GOLD 6B3B-FB36-C810-F2C2
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD 4FD2-C7F7-2B31-11CC
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD A4F6-A621-4C06-C410
void BleService::setState(BleState state)
{
    state_ = state;
    parts_.status.set(state);
}

// uses-cert: stamp GOLD AEE0-E333-EB0D-C71B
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

// uses-cert: stamp GOLD 9DFA-DC06-AD2B-042D
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    setState(BleState::Stopped);
}

// uses-cert: stamp GOLD C86B-1B02-506F-56C6
void BleService::checkRecord(core::Instant<core::ms> now)
{
    schedule_.checked(now);
    const auto loaded = parts_.store.load();
    parts_.recordHealth.note(loaded);
    if (state_ == BleState::Running) {
        followRecord(loaded, now);
    } else if (!loaded) {
        setState(stateAfterLoadFailure(loaded.error()));
    } else if (!loaded->has_value()) {
        setState(BleState::NoPassword);
    } else {
        startTransport(**loaded, now);
    }
}

// uses-cert: stamp GOLD 997E-8395-B890-788C
void BleService::startTransport(const PasswordRecord& record,
                                core::Instant<core::ms> now)
{
    if (!parts_.transport.start(record)) {
        failStack(now);
        return;
    }
    setState(BleState::Running);
    lastMode_.reset();
    startedRecord_ = record.serialize();
}

// uses-cert: stamp GOLD 7335-0430-BE33-C021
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

// uses-cert: stamp GOLD B3A4-1B09-A8EB-2AB7
void BleService::failStack(core::Instant<core::ms> now)
{
    parts_.status.countStackFailure();
    setState(BleState::TransportFailed);
    schedule_.stackFailed(now);
}

// uses-cert: stamp GOLD 50F9-3C95-D858-D830
void BleService::noteMiss(BleState reason)
{
    if (++misses_ < kBleMissesBeforeClose) {
        return;
    }
    parts_.transport.stop();
    setState(reason);
    misses_ = 0;
}

// uses-cert: stamp GOLD 188F-0AAD-A970-0C2A
void BleService::refreshAdvertising(core::Instant<core::ms> now)
{
    const AdvertisingMode mode = wantedMode();
    if (lastMode_ == mode) {
        return;
    }
    if (!parts_.transport.advertise(mode, policy_.interval(mode))) {
        parts_.transport.stop();
        failStack(now);
        return;
    }
    schedule_.stackUp();
    parts_.status.clearStackFailures();
    lastMode_ = mode;
    parts_.status.set(mode == AdvertisingMode::Off ? BleState::Locked
                                                   : BleState::Running);
}

// uses-cert: stamp GOLD F69C-6E7C-5D2D-509B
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
