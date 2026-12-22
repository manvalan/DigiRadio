// uses-cert: stamp-file GOLD 1AFE-7C09-F77D-D2E1
/// @file
/// Alternation of the production and safe credentials.

#include "boot/credential_chooser.hpp"

#include "boot/wifi_constants.hpp"

namespace boot {

namespace {

/// The store that is not the given one.
// uses-cert: stamp GOLD F7C2-FACF-6B32-F667
CredentialOrigin otherThan(CredentialOrigin origin) noexcept
{
    return origin == CredentialOrigin::Production
               ? CredentialOrigin::Safe
               : CredentialOrigin::Production;
}

}  // namespace

// uses-cert: stamp GOLD CD38-9584-386C-23F2
CredentialChooser::CredentialChooser(
    const IWifiCredentialSource& production,
    const IWifiCredentialSource& safe) noexcept
    : production_(production), safe_(safe)
{
}

/// A join keeps the store that made it, even if the other one gets
/// credentials later.
// uses-cert: stamp GOLD F1C8-3214-C543-217C
void CredentialChooser::observe(AttemptOutcome outcome) noexcept
{
    change_ = CredentialsChange::Unchanged;
    if (outcome == AttemptOutcome::Joined) {
        failures_ = 0;
        origin_ = origin();
        return;
    }
    ++failures_;
    if (failures_ >= kCredentialSwitchAfterFailures) {
        switchStore();
    }
}

// uses-cert: stamp GOLD 3B3A-61B5-57A5-73AA
CredentialsChange CredentialChooser::change() const noexcept
{
    return change_;
}

// uses-cert: stamp GOLD 95ED-4E2C-A9CC-215D
std::expected<WifiCredentials, CredError> CredentialChooser::read() const
{
    auto credentials = sourceOf(origin_).read();
    if (credentials) {
        return credentials;
    }
    return sourceOf(otherThan(origin_)).read();
}

// uses-cert: stamp GOLD 5606-D843-12EB-8415
CredentialOrigin CredentialChooser::origin() const noexcept
{
    if (sourceOf(origin_).read() ||
        !sourceOf(otherThan(origin_)).read()) {
        return origin_;
    }
    return otherThan(origin_);
}

// uses-cert: stamp GOLD 6D5B-3F8B-242B-4213
const IWifiCredentialSource& CredentialChooser::sourceOf(
    CredentialOrigin origin) const noexcept
{
    return origin == CredentialOrigin::Production ? production_ : safe_;
}

/// The count restarts whether or not the other store can take over: it is
/// looked at again after as many failures.
// uses-cert: stamp GOLD 1838-925E-7AE2-3C66
void CredentialChooser::switchStore() noexcept
{
    failures_ = 0;
    const CredentialOrigin next = otherThan(origin());
    if (sourceOf(next).read()) {
        origin_ = next;
        change_ = CredentialsChange::Changed;
    }
}

}  // namespace boot
