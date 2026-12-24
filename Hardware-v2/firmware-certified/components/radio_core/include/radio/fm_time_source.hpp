// uses-cert: stamp-file GOLD 3240-4D3F-B7DE-D662
/// @file
/// Port to the time of the FM station, for the clock of the device.
#pragma once

#include <optional>

#include "radio/fm_time.hpp"

namespace radio {

/// The radio never sets the clock: it offers what a station broadcasts.
// uses-cert: stamp GOLD 3463-E1B7-D581-560C
class IFmTimeSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IFmTimeSource() = default;

    /// The last time two reads of the tuned station agree on; safe from any
    /// task, never uses the bus.
    [[nodiscard]] virtual std::optional<FmTimeReading> latestTime() const = 0;
};

}  // namespace radio
