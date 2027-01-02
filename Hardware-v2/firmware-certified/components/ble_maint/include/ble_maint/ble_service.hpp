// uses-cert: stamp-file GOLD A2CC-C681-79A7-3901
/// @file
/// Service of the maintenance BLE: starts the link when a password is stored
/// and runs it only while its window is open.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "ble_maint/advertising_policy.hpp"
#include "ble_maint/ble_transport.hpp"
#include "ble_maint/ble_window.hpp"
#include "ble_maint/check_schedule.hpp"
#include "ble_maint/password_store.hpp"
#include "ble_maint/record_health_section.hpp"
#include "ble_maint/session_gate.hpp"
#include "boot/ble_status.hpp"
#include "core/periodic.hpp"

namespace ble_maint {

/// What the service works with. Every member must outlive the service.
// uses-cert: stamp GOLD EB41-D666-33F0-1AAD
struct BleServiceParts {
    /// Where the password record is kept.
    const IPasswordStore& store;
    /// The BLE stack.
    IBleTransport& transport;
    /// The window: whether the BLE may run, sampled at each tick.
    IBleWindow& window;
    /// Tells whether new sessions are admitted.
    const SessionGate& gate;
    /// Where the service publishes its state, for the health card.
    boot::BleStatusCell& status;
    /// Where the service notes a record of a newer version, for health.
    RecordHealthSection& recordHealth;
};

/// Where the service is. Everything but Running means the BLE is closed.
using BleState = boot::BleStatus;

/// Driven once per period by the BLE task. While the BLE is closed it looks
/// again for a password every kBleRecheck, so that setting the password
/// over Wi-Fi opens it without a restart; while it runs, the same check
/// restarts the transport when the record has changed. The window is sampled
/// at every tick; the advertising, and with it the stack, is off while the
/// window is closed or the session gate makes the clients wait. With the
/// window closed the stack is never started: a first, changed or retried
/// record waits, Locked, and starts when the window opens. A stack that
/// fails to start or to advertise is published as TransportFailed, stopped,
/// and tried again
/// after a growing wait; one without the event loop is published as
/// NoEventLoop and tried the same way. A stack that cannot be stopped yet is
/// asked again at the next tick. The failures in a row are counted in the
/// status cell,
/// until the stack advertises again.
// uses-cert: stamp GOLD A4E1-79AD-E8BD-7A20
class BleService final : public core::IPeriodic {
public:
    /// Works with the given parts.
    explicit BleService(const BleServiceParts& parts) noexcept;

    /// Samples the window, checks the record when it is due and keeps the
    /// advertising in step with the window.
    void tick(core::Instant<core::ms> now) override;

    /// Where the service is now.
    [[nodiscard]] BleState state() const noexcept;

    /// Stops the transport; the service does nothing after this.
    void shutdown();

private:
    void checkRecord(core::Instant<core::ms> now);
    void startTransport(const PasswordRecord& record,
                        core::Instant<core::ms> now);
    void followRecord(const std::expected<std::optional<PasswordRecord>,
                                          StoreError>& loaded,
                      core::Instant<core::ms> now);
    void failStack(TransportError error, core::Instant<core::ms> now);
    void noteMiss(BleState reason);
    void setState(BleState state);
    void refreshAdvertising(core::Instant<core::ms> now);
    [[nodiscard]] AdvertisingMode wantedMode() const;

    BleServiceParts parts_;
    AdvertisingPolicy policy_;
    BleState state_ = BleState::NotStarted;
    CheckSchedule schedule_;
    std::optional<AdvertisingMode> lastMode_;
    std::vector<std::uint8_t> startedRecord_;
    std::uint32_t misses_ = 0;
};

}  // namespace ble_maint
