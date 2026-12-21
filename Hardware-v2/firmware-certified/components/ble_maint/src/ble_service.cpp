// uses-cert: stamp-file GOLD E589-8E17-7BF3-472C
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

// uses-cert: stamp GOLD 178F-D6C1-BC2B-A8C7
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD 52DD-E7C0-C585-612C
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD FD7E-5167-00D0-B9BE
void BleService::setState(BleState state)
{
    state_ = state;
    parts_.status.set(state);
}

// uses-cert: stamp GOLD 2327-24F4-BD32-34B4
void BleService::tick(std::uint32_t nowMs)
{
    if (state_ == BleState::Stopped) {
        return;
    }
    if (isCheckDue(nowMs)) {
        checkRecord(nowMs);
    }
    if (state_ == BleState::Running) {
        refreshAdvertising();
    }
}

// uses-cert: stamp GOLD 82C8-ACAC-4AC3-9226
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    setState(BleState::Stopped);
}

// uses-cert: stamp GOLD 0C4A-E491-FE10-1864
bool BleService::isCheckDue(std::uint32_t nowMs) const noexcept
{
    if (state_ == BleState::NotStarted) {
        return true;
    }
    return nowMs - lastCheckMs_ >= kBleRecheckMs;
}

// uses-cert: stamp GOLD 74D0-1C9B-88EF-DC98
void BleService::checkRecord(std::uint32_t nowMs)
{
    lastCheckMs_ = nowMs;
    const auto loaded = parts_.store.load();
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

// uses-cert: stamp GOLD AA43-277C-7797-17EE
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

// uses-cert: stamp GOLD 9937-7EB2-7F49-F28D
void BleService::followRecord(
    const std::expected<std::optional<PasswordRecord>, StoreError>& loaded)
{
    if (!loaded) {
        if (loaded.error() == StoreError::Corrupt) {
            noteMiss(BleState::RecordCorrupt);
        } else {
            misses_ = 0;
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

// uses-cert: stamp GOLD C943-3188-D70C-ADF4
void BleService::noteMiss(BleState reason)
{
    if (++misses_ < kBleMissesBeforeClose) {
        return;
    }
    parts_.transport.stop();
    setState(reason);
    misses_ = 0;
}

// uses-cert: stamp GOLD DC44-E9B3-26F6-460B
void BleService::refreshAdvertising()
{
    const AdvertisingMode mode = wantedMode();
    if (lastMode_ == mode) {
        return;
    }
    parts_.transport.advertise(mode, policy_.intervalMs(mode));
    lastMode_ = mode;
    parts_.status.set(mode == AdvertisingMode::Off ? BleState::Locked
                                                   : BleState::Running);
}

// uses-cert: stamp GOLD 44D6-F230-22FA-FCBA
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
