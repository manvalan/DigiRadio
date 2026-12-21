// uses-cert: stamp-file GOLD 512A-5972-9323-C36E
/// @file
/// Stored form of the playback state: version, fields and CRC-32.
#pragma once

#include <cstdint>
#include <vector>

#include "svc/playback_state.hpp"

namespace svc {

/// Turns a playback state into the bytes that are stored.
// uses-cert: stamp GOLD FCE1-704B-48D6-B138
class PlaybackCodec {
public:
    /// The bytes of the state.
    static std::vector<std::uint8_t> encode(const PlaybackState& state);
};

}  // namespace svc
