// uses-cert: stamp-file GOLD 1286-537D-DDD4-A47B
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

// uses-cert: stamp GOLD A2A6-485D-F251-F544
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD C102-9656-F32D-B1E5
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD EC22-11F4-2DDD-BBD5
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

// uses-cert: stamp GOLD C7E2-787F-1E39-8946
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    state_ = BleState::Stopped;
}

// uses-cert: stamp GOLD EEBF-D774-F6E0-A554
bool BleService::isCheckDue(std::uint32_t nowMs) const noexcept
{
    if (state_ == BleState::NotStarted) {
        return true;
    }
    const bool closed = state_ != BleState::Running;
    return closed && nowMs - lastCheckMs_ >= kBleRecheckMs;
}

// uses-cert: stamp GOLD 227E-3790-4511-7534
void BleService::checkRecord(std::uint32_t nowMs)
{
    lastCheckMs_ = nowMs;
    const auto loaded = parts_.store.load();
    if (!loaded) {
        state_ = stateAfterLoadFailure(loaded.error());
    } else if (!loaded->has_value()) {
        state_ = BleState::NoPassword;
    } else {
        startTransport(**loaded);
    }
}

// uses-cert: stamp GOLD 860B-C12F-9299-FB1E
void BleService::startTransport(const PasswordRecord& record)
{
    if (!parts_.transport.start(record)) {
        state_ = BleState::TransportFailed;
        return;
    }
    state_ = BleState::Running;
    lastMode_.reset();
}

// uses-cert: stamp GOLD AF08-B124-98FD-A457
void BleService::refreshAdvertising()
{
    const LinkState link =
        parts_.link.isConnected() ? LinkState::Up : LinkState::Down;
    const AdvertisingMode mode =
        policy_.modeFor(PasswordState::Present, link);
    if (lastMode_ == mode) {
        return;
    }
    parts_.transport.advertise(mode, policy_.intervalMs(mode));
    lastMode_ = mode;
}

}  // namespace ble_maint
