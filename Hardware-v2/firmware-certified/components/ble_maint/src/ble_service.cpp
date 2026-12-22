// uses-cert: stamp-file GOLD D738-275C-7033-A6CC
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

// uses-cert: stamp GOLD 2E30-8800-6256-9966
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD 8EC1-B7A6-EF64-15E8
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD EE45-9019-8434-601A
void BleService::setState(BleState state)
{
    state_ = state;
    parts_.status.set(state);
}

// uses-cert: stamp GOLD 946F-5BAF-8F85-7C18
void BleService::tick(core::Instant<core::ms> now)
{
    if (state_ == BleState::Stopped) {
        return;
    }
    if (isCheckDue(now)) {
        checkRecord(now);
    }
    if (state_ == BleState::Running) {
        refreshAdvertising();
    }
}

// uses-cert: stamp GOLD 855B-CEC6-0CB3-CACE
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    setState(BleState::Stopped);
}

// uses-cert: stamp GOLD 2EDA-987A-F48C-B381
bool BleService::isCheckDue(core::Instant<core::ms> now) const noexcept
{
    if (state_ == BleState::NotStarted) {
        return true;
    }
    return now - lastCheck_ >= kBleRecheck;
}

// uses-cert: stamp GOLD ABF6-1AD1-6532-D321
void BleService::checkRecord(core::Instant<core::ms> now)
{
    lastCheck_ = now;
    const auto loaded = parts_.store.load();
    parts_.recordHealth.note(loaded);
    if (state_ == BleState::Running) {
        followRecord(loaded);
    } else if (!loaded) {
        setState(stateAfterLoadFailure(loaded.error()));
    } else if (!loaded->has_value()) {
        setState(BleState::NoPassword);
    } else {
        startTransport(**loaded);
    }
}

// uses-cert: stamp GOLD 7FC8-43BD-40D6-BF44
void BleService::startTransport(const PasswordRecord& record)
{
    if (!parts_.transport.start(record)) {
        setState(BleState::TransportFailed);
        return;
    }
    setState(BleState::Running);
    lastMode_.reset();
    startedRecord_ = record.serialize();
}

// uses-cert: stamp GOLD 98F3-6A76-2441-A5EE
void BleService::followRecord(
    const std::expected<std::optional<PasswordRecord>, StoreError>& loaded)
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
        startTransport(**loaded);
    }
}

// uses-cert: stamp GOLD 70C2-515B-BABA-9E20
void BleService::noteMiss(BleState reason)
{
    if (++misses_ < kBleMissesBeforeClose) {
        return;
    }
    parts_.transport.stop();
    setState(reason);
    misses_ = 0;
}

// uses-cert: stamp GOLD DA58-82E7-371D-F4F9
void BleService::refreshAdvertising()
{
    const AdvertisingMode mode = wantedMode();
    if (lastMode_ == mode) {
        return;
    }
    parts_.transport.advertise(mode, policy_.interval(mode));
    lastMode_ = mode;
    parts_.status.set(mode == AdvertisingMode::Off ? BleState::Locked
                                                   : BleState::Running);
}

// uses-cert: stamp GOLD 6EFC-B5E2-1A8C-2BB4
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
