// uses-cert: stamp-file GOLD 2D6B-48BD-F789-0318
/// @file
/// Stored form of a tuning target, shared by the station list and by the
/// playback state.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "svc/station.hpp"

namespace svc {

/// Turns a tuning target into its kTuneTargetBytes stored bytes and back.
// uses-cert: stamp GOLD 0A85-973A-C68C-C2F1
class TuneTargetCodec {
public:
    /// Appends the bytes of the target.
    static void append(std::vector<std::uint8_t>& out,
                       const TuneTarget& target);

    /// Appends the bytes that stand for no target: all zero.
    static void appendAbsent(std::vector<std::uint8_t>& out);

    /// Whether the band and the flags are values that append writes; an FM
    /// target has no service and no component.
    [[nodiscard]] static bool hasKnownFields(
        std::span<const std::uint8_t> bytes);

    /// The target of bytes with known fields, checked by the rules of a
    /// station.
    [[nodiscard]] static std::expected<TuneTarget, StationError> read(
        std::span<const std::uint8_t> bytes);
};

}  // namespace svc
