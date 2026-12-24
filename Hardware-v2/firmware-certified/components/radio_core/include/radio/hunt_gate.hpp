// uses-cert: stamp-file GOLD 28A9-7F35-0811-9D71
/// @file
/// When a weak programme deserves a search.
#pragma once

#include <cstddef>
#include <optional>

#include "core/point.hpp"
#include "radio/follow_types.hpp"

namespace radio {

/// Times of a gate.
// uses-cert: stamp GOLD 3FFC-E0B1-4026-7434
struct HuntTimes {
    core::Delay<core::ms> settle;
    core::Delay<core::ms> cooldown;
};

/// Asks for a search after kWeakObservations weak measures in a row, past
/// the time to settle and the time between searches.
// uses-cert: stamp GOLD 99CF-4F3E-47AD-0726
class HuntGate {
public:
    explicit HuntGate(const HuntTimes& times) noexcept;

    /// Takes one measure.
    void observe(SignalCondition condition) noexcept;

    /// Whether to search now.
    [[nodiscard]] HuntNeed need(core::Instant<core::ms> now) const noexcept;

    /// A new programme: wait for it to settle.
    void stationChanged(core::Instant<core::ms> now) noexcept;

    /// A search has ended: wait before the next.
    void hunted(core::Instant<core::ms> now) noexcept;

private:
    HuntTimes times_;
    std::size_t weak_ = 0;
    core::Instant<core::ms> since_{core::Delay<core::ms>{0}};
    std::optional<core::Instant<core::ms>> lastHunt_{};
};

}  // namespace radio
