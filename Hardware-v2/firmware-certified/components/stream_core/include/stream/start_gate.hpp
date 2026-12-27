// uses-cert: stamp-file GOLD 294E-0BB1-953C-A7AA
/// @file
/// When the sound of a station starts.
#pragma once

#include <cstdint>

#include "core/point.hpp"
#include "stream/stream_values.hpp"

namespace stream {

/// What the gate says.
enum class StartVerdict : std::uint8_t { Wait, Start };

/// The sound starts when the ring is kStartFillPercent full, or after
/// kStartTimeout with at least kStartBlockBytes in it.
// uses-cert: stamp GOLD FC65-BA85-FBD0-813B
class StartGate {
public:
    /// The gate of a ring that began to fill at this instant.
    explicit StartGate(core::Instant<core::ms> since) noexcept;

    /// Whether the sound starts with the ring so full at this instant.
    [[nodiscard]] StartVerdict verdict(
        const RingBytes& fill, core::Instant<core::ms> now) const noexcept;

private:
    core::Instant<core::ms> since_;
};

}  // namespace stream
