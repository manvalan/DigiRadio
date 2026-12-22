// uses-cert: stamp-file GOLD 8361-70B1-5CED-5692
/// @file
/// Port through which a recalled station becomes the last one.
#pragma once

#include <expected>

#include "svc/listener_choice.hpp"
#include "svc/station.hpp"

namespace svc {

/// Remembers the last station the listener recalled.
// uses-cert: stamp GOLD 6041-6249-4DD8-F7E0
class ILastStation {
public:
    /// Lets the concrete memory release its resources.
    virtual ~ILastStation() = default;

    /// Keeps the target as the last station.
    [[nodiscard]] virtual std::expected<void, PlaybackError> remember(
        const TuneTarget& target) = 0;
};

}  // namespace svc
