// uses-cert: stamp-file GOLD D489-5811-6F8B-0C97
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
// uses-cert: stamp GOLD 946B-1CF1-C796-A5FA
class PlaybackCodec {
public:
    /// The bytes of the state.
    static std::vector<std::uint8_t> encode(const PlaybackState& state);

    /// The state held by the bytes, or why they are refused.
    static std::expected<PlaybackState, PlaybackError> decode(
        std::span<const std::uint8_t> bytes);
};

}  // namespace svc
