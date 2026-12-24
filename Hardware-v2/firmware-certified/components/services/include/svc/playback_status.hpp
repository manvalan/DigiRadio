// uses-cert: stamp-file GOLD DCBD-A82D-39CB-799A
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
// uses-cert: stamp GOLD 73B2-A824-630D-B547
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
