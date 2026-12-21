// uses-cert: stamp-file GOLD C707-5C47-4783-4DF8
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

// uses-cert: stamp GOLD 44FD-4496-6255-2679
BleService::BleService(const BleServiceParts& parts) noexcept : parts_(parts) {}

// uses-cert: stamp GOLD 521E-D276-3DC9-B826
BleState BleService::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 9C1C-A2C5-BAAA-2738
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

// uses-cert: stamp GOLD 2FB9-6442-BF0E-4DDE
void BleService::shutdown()
{
    if (state_ == BleState::Running) {
        parts_.transport.stop();
    }
    state_ = BleState::Stopped;
}

// uses-cert: stamp GOLD 85F7-0B55-C0F8-9AAA
bool BleService::isCheckDue(std::uint32_t nowMs) const noexcept
{
    if (state_ == BleState::NotStarted) {
        return true;
    }
    return nowMs - lastCheckMs_ >= kBleRecheckMs;
}

// uses-cert: stamp GOLD F38C-9E2D-C5DC-2912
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

// uses-cert: stamp GOLD 129B-F833-E7D5-90D1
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

// uses-cert: stamp GOLD 91A1-A6B8-1950-3ABF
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

// uses-cert: stamp GOLD 503A-DCA8-15DE-7110
SessionVerdict BleService::admitSession() const
{
    const bool waiting = parts_.guard.waitMs(parts_.clock.nowMs()) > 0;
    return waiting ? SessionVerdict::Wait : SessionVerdict::Admit;
}

// uses-cert: stamp GOLD CFE3-F4EC-0697-25C2
void BleService::sessionFailed()
{
    parts_.guard.recordFailure(parts_.clock.nowMs());
}

// uses-cert: stamp GOLD 7738-384D-831A-B636
void BleService::sessionSucceeded() { parts_.guard.recordSuccess(); }

// uses-cert: stamp GOLD 7018-0082-57BE-73A5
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
