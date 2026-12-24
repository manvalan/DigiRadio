// uses-cert: stamp-file GOLD C966-3BDD-7D3F-595F
/// @file
/// Nothing is saved, so nothing is sent.

#include "composition/no_stored_profile.hpp"

namespace composition {

// uses-cert: stamp GOLD 3AB5-92F4-026C-83E0
std::expected<void, api::PortFailure> NoStoredProfile::reapply()
{
    return {};
}

}  // namespace composition
