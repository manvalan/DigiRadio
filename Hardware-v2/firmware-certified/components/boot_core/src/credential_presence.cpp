// uses-cert: stamp-file GOLD 2ED8-B7EE-6D57-3768
/// @file
/// The atomic cell of the credential presence.

#include "boot/credential_presence.hpp"

namespace boot {

// uses-cert: stamp GOLD 8FDE-A358-B038-3BC2
void CredentialPresenceCell::set(CredentialPresence presence) noexcept
{
    presence_.store(presence, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD A394-680D-2123-BCE1
CredentialPresence CredentialPresenceCell::get() const noexcept
{
    return presence_.load(std::memory_order_relaxed);
}

}  // namespace boot
