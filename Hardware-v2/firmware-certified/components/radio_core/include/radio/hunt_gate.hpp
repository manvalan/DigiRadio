// uses-cert: stamp-file GOLD 05EE-2F67-1F38-B950
/// @file
/// When a weak programme deserves a search.
#pragma once

#include <cstddef>
#include <optional>

#include "core/point.hpp"
#include "radio/follow_types.hpp"

namespace radio {

/// Times of a gate.
// uses-cert: stamp GOLD 80A9-5ECF-DA4C-A85A
struct HuntTimes {
    core::Delay<core::ms> settle;
    core::Delay<core::ms> cooldown;
};

/// Asks for a search after kWeakObservations weak measures in a row, past
/// the time to settle and the time between searches.
// uses-cert: stamp GOLD E189-8F11-0675-8853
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
