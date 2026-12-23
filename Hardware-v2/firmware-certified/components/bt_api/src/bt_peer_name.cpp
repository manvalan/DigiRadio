// uses-cert: stamp-file GOLD E239-9C5D-F289-F50E
/// @file
/// The name of a speaker as the API takes it.

#include "bt_api/bt_peer_name.hpp"

namespace bt_api {

// uses-cert: stamp GOLD EBB3-C327-D205-17BE
api::BtPeerName peerNameOf(std::string_view text)
{
    const auto name = api::BtPeerName::make(text);
    return name ? *name : *api::BtPeerName::make({});
}

}  // namespace bt_api
