// uses-cert: stamp-file GOLD F768-A8C5-4999-A220
/// @file
/// The atomic cell of the credential presence.

#include "boot/credential_presence.hpp"

namespace boot {

// uses-cert: stamp GOLD D5FC-4568-BD02-F9FE
void CredentialPresenceCell::set(CredentialPresence presence) noexcept
{
    presence_.store(presence, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 2A41-EE41-9E02-A749
CredentialPresence CredentialPresenceCell::get() const noexcept
{
    return presence_.load(std::memory_order_relaxed);
}

}  // namespace boot
