// uses-cert: stamp-file GOLD 2702-3522-36EF-80A2
/// @file
/// Content types by name, then first bytes: playlist marks and sync words.

#include "stream/content_classifier.hpp"

#include <algorithm>
#include <array>
#include <optional>

#include "stream/ascii_text.hpp"
#include "stream/playlist_text.hpp"
#include "stream/stream_constants.hpp"

namespace stream {

namespace {

/// A content type that names what follows.
// uses-cert: stamp GOLD 065D-361A-4033-C3CF
struct NamedType {
    std::string_view name;
    ContentKind kind;
};

constexpr auto kNamedTypes = std::to_array<NamedType>({
    {kMimeMpeg, ContentKind::Mp3},
    {kMimeAac, ContentKind::Aac},
    {kMimeAacPlus, ContentKind::Aac},
    {kMimeAudioXMpegUrl, ContentKind::Playlist},
    {kMimeAudioMpegUrl, ContentKind::Playlist},
    {kMimeAppleMpegUrl, ContentKind::Playlist},
    {kMimeAppXMpegUrl, ContentKind::Playlist},
    {kMimeScpls, ContentKind::Playlist},
});

/// The kind the content type names, parameters aside; nothing when it
/// names none.
// uses-cert: stamp GOLD 7F90-6B33-8E74-F119
std::optional<ContentKind> namedKind(std::string_view contentType) noexcept
{
    const std::string_view name =
        trimmed(contentType.substr(0, contentType.find(';')));
    const auto found =
        std::ranges::find_if(kNamedTypes, [name](const NamedType& type) {
            return equalsIgnoringCase(name, type.name);
        });
    if (found == kNamedTypes.end()) {
        return std::nullopt;
    }
    return found->kind;
}

// uses-cert: stamp GOLD 1662-66B3-9117-A1E4
bool isAdts(std::span<const std::uint8_t> bytes) noexcept
{
    return bytes.size() >= kAdtsHeaderBytes && bytes[0] == kSyncByte &&
           (bytes[1] & kAdtsMask) == kAdtsValue;
}

/// The second byte of an MPEG audio layer III header.
// uses-cert: stamp GOLD A50E-A075-383A-59D1
bool isLayerThree(std::uint8_t second) noexcept
{
    return (second & kMpegSyncMask) == kMpegSyncMask &&
           (second & kMpegVersionMask) != kMpegVersionReserved &&
           (second & kMpegLayerMask) == kMpegLayerThree;
}

// uses-cert: stamp GOLD 0BE1-0961-0D84-31AB
bool isMp3(std::span<const std::uint8_t> bytes) noexcept
{
    return bytes.size() >= kMpegHeaderBytes && bytes[0] == kSyncByte &&
           isLayerThree(bytes[1]) &&
           (bytes[2] & kMpegBitrateMask) != kMpegBitrateMask &&
           (bytes[2] & kMpegRateMask) != kMpegRateMask;
}

// uses-cert: stamp GOLD BA46-4BD4-500B-DF0C
std::string_view asText(std::span<const std::uint8_t> bytes) noexcept
{
    return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

/// The kind the first bytes show.
// uses-cert: stamp GOLD 72CD-6B2C-125A-2E3A
ContentKind shownKind(std::span<const std::uint8_t> bytes) noexcept
{
    const std::string_view text = playlistText(asText(bytes));
    if (isHlsPlaylist(text)) {
        return ContentKind::Hls;
    }
    if (text.starts_with(kM3uHeader) ||
        startsWithIgnoringCase(text, kPlsHeader)) {
        return ContentKind::Playlist;
    }
    if (asText(bytes).starts_with(kId3Mark) || isMp3(bytes)) {
        return ContentKind::Mp3;
    }
    return isAdts(bytes) ? ContentKind::Aac : ContentKind::Unknown;
}

}  // namespace

// uses-cert: stamp GOLD C470-68CF-6667-B02A
ContentKind ContentClassifier::kindOf(
    std::string_view contentType,
    std::span<const std::uint8_t> firstBytes) noexcept
{
    const auto named = namedKind(contentType);
    if (!named) {
        return shownKind(firstBytes);
    }
    if (*named == ContentKind::Playlist &&
        isHlsPlaylist(playlistText(asText(firstBytes)))) {
        return ContentKind::Hls;
    }
    return *named;
}

}  // namespace stream
