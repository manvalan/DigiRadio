// uses-cert: stamp-file GOLD 8206-85BF-769B-F0A5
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
// uses-cert: stamp GOLD BE85-FD20-3F42-8AA0
class PlaybackCodec {
public:
    /// The bytes of the state.
    static std::vector<std::uint8_t> encode(const PlaybackState& state);

    /// The state held by the bytes, or why they are refused.
    static std::expected<PlaybackState, PlaybackDecodeError> decode(
        std::span<const std::uint8_t> bytes);
};

}  // namespace svc
