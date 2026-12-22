// uses-cert: stamp-file GOLD C1F4-AD68-7E84-E38C
/// @file
/// Port to the time of the FM station, for the clock of the device.
#pragma once

#include <optional>

#include "radio/fm_time.hpp"

namespace radio {

/// The radio never sets the clock: it offers what a station broadcasts.
// uses-cert: stamp GOLD 44E5-9D99-9C0E-2AFC
class IFmTimeSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IFmTimeSource() = default;

    /// The last time two reads of the tuned station agree on; safe from any
    /// task, never uses the bus.
    [[nodiscard]] virtual std::optional<FmTimeReading> latestTime() const = 0;
};

}  // namespace radio
