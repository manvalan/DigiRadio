// uses-cert: stamp-file GOLD B73C-B397-F927-3EF1
/// @file
/// The lines of a playlist, shared by the classifier and the resolver.
#pragma once

#include <string_view>

namespace stream {

/// A text split after its first line.
// uses-cert: stamp GOLD E3B8-8643-CA7D-E0AF
struct LineSplit {
    /// The first line, without the blanks around it.
    std::string_view line;
    /// What follows the end of the first line.
    std::string_view rest;
};

/// The first line of the text and what follows it.
[[nodiscard]] LineSplit splitLine(std::string_view text) noexcept;

/// The text without a byte order mark and the blanks around it.
[[nodiscard]] std::string_view playlistText(std::string_view body) noexcept;

/// Whether the text is HLS: an extended M3U with an #EXT-X- tag.
[[nodiscard]] bool isHlsPlaylist(std::string_view text) noexcept;

}  // namespace stream
