// uses-cert: stamp-file GOLD CB31-17EE-FA8B-E723
/// @file
/// The readings of one station, collected in short turns.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "radio/crystal_constants.hpp"
#include "radio/crystal_math.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/radio_desk.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// What one turn of a station gives: nothing while it goes on, then its
/// error or why there is none.
using StationTurn = std::optional<OffsetResult>;

/// Where the readings of a station stand.
// uses-cert: stamp GOLD A49F-7751-105D-0288
struct StationCursor {
    /// Whether the station is tuned.
    bool tuned = false;
    /// Slices of the settle waited.
    std::int32_t slices = 0;
    /// Readings tried.
    std::size_t tried = 0;
    /// Readings taken.
    std::size_t taken = 0;
};

/// Tunes a station, lets it settle and reads it kOffsetSamples times, one
/// short piece a turn: the tune, a slice of the settle, a reading and its
/// pause.
// uses-cert: stamp GOLD B95A-CC8A-1C1C-4031
class StationTurns {
public:
    /// Both must outlive the turns.
    StationTurns(RadioDesk& desk, IDelay& delay) noexcept;

    /// Starts again on the station.
    void begin(const FmFrequency& station) noexcept;

    /// Does the next piece. The error of the station once the last reading
    /// is in; BootFailed or TuneFailed when it cannot be tuned, otherwise
    /// as estimateOffset.
    [[nodiscard]] StationTurn turn();

private:
    /// Tunes the station; the failure ends the readings.
    [[nodiscard]] StationTurn tune();

    /// Takes one reading and waits for the next.
    [[nodiscard]] StationTurn read();

    RadioDesk& desk_;
    IDelay& delay_;
    std::optional<FmFrequency> station_{};
    StationCursor cursor_{};
    std::array<FmSignal, kOffsetSamples> readings_{};
};

}  // namespace radio
