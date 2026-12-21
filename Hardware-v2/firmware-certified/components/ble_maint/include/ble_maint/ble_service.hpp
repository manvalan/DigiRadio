// uses-cert: stamp-file GOLD 6962-B8CA-F003-DFF0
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
#include "ble_maint/brute_force_guard.hpp"
#include "ble_maint/password_store.hpp"
#include "ble_maint/wide_clock.hpp"
#include "boot/periodic.hpp"
#include "boot/wifi.hpp"

namespace ble_maint {

/// What the service works with. Every member must outlive the service.
// uses-cert: stamp GOLD 5A33-7451-210F-EE3B
struct BleServiceParts {
    /// Where the password record is kept.
    const IPasswordStore& store;
    /// The BLE stack.
    IBleTransport& transport;
    /// The Wi-Fi link, to choose the advertising.
    const boot::IWifi& link;
    /// Counts the failed sessions.
    BruteForceGuard& guard;
    /// Uptime on 64 bits, for the guard.
    const IWideClock& clock;
};

/// Where the service is. Everything but Running means the BLE is closed.
enum class BleState {
    /// The first check of the record has not happened yet.
    NotStarted,
    /// No password was ever set.
    NoPassword,
    /// The stored record is corrupt.
    RecordCorrupt,
    /// The record could not be read.
    StoreUnreadable,
    /// The transport could not start.
    TransportFailed,
    /// The link is up and advertising.
    Running,
    /// The service was shut down.
    Stopped,
};

/// Whether a new session may start now.
enum class SessionVerdict {
    /// The channel is free.
    Admit,
    /// Too many failed sessions: the client must wait.
    Wait,
};

/// Driven once per period by the BLE task. While the BLE is closed it looks
/// again for a password every kBleRecheckMs, so that setting the password
/// over Wi-Fi opens it without a restart; while it runs, the same check
/// restarts the transport when the record has changed. Failed sessions feed
/// the brute-force guard.
// uses-cert: stamp GOLD 2590-77C0-87A3-4C00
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

    /// Whether a session that begins now may go on. Changes nothing.
    [[nodiscard]] SessionVerdict admitSession() const;

    /// A session ended with a wrong password: the guard counts it.
    void sessionFailed();

    /// A session ended well: the guard forgets the failures.
    void sessionSucceeded();

private:
    [[nodiscard]] bool isCheckDue(std::uint32_t nowMs) const noexcept;
    void checkRecord(std::uint32_t nowMs);
    void startTransport(const PasswordRecord& record);
    void followRecord(const std::expected<std::optional<PasswordRecord>,
                                          StoreError>& loaded);
    void refreshAdvertising();

    BleServiceParts parts_;
    AdvertisingPolicy policy_;
    BleState state_ = BleState::NotStarted;
    std::uint32_t lastCheckMs_ = 0;
    std::optional<AdvertisingMode> lastMode_;
    std::vector<std::uint8_t> startedRecord_;
};

}  // namespace ble_maint
