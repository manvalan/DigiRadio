// uses-cert: stamp-file GOLD F67B-604C-8C73-BAD1
/// @file
/// What a station sends: audio, a playlist, or nothing we play.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace stream {

/// The kind of an answer of a station.
enum class ContentKind : std::uint8_t {
    Mp3,
    /// AAC in ADTS frames.
    Aac,
    /// M3U or PLS: a list of addresses.
    Playlist,
    /// HTTP Live Streaming, not played.
    Hls,
    Unknown,
};

/// Reads the kind of an answer from its Content-Type and its first bytes.
// uses-cert: stamp GOLD 53B7-BB6A-FF4F-74FB
class ContentClassifier {
public:
    /// A content type that names a format wins; one that says nothing, or
    /// nothing known, leaves the choice to the bytes.
    [[nodiscard]] static ContentKind kindOf(
        std::string_view contentType,
        std::span<const std::uint8_t> firstBytes) noexcept;
};

}  // namespace stream
