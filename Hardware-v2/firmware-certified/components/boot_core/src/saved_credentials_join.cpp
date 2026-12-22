// uses-cert: stamp-file GOLD 8FA6-931B-C8D0-A49D
/// @file
/// The join with saved credentials.

#include "boot/saved_credentials_join.hpp"

namespace boot {

// uses-cert: stamp GOLD DFE0-7578-208A-7F2E
SavedCredentialsJoin::SavedCredentialsJoin(
    const CredentialRevisionCell& revisions,
    const IWifiCredentialSource& source, IWifi& wifi,
    CredentialPresenceCell& presence) noexcept
    : revisions_(revisions), source_(source), wifi_(wifi), presence_(presence)
{
}

// uses-cert: stamp GOLD A490-26C5-A5F3-B791
void SavedCredentialsJoin::tick(core::Instant<core::ms> now)
{
    static_cast<void>(now);
    const CredentialRevision current = revisions_.current();
    if (current != seen_ && !wifi_.isConnected()) {
        join(current);
    }
}

/// The save stays waiting until the station has taken it.
// uses-cert: stamp GOLD 780C-8AE9-5E96-960B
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
