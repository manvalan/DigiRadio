// uses-cert: stamp-file GOLD 6F4C-0FFB-4067-53F0
/// @file
/// Port that reads what is remembered and cannot change it.
#pragma once

#include "svc/playback_state.hpp"
#include "svc/playback_status.hpp"

namespace svc {

/// The read-only side of the playback memory.
// uses-cert: stamp GOLD 3CAC-E9A7-38C0-907E
class IPlaybackView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IPlaybackView() = default;

    /// What the listener last chose.
    [[nodiscard]] virtual PlaybackState current() const = 0;

    /// The last load and the last write.
    [[nodiscard]] virtual PlaybackStatus status() const = 0;
};

}  // namespace svc
