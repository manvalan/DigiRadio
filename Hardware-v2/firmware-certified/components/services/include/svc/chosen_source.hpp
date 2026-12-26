// uses-cert: stamp-file GOLD C7D5-0826-39D6-8B0E
/// @file
/// The source chosen for listening, only asked.
#pragma once

#include "svc/audio_source.hpp"

namespace svc {

/// Says which source is chosen. It cannot change it.
// uses-cert: stamp GOLD 15D6-DC00-E2D5-F359
class IChosenSource {
public:
    /// Lets the concrete choice release its resources.
    virtual ~IChosenSource() = default;

    /// The chosen source.
    [[nodiscard]] virtual AudioSource current() const noexcept = 0;
};

}  // namespace svc
