// uses-cert: stamp-file GOLD F89D-FC92-2C6C-4066
/// @file
/// The atomic cell of the credential revision.

#include "boot/credential_revision_cell.hpp"

namespace boot {

// uses-cert: stamp GOLD 7CF2-CAE2-F2ED-7357
void CredentialRevisionCell::advance() noexcept
{
    ++revision_;
}

// uses-cert: stamp GOLD 5843-5016-BE3D-83D9
CredentialRevision CredentialRevisionCell::current() const noexcept
{
    return CredentialRevision{revision_.load()};
}

}  // namespace boot
