// uses-cert: stamp-file GOLD 1131-0C21-0548-0FD9
/// @file
/// Identity of the board for the health card, kept in memory.

#include "composition/app_identity_cache.hpp"

#include <utility>

namespace composition {

// uses-cert: stamp GOLD D003-136E-3BA3-7B22
AppIdentityCache::AppIdentityCache(boot::ImageIdentity image) noexcept
    : cached_{.eui64 = std::nullopt, .chips = {}, .image = std::move(image)}
{
}

// uses-cert: stamp GOLD B7C2-7494-F2C7-01FA
void AppIdentityCache::recordEui64(
    const std::optional<boot::Eui64>& eui64) noexcept
{
    cached_.eui64 = eui64;
}

// uses-cert: stamp GOLD D574-16C5-A5ED-193C
boot::AppIdentity AppIdentityCache::identity() const
{
    return cached_;
}

}  // namespace composition
