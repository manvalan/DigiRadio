// uses-cert: stamp-file GOLD 9B2F-3BC8-1884-3E2F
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
// uses-cert: stamp GOLD 0775-CE24-5A49-B786
class PasswordRecordFactory final {
public:
    /// Works through the three seams, which must outlive the factory.
    PasswordRecordFactory(const ISrpMath& math, const IPasswordHasher& hasher,
                          IRandomSource& random) noexcept;

    /// The record of the password, with a new random hash salt each time.
    [[nodiscard]] std::expected<PasswordRecord, FactoryError> create(
        const MaintenancePassword& password) const;

private:
    [[nodiscard]] std::expected<PasswordHash, FactoryError> hashOf(
        const MaintenancePassword& password) const;

    const ISrpMath& math_;
    const IPasswordHasher& hasher_;
    IRandomSource& random_;
};

}  // namespace ble_maint
