// uses-cert: stamp-file GOLD 4C5C-3767-E4B0-BEF3
/// @file
/// The record of a random password of the trial image, kept in RAM only.
#pragma once

#include <atomic>
#include <expected>
#include <optional>

#include "ble_maint/password_record.hpp"
#include "ble_maint/password_record_factory.hpp"
#include "ble_maint/password_store.hpp"
#include "ble_maint/random_source.hpp"

namespace ble_maint {

/// The record of a password drawn at random and told to nobody, so that
/// the BLE stack can run as with a password while nobody can open a
/// session. It is built once, by prepare() on the HTTP task (PBKDF2 and SRP
/// need its stack), and read by the BLE task once it is ready: the record
/// is written before the flag that publishes it. Never stored.
// uses-cert: stamp GOLD 03CC-FDF7-B18C-3E10
class EphemeralRecord final {
public:
    /// Builds the record with the factory and the source, which must
    /// outlive it.
    EphemeralRecord(const PasswordRecordFactory& factory,
                    IRandomSource& random) noexcept;

    /// Builds the record the first time; later calls do nothing. A record
    /// that cannot be built is ReadFailed and is tried again next time.
    [[nodiscard]] std::expected<void, StoreError> prepare();

    /// The record once it is ready, null before.
    [[nodiscard]] const PasswordRecord* record() const noexcept;

private:
    [[nodiscard]] std::optional<PasswordRecord> build();

    const PasswordRecordFactory& factory_;
    IRandomSource& random_;
    std::optional<PasswordRecord> record_;
    std::atomic<bool> ready_ = false;
};

}  // namespace ble_maint
