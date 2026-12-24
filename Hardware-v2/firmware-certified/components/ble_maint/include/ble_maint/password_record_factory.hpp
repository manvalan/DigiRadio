// uses-cert: stamp-file GOLD 1F12-63B6-7FF6-9D5B
/// @file
/// Builds the record of a new maintenance password.
#pragma once

#include <expected>

#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_hasher.hpp"
#include "ble_maint/password_record.hpp"
#include "ble_maint/random_source.hpp"
#include "ble_maint/srp_math.hpp"

namespace ble_maint {

/// Why a record could not be built.
enum class FactoryError {
    /// The random source could not give a salt.
    RandomFailed,
    /// The hash of the password could not be derived.
    HashFailed,
    /// The SRP salt and verifier could not be generated.
    SrpFailed,
    /// The pieces do not make a valid record (for instance, a verifier of an
    /// impossible length).
    RecordRefused,
};

/// Joins the SRP material, a fresh hash salt and the hash of the password in
/// one record. It stores nothing and keeps no copy of the password.
// uses-cert: stamp GOLD CE7D-E029-3458-4DCC
class PasswordRecordFactory final {
public:
    /// Works through the three seams, which must outlive the factory, and
    /// creates every record with the given iterations.
    PasswordRecordFactory(
        const ISrpMath& math, const IPasswordHasher& hasher,
        IRandomSource& random,
        Pbkdf2Iterations iterations = kDefaultPbkdf2Iterations) noexcept;

    /// The record of the password, with a new random hash salt each time.
    [[nodiscard]] std::expected<PasswordRecord, FactoryError> create(
        const MaintenancePassword& password) const;

private:
    [[nodiscard]] std::expected<PasswordHash, FactoryError> hashOf(
        const MaintenancePassword& password) const;

    const ISrpMath& math_;
    const IPasswordHasher& hasher_;
    IRandomSource& random_;
    Pbkdf2Iterations iterations_;
};

}  // namespace ble_maint
