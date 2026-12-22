// uses-cert: stamp-file GOLD 4783-1870-1EEE-B40A
/// @file
/// Port that records what the listener chose.
#pragma once

#include <cstdint>
#include <expected>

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
// uses-cert: stamp GOLD 3833-2F9A-B1D2-CCED
class IListenerChoice {
public:
    /// Lets the concrete recorder release its resources.
    virtual ~IListenerChoice() = default;

    /// Records the station the listener tuned.
    [[nodiscard]] virtual std::expected<void, PlaybackError> chooseStation(
        const TuneTarget& target, std::uint32_t nowMs) = 0;

    /// Records the volume the listener set, in dB.
    [[nodiscard]] virtual std::expected<void, PlaybackError> chooseVolume(
        int volumeDb, std::uint32_t nowMs) = 0;

    /// Records the source the listener selected.
    [[nodiscard]] virtual std::expected<void, PlaybackError> chooseSource(
        AudioSource source, std::uint32_t nowMs) = 0;
};

}  // namespace svc
