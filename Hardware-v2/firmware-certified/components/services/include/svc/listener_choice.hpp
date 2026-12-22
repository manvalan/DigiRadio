// uses-cert: stamp-file GOLD 8CF4-E9BD-352B-697A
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
// uses-cert: stamp GOLD 4EB8-905E-E37F-5EBE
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
