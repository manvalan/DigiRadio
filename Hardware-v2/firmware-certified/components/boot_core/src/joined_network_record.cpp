// uses-cert: stamp-file GOLD 9F91-790B-1646-8E42
/// @file
/// The record of the last accepted join.

#include "boot/joined_network_record.hpp"

namespace boot {

// uses-cert: stamp GOLD A0C9-18C1-B12B-0E87
void JoinedNetworkRecord::keep(const WifiCredentials& credentials)
{
    credentials_ = credentials;
    ++generation_;
}

// uses-cert: stamp GOLD B818-5D4C-AB1F-F8F7
void JoinedNetworkRecord::forget() noexcept
{
    credentials_.reset();
}

// uses-cert: stamp GOLD CE86-E091-5BC0-0785
const std::optional<WifiCredentials>& JoinedNetworkRecord::credentials()
    const noexcept
{
    return credentials_;
}

// uses-cert: stamp GOLD 2260-0377-D1D8-F3DD
JoinGeneration JoinedNetworkRecord::generation() const noexcept
{
    return JoinGeneration{generation_};
}

}  // namespace boot
