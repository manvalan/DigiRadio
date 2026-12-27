// uses-cert: stamp-file GOLD 7511-2695-3E38-8F74
/// @file
/// From the body of a playlist to the address of the station.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string_view>

#include "stream/stream_url.hpp"

namespace stream {

/// Why a playlist gives no address.
enum class PlaylistError : std::uint8_t {
    /// More than kMaxPlaylistHops playlists in a row.
    PlaylistLoop,
    /// HLS, not played.
    Hls,
    /// No line holds a valid URL.
    NoUrl,
};

/// Reads M3U and PLS bodies and counts how many were chained.
// uses-cert: stamp GOLD 4E2F-92CB-FADB-68EF
class PlaylistResolver {
public:
    /// Notes that one more playlist was opened.
    void countHop() noexcept;

    /// Forgets the count: a new address is being followed.
    void restart() noexcept;

    /// M3U: the first line that is a valid URL. PLS: the valid FileN with
    /// the smallest N. PlaylistLoop past kMaxPlaylistHops counted hops.
    [[nodiscard]] std::expected<StreamUrl, PlaylistError> urlIn(
        std::string_view body) const noexcept;

private:
    std::size_t hops_ = 0;
};

}  // namespace stream
