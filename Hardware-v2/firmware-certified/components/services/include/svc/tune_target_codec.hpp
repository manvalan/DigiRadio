// uses-cert: stamp-file GOLD 9F2F-0C0F-42B1-D370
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
// uses-cert: stamp GOLD C210-FCAA-6814-889E
class TuneTargetCodec {
public:
    /// Appends the bytes of the target.
    static void append(std::vector<std::uint8_t>& out,
                       const TuneTarget& target);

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
