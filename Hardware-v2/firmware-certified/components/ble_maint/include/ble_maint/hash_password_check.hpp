// uses-cert: stamp-file GOLD 1EEE-0EF6-CFF7-17AC
/// @file
/// Check of the current password against the hash kept in the record.
#pragma once

#include "ble_maint/password_check.hpp"
#include "ble_maint/password_hasher.hpp"

namespace ble_maint {

/// Hashes the password with the salt and iterations of the record and
/// compares the result with the stored hash in constant time. Any failure of
/// the hasher is a mismatch: the check fails closed.
// uses-cert: stamp GOLD FE52-6C07-8BA4-6F25
class HashPasswordCheck final : public IPasswordCheck {
public:
    /// Checks through the hasher, which must outlive the check.
    explicit HashPasswordCheck(const IPasswordHasher& hasher) noexcept;

    /// Match only when the hash of the password is the stored one.
    PasswordMatch matches(const MaintenancePassword& password,
                          const PasswordRecord& record) const override;

private:
    const IPasswordHasher& hasher_;
};

}  // namespace ble_maint
