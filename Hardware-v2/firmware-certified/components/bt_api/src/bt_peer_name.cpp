// uses-cert: stamp-file GOLD B47C-BAD8-969C-820C
/// @file
/// The name of a speaker as the API takes it.

#include "bt_api/bt_peer_name.hpp"

namespace bt_api {

// uses-cert: stamp GOLD BF65-241A-C3E3-C138
api::BtPeerName peerNameOf(std::string_view text)
{
    const auto name = api::BtPeerName::make(text);
    return name ? *name : *api::BtPeerName::make({});
}

}  // namespace bt_api
