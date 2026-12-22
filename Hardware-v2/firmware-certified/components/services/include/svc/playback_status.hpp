// uses-cert: stamp-file GOLD 33F3-5136-5F41-3862
/// @file
/// What happened to the stored playback state.
#pragma once

#include <cstdint>

namespace svc {

/// How the last load of the playback state went.
enum class PlaybackLoad : std::uint8_t {
    NotLoaded,
    Loaded,
    Empty,
    Corrupt,
    UnknownVersion,
    ReadFailed,
};

/// What became of a write of the playback state.
enum class PlaybackWrite : std::uint8_t { None, Written, Failed };

/// The last load and the last write.
// uses-cert: stamp GOLD B6CF-7449-B329-377E
struct PlaybackStatus {
    PlaybackLoad load{PlaybackLoad::NotLoaded};
    PlaybackWrite write{PlaybackWrite::None};

    /// Equal when both are equal.
    [[nodiscard]] bool operator==(const PlaybackStatus&) const = default;
};

/// Why the stored state was not taken and the defaults are used.
enum class PlaybackLoadError : std::uint8_t {
    ReadFailed,
    Corrupt,
    UnknownVersion,
};

}  // namespace svc
