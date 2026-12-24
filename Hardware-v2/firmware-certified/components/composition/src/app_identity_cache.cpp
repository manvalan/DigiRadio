// uses-cert: stamp-file GOLD 888C-ED87-1CBF-B3D6
/// @file
/// Identity of the board for the health card, kept in memory.

#include "composition/app_identity_cache.hpp"

#include <utility>

namespace composition {

// uses-cert: stamp GOLD 7C86-66F5-E154-0206
AppIdentityCache::AppIdentityCache(boot::ImageIdentity image) noexcept
    : cached_{.eui64 = std::nullopt, .chips = {}, .image = std::move(image)}
{
}

// uses-cert: stamp GOLD E658-388E-B60B-8DD4
void AppIdentityCache::recordEui64(
    const std::optional<boot::Eui64>& eui64) noexcept
{
    cached_.eui64 = eui64;
}

// uses-cert: stamp GOLD 1E96-E510-2DF5-B7BC
boot::AppIdentity AppIdentityCache::identity() const
{
    return cached_;
}

}  // namespace composition
