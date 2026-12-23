// uses-cert: stamp-file GOLD 6A81-DC81-F54C-40E7
/// @file
/// Nothing is saved, so nothing is sent.

#include "composition/no_stored_profile.hpp"

namespace composition {

// uses-cert: stamp GOLD D073-3AF1-5958-F0AE
std::expected<void, api::PortFailure> NoStoredProfile::reapply()
{
    return {};
}

}  // namespace composition
