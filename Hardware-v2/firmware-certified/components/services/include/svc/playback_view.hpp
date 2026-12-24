// uses-cert: stamp-file GOLD D5B3-AA0E-4E77-6A7A
/// @file
/// Port that reads what is remembered and cannot change it.
#pragma once

#include "svc/playback_state.hpp"
#include "svc/playback_status.hpp"

namespace svc {

/// The read-only side of the playback memory.
// uses-cert: stamp GOLD D4E6-45EE-ACCB-726A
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
