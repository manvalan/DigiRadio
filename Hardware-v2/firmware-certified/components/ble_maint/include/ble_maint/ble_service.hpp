// uses-cert: stamp-file GOLD AB43-9D82-93D6-9E17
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
#include "ble_maint/password_store.hpp"
#include "ble_maint/record_health_section.hpp"
#include "ble_maint/session_gate.hpp"
#include "boot/ble_status.hpp"
#include "boot/periodic.hpp"
#include "boot/wifi.hpp"

namespace ble_maint {

/// What the service works with. Every member must outlive the service.
// uses-cert: stamp GOLD A1DC-F5E8-7855-B242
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
/// again for a password every kBleRecheckMs, so that setting the password
/// over Wi-Fi opens it without a restart; while it runs, the same check
/// restarts the transport when the record has changed. The advertising is off
/// while the session gate makes the clients wait.
// uses-cert: stamp GOLD 0154-9D37-7427-7699
class BleService final : public boot::IPeriodic {
public:
    /// Works with the given parts.
    explicit BleService(const BleServiceParts& parts) noexcept;

    /// Checks the record when it is due and keeps the advertising in step
    /// with the Wi-Fi link.
    void tick(std::uint32_t nowMs) override;

    /// Where the service is now.
    [[nodiscard]] BleState state() const noexcept;

    /// Stops the transport; the service does nothing after this.
    void shutdown();

private:
    [[nodiscard]] bool isCheckDue(std::uint32_t nowMs) const noexcept;
    void checkRecord(std::uint32_t nowMs);
    void startTransport(const PasswordRecord& record);
    void followRecord(const std::expected<std::optional<PasswordRecord>,
                                          StoreError>& loaded);
    void noteMiss(BleState reason);
    void setState(BleState state);
    void refreshAdvertising();
    [[nodiscard]] AdvertisingMode wantedMode() const;

    BleServiceParts parts_;
    AdvertisingPolicy policy_;
    BleState state_ = BleState::NotStarted;
    std::uint32_t lastCheckMs_ = 0;
    std::optional<AdvertisingMode> lastMode_;
    std::vector<std::uint8_t> startedRecord_;
    std::uint32_t misses_ = 0;
};

}  // namespace ble_maint
