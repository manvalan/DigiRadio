// uses-cert: stamp-file GOLD 2DFA-CA67-DAAE-B000
/// @file
/// The password store the BLE service of the trial image reads: the real one
/// as the switch of the trial lets it through.
#pragma once

#include <expected>
#include <optional>

#include "ble_maint/ble_trial_switch.hpp"
#include "ble_maint/ephemeral_record.hpp"
#include "ble_maint/password_store.hpp"
#include "core/monotonic_clock.hpp"

namespace ble_maint {

/// What the trial store works with. Every member must outlive the store.
// uses-cert: stamp GOLD 02D9-61C0-6F86-4E7A
struct TrialStoreParts {
    /// The store of the board, never written through the trial store.
    const IPasswordStore& real;
    /// The switch the route sets.
    const BleTrialSwitch& trial;
    /// The record of a random password, prepared by the route.
    const EphemeralRecord& ephemeral;
    /// Tells when "off" is over.
    const core::IMonotonicClock& clock;
};

/// Decorates the real store for the BLE service alone; the password route
/// and its writer keep the real one, so the password is never touched.
/// Normal: the real record. Off: no record, so the service closes the
/// stack. On: the real record when there is one, otherwise the record of
/// the random password, which the route prepares before it sets On; until
/// it is ready, ReadFailed. Nothing costly runs on the BLE task.
// uses-cert: stamp GOLD A671-1277-E92B-8281
class TrialPasswordStore final : public IPasswordStore {
public:
    /// Works with the given parts.
    explicit TrialPasswordStore(const TrialStoreParts& parts) noexcept;

    /// The record the switch lets through.
    [[nodiscard]] std::expected<std::optional<PasswordRecord>, StoreError>
    load() const override;

    /// Refused with WriteFailed: the trial never writes a password.
    [[nodiscard]] std::expected<void, StoreError> save(
        const PasswordRecord& record) override;

private:
    [[nodiscard]] std::expected<std::optional<PasswordRecord>, StoreError>
    realOrRandom() const;

    TrialStoreParts parts_;
};

}  // namespace ble_maint
