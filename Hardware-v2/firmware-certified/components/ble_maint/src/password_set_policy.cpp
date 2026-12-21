// uses-cert: stamp-file GOLD 7A4B-F67A-92FA-3ED6
/// @file
/// Password set policy implementation: no stored password, or a current match.
#include "ble_maint/password_set_policy.hpp"

#include "ble_maint/password_check.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 3D67-6D81-FFE2-D112
PasswordSetPolicy::PasswordSetPolicy(const IPasswordCheck& check)
    : check_(check)
{
}

// uses-cert: stamp GOLD 52D5-6188-0762-88B7
SetDecision PasswordSetPolicy::decide(const SetRequest& request) const
{
    if (request.stored == nullptr) {
        return SetDecision::Allowed;
    }
    if (request.current == nullptr) {
        return SetDecision::RefusedAlreadySet;
    }
    return verdictAgainst(*request.current, *request.stored);
}

// uses-cert: stamp GOLD 54F1-3C29-0EBD-933F
SetDecision PasswordSetPolicy::verdictAgainst(
    const MaintenancePassword& current, const SrpVerifierRecord& stored) const
{
    if (check_.matches(current, stored) == PasswordMatch::Match) {
        return SetDecision::Allowed;
    }
    return SetDecision::RefusedWrongCurrent;
}

}  // namespace ble_maint
