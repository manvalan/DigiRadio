// uses-cert: stamp-file GOLD 33C5-E0D5-8F15-2990
/// @file
/// The record of the last accepted join.

#include "boot/joined_network_record.hpp"

namespace boot {

// uses-cert: stamp GOLD 3D35-A01B-8A6B-141B
void JoinedNetworkRecord::keep(const WifiCredentials& credentials,
                               LinkAtJoin link)
{
    credentials_ = credentials;
    ++generation_;
    proven_ = link == LinkAtJoin::Down;
}

// uses-cert: stamp GOLD F420-6889-4F38-BCF2
void JoinedNetworkRecord::sawLinkDown() noexcept
{
    proven_ = true;
}

// uses-cert: stamp GOLD 515D-27E5-4D89-811D
bool JoinedNetworkRecord::proven() const noexcept
{
    return proven_;
}

// uses-cert: stamp GOLD 845F-0FBD-D8FA-87BE
void JoinedNetworkRecord::forget() noexcept
{
    credentials_.reset();
}

// uses-cert: stamp GOLD ABEB-C5DB-6502-109C
const std::optional<WifiCredentials>& JoinedNetworkRecord::credentials()
    const noexcept
{
    return credentials_;
}

// uses-cert: stamp GOLD D2A5-6B4C-4164-E242
JoinGeneration JoinedNetworkRecord::generation() const noexcept
{
    return JoinGeneration{generation_};
}

}  // namespace boot
