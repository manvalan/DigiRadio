// uses-cert: stamp-file GOLD B1F6-4E8E-BBAD-4780
/// @file
/// The join with saved credentials.

#include "boot/saved_credentials_join.hpp"

namespace boot {

// uses-cert: stamp GOLD A6E0-4B9A-B415-E149
SavedCredentialsJoin::SavedCredentialsJoin(
    const CredentialRevisionCell& revisions,
    const IWifiCredentialSource& source, IWifi& wifi,
    CredentialPresenceCell& presence) noexcept
    : revisions_(revisions), source_(source), wifi_(wifi), presence_(presence)
{
}

// uses-cert: stamp GOLD 73AB-9F9E-FE13-A364
void SavedCredentialsJoin::tick(core::Instant<core::ms> now)
{
    static_cast<void>(now);
    const CredentialRevision current = revisions_.current();
    if (current != seen_ && !wifi_.isConnected()) {
        join(current);
    }
}

/// The save stays waiting until the station has taken it.
// uses-cert: stamp GOLD E15A-F3B2-6D5B-D810
void SavedCredentialsJoin::join(CredentialRevision revision)
{
    const auto credentials = source_.read();
    if (!credentials || !wifi_.connect(*credentials)) {
        return;
    }
    seen_ = revision;
    presence_.set(CredentialPresence::Present);
}

}  // namespace boot
