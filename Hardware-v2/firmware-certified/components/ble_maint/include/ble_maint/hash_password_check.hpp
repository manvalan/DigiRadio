// uses-cert: stamp-file GOLD AD86-76D1-0AEB-4E03
/// @file
/// Check of the current password against the hash kept in the record.
#pragma once

#include "ble_maint/password_check.hpp"
#include "ble_maint/password_hasher.hpp"

namespace ble_maint {

/// Hashes the password with the salt of the record and compares the result
/// with the stored hash in constant time. Any failure of the hasher is a
/// mismatch: the check fails closed.
// uses-cert: stamp GOLD 977E-6AA2-6064-4452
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
