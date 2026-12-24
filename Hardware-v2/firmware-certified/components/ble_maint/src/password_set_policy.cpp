// uses-cert: stamp-file GOLD 468E-EA46-C604-55C4
/// @file
/// Password set policy implementation: no stored password, or a current match.
#include "ble_maint/password_set_policy.hpp"

#include "ble_maint/password_check.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD CB99-F743-B25B-2C04
PasswordSetPolicy::PasswordSetPolicy(const IPasswordCheck& check)
    : check_(check)
{
}

// uses-cert: stamp GOLD BF18-FE08-C3F0-E62E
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

// uses-cert: stamp GOLD 07C5-4216-B17A-AA18
SetDecision PasswordSetPolicy::verdictAgainst(
    const MaintenancePassword& current, const PasswordRecord& stored) const
{
    if (check_.matches(current, stored) == PasswordMatch::Match) {
        return SetDecision::Allowed;
    }
    return SetDecision::RefusedWrongCurrent;
}

}  // namespace ble_maint
