// uses-cert: stamp-file GOLD 7533-4156-B9A9-1561
/// @file
/// Lines of a playlist and the mark of HLS.

#include "stream/playlist_text.hpp"

#include "stream/ascii_text.hpp"
#include "stream/stream_constants.hpp"

namespace stream {

// uses-cert: stamp GOLD 1A83-274E-5C37-1779
LineSplit splitLine(std::string_view text) noexcept
{
    const std::size_t end = text.find_first_of(kLineEndChars);
    if (end == std::string_view::npos) {
        return {trimmed(text), {}};
    }
    return {trimmed(text.substr(0, end)), text.substr(end + 1)};
}

// uses-cert: stamp GOLD 1810-4F79-DA3C-6D79
std::string_view playlistText(std::string_view body) noexcept
{
    if (body.starts_with(kUtf8Bom)) {
        body.remove_prefix(kUtf8Bom.size());
    }
    return trimmed(body);
}

// uses-cert: stamp GOLD 52FB-4B43-51CC-8DC3
bool isHlsPlaylist(std::string_view text) noexcept
{
    if (!text.starts_with(kM3uHeader)) {
        return false;
    }
    while (!text.empty()) {
        const LineSplit split = splitLine(text);
        if (split.line.starts_with(kHlsTagPrefix)) {
            return true;
        }
        text = split.rest;
    }
    return false;
}

}  // namespace stream
