// uses-cert: stamp-file GOLD A920-C18A-45DB-3086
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

// uses-cert: stamp GOLD AC5F-513D-7EE8-5EA4
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD 9849-EB26-586C-3F54
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 4A9F-E779-ED8C-7A33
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

// uses-cert: stamp GOLD 3E45-319D-B335-CFBE
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    state_ = BleState::Stopped;
}

// uses-cert: stamp GOLD F020-9614-F5EB-09FC
bool BleService::isCheckDue(std::uint32_t nowMs) const noexcept
{
    if (state_ == BleState::NotStarted) {
        return true;
    }
    return nowMs - lastCheckMs_ >= kBleRecheckMs;
}

// uses-cert: stamp GOLD E2BE-CF4B-44FD-E946
void BleService::checkRecord(std::uint32_t nowMs)
{
    lastCheckMs_ = nowMs;
    const auto loaded = parts_.store.load();
    if (state_ == BleState::Running) {
        followRecord(loaded);
    } else if (!loaded) {
        state_ = stateAfterLoadFailure(loaded.error());
    } else if (!loaded->has_value()) {
        state_ = BleState::NoPassword;
    } else {
        startTransport(**loaded);
    }
}

// uses-cert: stamp GOLD 1EEF-00A2-33A2-0367
void BleService::startTransport(const PasswordRecord& record)
{
    if (!parts_.transport.start(record)) {
        state_ = BleState::TransportFailed;
        return;
    }
    state_ = BleState::Running;
    lastMode_.reset();
    startedRecord_ = record.serialize();
}

// uses-cert: stamp GOLD BE9B-B2C1-F21E-D12D
void BleService::followRecord(
    const std::expected<std::optional<PasswordRecord>, StoreError>& loaded)
{
    if (!loaded || !loaded->has_value() ||
        (*loaded)->serialize() == startedRecord_) {
        return;
    }
    parts_.transport.stop();
    startTransport(**loaded);
}


// uses-cert: stamp GOLD 0845-530B-FA42-10D0
void BleService::refreshAdvertising()
{
    const AdvertisingMode mode = wantedMode();
    if (lastMode_ == mode) {
        return;
    }
    parts_.transport.advertise(mode, policy_.intervalMs(mode));
    lastMode_ = mode;
}

// uses-cert: stamp GOLD DB2B-A48A-0A5B-F9A3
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
