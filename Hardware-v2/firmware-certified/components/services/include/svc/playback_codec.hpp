// uses-cert: stamp-file GOLD 29DA-7BF1-7375-E0F9
/// @file
/// Stored form of the playback state: version, fields and CRC-32.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "svc/playback_state.hpp"

namespace svc {

/// Turns a playback state into the bytes that are stored.
// uses-cert: stamp GOLD 3DEF-29E8-EBFB-B411
class PlaybackCodec {
public:
    /// The bytes of the state.
    static std::vector<std::uint8_t> encode(const PlaybackState& state);

    /// The state held by the bytes, or why they are refused.
    static std::expected<PlaybackState, PlaybackDecodeError> decode(
        std::span<const std::uint8_t> bytes);
};

}  // namespace svc
