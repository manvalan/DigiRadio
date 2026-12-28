// uses-cert: stamp-file GOLD 35AB-7995-C122-6917
/// @file
/// The last tune of the radio, and how long ago it ended.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "radio/antenna_capacitor.hpp"

namespace radio {

/// A tune that worked: when it ended, and with which capacitor.
// uses-cert: stamp GOLD 3FFB-8723-B024-E628
struct TuneStamp {
    /// The instant, on the monotonic clock of the radio.
    core::Instant<core::ms> at;
    /// The ANTCAP of its command: automatic or a step.
    AntennaCapacitor capacitor;
};

/// The last tune as a reader sees it.
// uses-cert: stamp GOLD C023-E2D7-D0E9-42F4
struct TuneAge {
    /// The ANTCAP of its command: automatic or a step.
    AntennaCapacitor capacitor;
    /// The time since it ended.
    core::Delay<core::ms> since;
};

/// Gives the last tune. A query that must be safe to call from another
/// task than the radio task, which records the tunes.
// uses-cert: stamp GOLD 604A-DC08-579E-C67D
class ITuneSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~ITuneSource() = default;

    /// The last tune that worked and its age; empty before any.
    [[nodiscard]] virtual std::optional<TuneAge> lastTune() const = 0;
};

}  // namespace radio
