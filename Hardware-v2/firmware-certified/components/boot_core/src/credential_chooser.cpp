// uses-cert: stamp-file GOLD F7D5-61CE-5D1D-0E32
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

// uses-cert: stamp GOLD D6A7-3615-F523-06B6
CredentialChooser::CredentialChooser(
    const IWifiCredentialSource& production,
    const IWifiCredentialSource& safe,
    const CredentialRevisionCell& revisions) noexcept
    : production_(production), safe_(safe), revisions_(revisions)
{
}

// uses-cert: stamp GOLD E42E-B3FC-7B2D-98EB
void CredentialChooser::refresh() noexcept
{
    change_ = CredentialsChange::Unchanged;
    const CredentialRevision current = revisions_.current();
    if (current == seen_) {
        return;
    }
    seen_ = current;
    failures_ = 0;
    origin_ = CredentialOrigin::Production;
    change_ = CredentialsChange::Changed;
}

/// A join keeps the store that made it, even if the other one gets
/// credentials later.
// uses-cert: stamp GOLD 43A4-DB99-C46E-5D6E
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

// uses-cert: stamp GOLD D402-84CA-B219-E4F9
CredentialsChange CredentialChooser::change() const noexcept
{
    return change_;
}

// uses-cert: stamp GOLD BE7F-CE50-B94F-40AF
std::expected<WifiCredentials, CredError> CredentialChooser::read() const
{
    auto credentials = sourceOf(origin_).read();
    if (credentials) {
        return credentials;
    }
    return sourceOf(otherThan(origin_)).read();
}

// uses-cert: stamp GOLD 56CD-64AF-950D-7F3E
CredentialOrigin CredentialChooser::origin() const noexcept
{
    if (sourceOf(origin_).read() ||
        !sourceOf(otherThan(origin_)).read()) {
        return origin_;
    }
    return otherThan(origin_);
}

// uses-cert: stamp GOLD 7CB0-EB4A-A9AC-F2B6
const IWifiCredentialSource& CredentialChooser::sourceOf(
    CredentialOrigin origin) const noexcept
{
    return origin == CredentialOrigin::Production ? production_ : safe_;
}

/// The count restarts whether or not the other store can take over: it is
/// looked at again after as many failures.
// uses-cert: stamp GOLD 0CEE-194F-4FFA-2D76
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
