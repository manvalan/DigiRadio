// uses-cert: stamp-file GOLD 1131-0C21-0548-0FD9
/// @file
/// Identity of the board for the health card, kept in memory.

#include "composition/app_identity_cache.hpp"

#include <utility>

namespace composition {

// uses-cert: stamp GOLD 1931-D4ED-5DA6-F79C
AppIdentityCache::AppIdentityCache(boot::ImageIdentity image) noexcept
    : cached_{.eui64 = std::nullopt, .chips = {}, .image = std::move(image)}
{
}

// uses-cert: stamp GOLD 021A-6DB6-CEC7-E070
void AppIdentityCache::recordEui64(
    const std::optional<boot::Eui64>& eui64) noexcept
{
    cached_.eui64 = eui64;
}

// uses-cert: stamp GOLD 1BB6-E8A6-451C-4E28
boot::AppIdentity AppIdentityCache::identity() const
{
    return cached_;
}

}  // namespace composition
