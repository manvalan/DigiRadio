// uses-cert: stamp-file GOLD 34CB-413C-674A-8492
/// @file
/// Port of the password check: the only place where the SRP math is touched.
#pragma once

#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_record.hpp"

namespace ble_maint {

/// Outcome of comparing a password with a stored verifier. An enum rather
/// than a bool, so that the reader of the call never guesses its meaning.
enum class PasswordMatch {
    /// The password derives the stored verifier.
    Match,
    /// The password does not derive the stored verifier.
    Mismatch,
};

/// Compares a password with the stored SRP verifier. Implemented by the SRP
/// adapter; the policies depend only on this interface.
// uses-cert: stamp GOLD 0575-63E3-F6A8-4A65
class IPasswordCheck {
public:
    /// Destroys the implementation through the interface.
    virtual ~IPasswordCheck() = default;

    /// Compares the password with the record. Asks no question of the device.
    virtual PasswordMatch matches(const MaintenancePassword& password,
                                  const PasswordRecord& record) const = 0;
};

}  // namespace ble_maint
