// uses-cert: stamp-file GOLD 67AA-81B3-F1B0-B9E7
/// @file
/// Port of the password check: the only place where the SRP math is touched.
#pragma once

#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/srp_verifier_record.hpp"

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
// uses-cert: stamp GOLD 7155-69F5-C130-057E
class IPasswordCheck {
public:
    /// Destroys the implementation through the interface.
    virtual ~IPasswordCheck() = default;

    /// Compares the password with the record. Asks no question of the device.
    virtual PasswordMatch matches(const MaintenancePassword& password,
                                  const SrpVerifierRecord& record) const = 0;
};

}  // namespace ble_maint
