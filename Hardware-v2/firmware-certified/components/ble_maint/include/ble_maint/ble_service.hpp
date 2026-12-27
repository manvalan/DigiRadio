// uses-cert: stamp-file GOLD 0B8C-EB58-5EAC-93B0
/// @file
/// Service of the maintenance BLE: starts the link when a password is stored
/// and follows the Wi-Fi link with the advertising.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "ble_maint/advertising_policy.hpp"
#include "ble_maint/ble_transport.hpp"
#include "ble_maint/check_schedule.hpp"
#include "ble_maint/password_store.hpp"
#include "ble_maint/record_health_section.hpp"
#include "ble_maint/session_gate.hpp"
#include "boot/ble_status.hpp"
#include "boot/wifi.hpp"
#include "core/periodic.hpp"

namespace ble_maint {

/// What the service works with. Every member must outlive the service.
// uses-cert: stamp GOLD B366-0C99-43E5-3C5A
struct BleServiceParts {
    /// Where the password record is kept.
    const IPasswordStore& store;
    /// The BLE stack.
    IBleTransport& transport;
    /// The Wi-Fi link, to choose the advertising.
    const boot::IWifi& link;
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
/// restarts the transport when the record has changed. The advertising is off
/// while the session gate makes the clients wait. A stack that fails to start
/// or to advertise is published as TransportFailed, stopped, and tried again
/// after a growing wait; one without the event loop is published as
/// NoEventLoop and tried the same way. A stack that cannot be stopped yet is
/// asked again at the next tick. The failures in a row are counted in the
/// status cell,
/// until the stack advertises again.
// uses-cert: stamp GOLD DD82-34E3-4FE4-6F57
class BleService final : public core::IPeriodic {
public:
    /// Works with the given parts.
    explicit BleService(const BleServiceParts& parts) noexcept;

    /// Checks the record when it is due and keeps the advertising in step
    /// with the Wi-Fi link.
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
