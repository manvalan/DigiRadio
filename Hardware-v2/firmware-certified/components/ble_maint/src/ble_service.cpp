// uses-cert: stamp-file GOLD 445F-1519-2E2B-0E31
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

// uses-cert: stamp GOLD 3E2B-5033-BB29-2FC7
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD 7983-9D44-3C5B-47E5
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 53F9-455A-C32A-0DCD
void BleService::setState(BleState state)
{
    state_ = state;
    parts_.status.set(state);
}

// uses-cert: stamp GOLD C7DA-5384-DE5C-752D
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

// uses-cert: stamp GOLD 9F39-3573-CF6A-CB25
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    setState(BleState::Stopped);
}

// uses-cert: stamp GOLD 1E69-BB9A-4B2B-BFDE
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

// uses-cert: stamp GOLD 3F4A-CC66-0D9E-4FF6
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

// uses-cert: stamp GOLD 541C-5A4E-1790-0971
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

// uses-cert: stamp GOLD B8F3-4FC6-C51D-0796
void BleService::failStack(core::Instant<core::ms> now)
{
    parts_.status.countStackFailure();
    setState(BleState::TransportFailed);
    schedule_.stackFailed(now);
}

// uses-cert: stamp GOLD A6FF-E9C0-0AE6-7EAF
void BleService::noteMiss(BleState reason)
{
    if (++misses_ < kBleMissesBeforeClose) {
        return;
    }
    parts_.transport.stop();
    setState(reason);
    misses_ = 0;
}

// uses-cert: stamp GOLD 2D19-83F2-6402-3660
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

// uses-cert: stamp GOLD C688-2C69-4DCD-CA9E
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
