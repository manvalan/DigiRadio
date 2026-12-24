// uses-cert: stamp-file GOLD 6985-4ED3-3DD0-2062
/// @file
/// The atomic cell of the credential revision.

#include "boot/credential_revision_cell.hpp"

namespace boot {

// uses-cert: stamp GOLD 1172-2F09-F4A0-6E4E
void CredentialRevisionCell::advance() noexcept
{
    ++revision_;
}

// uses-cert: stamp GOLD 6E4F-6F24-434E-A38E
CredentialRevision CredentialRevisionCell::current() const noexcept
{
    return CredentialRevision{revision_.load()};
}

}  // namespace boot
