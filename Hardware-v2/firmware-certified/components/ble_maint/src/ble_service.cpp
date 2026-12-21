// uses-cert: stamp-file GOLD F166-B5FA-5F03-4F41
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

// uses-cert: stamp GOLD 257C-B04F-A692-F5D9
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD 33FA-CAA7-F0B4-B574
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 0359-9C67-0DCA-5C0D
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

// uses-cert: stamp GOLD 5B9B-4855-8F96-E86F
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    state_ = BleState::Stopped;
}

// uses-cert: stamp GOLD 1D42-3FFF-49F9-E5D9
bool BleService::isCheckDue(std::uint32_t nowMs) const noexcept
{
    if (state_ == BleState::NotStarted) {
        return true;
    }
    return nowMs - lastCheckMs_ >= kBleRecheckMs;
}

// uses-cert: stamp GOLD 129A-6BA8-F994-5F89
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

// uses-cert: stamp GOLD 8C1F-DD14-C5C3-174D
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

// uses-cert: stamp GOLD E8FD-BDA4-BC7F-2688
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

// uses-cert: stamp GOLD 3E01-B2EC-A712-A096
void BleService::noteMiss(BleState reason)
{
    if (++misses_ < kBleMissesBeforeClose) {
        return;
    }
    parts_.transport.stop();
    state_ = reason;
    misses_ = 0;
}

// uses-cert: stamp GOLD DC00-58CD-BD61-F06A
void BleService::refreshAdvertising()
{
    const AdvertisingMode mode = wantedMode();
    if (lastMode_ == mode) {
        return;
    }
    parts_.transport.advertise(mode, policy_.intervalMs(mode));
    lastMode_ = mode;
}

// uses-cert: stamp GOLD 6406-B3EB-BE66-3EE5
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
