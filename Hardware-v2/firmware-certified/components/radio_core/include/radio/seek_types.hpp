// uses-cert: stamp-file GOLD 735B-F35D-D1E7-63C8
/// @file
/// The values of an FM seek.
#pragma once

#include <cstdint>

#include "radio/fm_signal.hpp"

namespace radio {

/// Way of a seek.
enum class SeekWay : std::uint8_t {
    /// Towards higher frequencies.
    Up,
    /// Towards lower frequencies.
    Down,
};

/// What a seek does at the end of the band.
enum class SeekWrap : std::uint8_t {
    /// It stops.
    Halt,
    /// It goes on from the other end.
    Wrap,
};

/// Where a seek stands.
enum class SeekPhase : std::uint8_t {
    /// Still searching.
    Running,
    /// Stopped on a valid station.
    Found,
    /// Stopped without one.
    BandLimit,
};

/// Whether another seek from here can find more.
enum class SeekReach : std::uint8_t {
    /// It can.
    More,
    /// The band limit was hit, or the seek wrapped round (BLTF).
    BandEnd,
};

/// One look at a seek.
// uses-cert: stamp GOLD 3B1A-91DD-B554-AE42
struct SeekReading {
    /// Where the seek stands.
    SeekPhase phase{SeekPhase::Running};
    /// What the chip measures on the frequency it is at.
    FmSignal signal{};
    /// Whether seeking on is of use.
    SeekReach reach{SeekReach::More};
};

}  // namespace radio
