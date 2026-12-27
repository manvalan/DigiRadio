// uses-cert: stamp-file GOLD 2033-4E39-DE01-1BE0
/// @file
/// The drift between the clock of a station and the one of the DSP.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "stream/stream_values.hpp"

namespace stream {

/// Proportional to the distance of the ring level from kDriftTargetPercent,
/// limited to kMaxDriftPpm, and moved by at most kDriftStepPpm every
/// kDriftPeriod. A low ring asks for a positive trim, that eats it slower.
// uses-cert: stamp GOLD 9ADD-F1DA-D5B9-6BEF
class DriftTrim {
public:
    /// Looks at the ring at this instant.
    void observe(const RingBytes& fill, core::Instant<core::ms> now) noexcept;

    /// The correction to apply now.
    [[nodiscard]] DriftPpm trim() const noexcept;

private:
    std::int32_t ppm_ = 0;
    std::optional<core::Instant<core::ms>> moved_;
};

}  // namespace stream
