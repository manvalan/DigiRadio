// uses-cert: stamp-file GOLD 7A78-037C-0A16-7C9D
/// @file
/// Port through which a recalled station becomes the last one.
#pragma once

#include <expected>

#include "svc/listener_choice.hpp"
#include "svc/station.hpp"

namespace svc {

/// Remembers the last station the listener recalled.
// uses-cert: stamp GOLD 7723-B1CE-A185-C57E
class ILastStation {
public:
    /// Lets the concrete memory release its resources.
    virtual ~ILastStation() = default;

    /// Keeps the target as the last station.
    [[nodiscard]] virtual std::expected<void, PlaybackError> remember(
        const TuneTarget& target) = 0;
};

}  // namespace svc
