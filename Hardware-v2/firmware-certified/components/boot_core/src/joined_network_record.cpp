// uses-cert: stamp-file GOLD 2175-7CFD-269C-924C
/// @file
/// The record of the last accepted join.

#include "boot/joined_network_record.hpp"

namespace boot {

// uses-cert: stamp GOLD DF8F-1D3A-1C08-4E7F
void JoinedNetworkRecord::keep(const WifiCredentials& credentials,
                               LinkAtJoin link)
{
    credentials_ = credentials;
    ++generation_;
    proven_ = link == LinkAtJoin::Down;
}

// uses-cert: stamp GOLD BD05-AC01-017C-8C45
void JoinedNetworkRecord::sawLinkDown() noexcept
{
    proven_ = true;
}

// uses-cert: stamp GOLD 03E7-2AA7-6F07-94F5
bool JoinedNetworkRecord::proven() const noexcept
{
    return proven_;
}

// uses-cert: stamp GOLD 54A5-60B8-9B80-8610
void JoinedNetworkRecord::forget() noexcept
{
    credentials_.reset();
}

// uses-cert: stamp GOLD E86A-1C9A-F72E-6251
const std::optional<WifiCredentials>& JoinedNetworkRecord::credentials()
    const noexcept
{
    return credentials_;
}

// uses-cert: stamp GOLD CA8F-238F-1685-0388
JoinGeneration JoinedNetworkRecord::generation() const noexcept
{
    return JoinGeneration{generation_};
}

}  // namespace boot
