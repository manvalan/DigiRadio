// uses-cert: stamp-file GOLD 22C6-7B96-E482-1ACC
/// @file
/// M3U and PLS bodies read line by line.

#include "stream/playlist_resolver.hpp"

#include <optional>

#include "stream/ascii_text.hpp"
#include "stream/playlist_text.hpp"
#include "stream/stream_constants.hpp"

namespace stream {

namespace {

using FoundUrl = std::expected<StreamUrl, PlaylistError>;

/// One FileN entry of a PLS.
// uses-cert: stamp GOLD 058A-42D4-9EBF-42D6
struct PlsEntry {
    std::uint32_t number;
    StreamUrl url;
};

/// The entry the line writes, when it is a FileN with a valid URL.
// uses-cert: stamp GOLD 305B-9C16-6CAE-9847
std::optional<PlsEntry> plsEntry(std::string_view line) noexcept
{
    const std::size_t equals = line.find('=');
    if (!startsWithIgnoringCase(line, kPlsFileKey) ||
        equals == std::string_view::npos) {
        return std::nullopt;
    }
    const auto number = decimal(trimmed(
        line.substr(kPlsFileKey.size(), equals - kPlsFileKey.size())));
    const auto url = StreamUrl::parse(trimmed(line.substr(equals + 1)));
    if (!number || !url) {
        return std::nullopt;
    }
    return PlsEntry{*number, *url};
}

// uses-cert: stamp GOLD AEFE-86CF-5F36-116B
FoundUrl plsUrl(std::string_view text) noexcept
{
    std::optional<PlsEntry> first;
    while (!text.empty()) {
        const LineSplit split = splitLine(text);
        const auto entry = plsEntry(split.line);
        if (entry && (!first || entry->number < first->number)) {
            first.emplace(*entry);
        }
        text = split.rest;
    }
    if (!first) {
        return std::unexpected(PlaylistError::NoUrl);
    }
    return first->url;
}

/// Comments start with '#', which no URL does: they are passed over.
// uses-cert: stamp GOLD 1F80-E193-3B8C-CB41
FoundUrl m3uUrl(std::string_view text) noexcept
{
    while (!text.empty()) {
        const LineSplit split = splitLine(text);
        const auto url = StreamUrl::parse(split.line);
        if (url) {
            return *url;
        }
        text = split.rest;
    }
    return std::unexpected(PlaylistError::NoUrl);
}

}  // namespace

// uses-cert: stamp GOLD 4CE6-81A1-83AB-997D
void PlaylistResolver::countHop() noexcept { ++hops_; }

// uses-cert: stamp GOLD 9281-E90C-1A96-5736
void PlaylistResolver::restart() noexcept { hops_ = 0; }

// uses-cert: stamp GOLD 356D-ECE3-016E-12E1
FoundUrl PlaylistResolver::urlIn(std::string_view body) const noexcept
{
    if (hops_ > kMaxPlaylistHops) {
        return std::unexpected(PlaylistError::PlaylistLoop);
    }
    const std::string_view text = playlistText(body);
    if (isHlsPlaylist(text)) {
        return std::unexpected(PlaylistError::Hls);
    }
    if (startsWithIgnoringCase(text, kPlsHeader)) {
        return plsUrl(text);
    }
    return m3uUrl(text);
}

}  // namespace stream
