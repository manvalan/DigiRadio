// uses-cert: stamp-file GOLD ACD8-67B2-F1EE-928F
/// @file
/// The record of the last accepted join.

#include "boot/joined_network_record.hpp"

namespace boot {

// uses-cert: stamp GOLD 13B1-CAB3-41E7-F55D
void JoinedNetworkRecord::keep(const WifiCredentials& credentials)
{
    credentials_ = credentials;
    ++generation_;
}

// uses-cert: stamp GOLD 7FCF-DDA0-2A18-8A4E
void JoinedNetworkRecord::forget() noexcept
{
    credentials_.reset();
}

// uses-cert: stamp GOLD 088A-2252-3E4F-8D76
const std::optional<WifiCredentials>& JoinedNetworkRecord::credentials()
    const noexcept
{
    return credentials_;
}

// uses-cert: stamp GOLD C1CD-46AA-A644-897C
JoinGeneration JoinedNetworkRecord::generation() const noexcept
{
    return JoinGeneration{generation_};
}

}  // namespace boot
