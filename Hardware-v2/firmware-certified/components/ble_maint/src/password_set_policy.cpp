// uses-cert: stamp-file GOLD 667D-931F-4192-ACF9
/// @file
/// Password set policy implementation: no stored password, or a current match.
#include "ble_maint/password_set_policy.hpp"

#include "ble_maint/password_check.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 53E1-9830-C603-56FA
PasswordSetPolicy::PasswordSetPolicy(const IPasswordCheck& check)
    : check_(check)
{
}

// uses-cert: stamp GOLD DA66-B434-7B84-0F74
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

// uses-cert: stamp GOLD 79D3-1043-25AD-2B3C
SetDecision PasswordSetPolicy::verdictAgainst(
    const MaintenancePassword& current, const PasswordRecord& stored) const
{
    if (check_.matches(current, stored) == PasswordMatch::Match) {
        return SetDecision::Allowed;
    }
    return SetDecision::RefusedWrongCurrent;
}

}  // namespace ble_maint
