// uses-cert: stamp-file GOLD 24B0-F559-C8ED-48F6
/// @file
/// Port that records what the listener chose.
#pragma once

#include <cstdint>
#include <expected>

#include "core/point.hpp"
#include "core/unit_ranges.hpp"
#include "svc/audio_source.hpp"
#include "svc/station.hpp"

namespace svc {

/// Why a choice of the listener was not recorded.
enum class PlaybackError : std::uint8_t {
    /// The value is not one a playback state can hold.
    OutOfRange,
};

/// The only way to change what is remembered. Who holds it chose on behalf
/// of the listener: timers and alarms never get it.
// uses-cert: stamp GOLD E1E0-A6A4-1E49-C83F
class IListenerChoice {
public:
    /// Lets the concrete recorder release its resources.
    virtual ~IListenerChoice() = default;

    /// Records the station the listener tuned.
    [[nodiscard]] virtual std::expected<void, PlaybackError> chooseStation(
        const TuneTarget& target, core::Instant<core::ms> now) = 0;

    /// Records the volume the listener set, in dB.
    [[nodiscard]] virtual std::expected<void, PlaybackError> chooseVolume(
        core::VolumeLevel volume, core::Instant<core::ms> now) = 0;

    /// Records the source the listener selected.
    [[nodiscard]] virtual std::expected<void, PlaybackError> chooseSource(
        AudioSource source, core::Instant<core::ms> now) = 0;
};

}  // namespace svc
