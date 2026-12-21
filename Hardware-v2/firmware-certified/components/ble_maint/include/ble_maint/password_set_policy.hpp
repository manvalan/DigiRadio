// uses-cert: stamp-file GOLD 181E-6328-B49D-21C7
/// @file
/// Policy that decides whether a client may set or change the password.
#pragma once

#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_check.hpp"
#include "ble_maint/password_record.hpp"

namespace ble_maint {

/// Answer to a request to set the password.
enum class SetDecision {
    /// The password may be stored: none existed, or the current one matched.
    Allowed,
    /// A password exists and the request did not give the current one.
    RefusedAlreadySet,
    /// A password exists and the current one given does not match it.
    RefusedWrongCurrent,
};

/// What the client asks: the stored record, and the current password it gave.
// uses-cert: stamp GOLD E1B8-1E07-6316-0D6A
struct SetRequest {
    /// The stored record; null when no password was ever set.
    const PasswordRecord* stored;
    /// The current password the client gave; null when it gave none.
    const MaintenancePassword* current;
};

/// Decides a set request. The check is asked only when a password is stored
/// and the client gave a current one, so that no compare ever runs for nothing.
// uses-cert: stamp GOLD 9EB0-A602-4501-7E77
class PasswordSetPolicy {
public:
    /// The policy compares through the check, which must outlive it.
    explicit PasswordSetPolicy(const IPasswordCheck& check);

    /// The decision for the request; asks the check at most once.
    SetDecision decide(const SetRequest& request) const;

private:
    SetDecision verdictAgainst(const MaintenancePassword& current,
                               const PasswordRecord& stored) const;

    const IPasswordCheck& check_;
};

}  // namespace ble_maint
