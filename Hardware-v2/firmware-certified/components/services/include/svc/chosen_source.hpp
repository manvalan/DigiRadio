// uses-cert: stamp-file GOLD D4A8-900B-333A-9ECF
/// @file
/// The source chosen for listening, only asked.
#pragma once

#include "svc/audio_source.hpp"

namespace svc {

/// Says which source is chosen. It cannot change it.
// uses-cert: stamp GOLD 9326-4FCF-53A4-E7CB
class IChosenSource {
public:
    /// Lets the concrete choice release its resources.
    virtual ~IChosenSource() = default;

    /// The source the selector is on now. It is not the choice the listener
    /// saved: during an alarm it is, for example, the beep.
    [[nodiscard]] virtual AudioSource current() const noexcept = 0;
};

}  // namespace svc
