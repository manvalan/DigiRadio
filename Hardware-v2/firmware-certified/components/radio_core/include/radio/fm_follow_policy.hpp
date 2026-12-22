// uses-cert: stamp-file GOLD A90F-F3CD-BDFC-0D5E
/// @file
/// The decisions of FM following.
#pragma once

#include <optional>

#include "radio/follow_constants.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/hunt_gate.hpp"
#include "radio/rds_values.hpp"
#include "radio/signal_types.hpp"

namespace radio {

/// One measure of a frequency.
// uses-cert: stamp GOLD DBC9-578F-07E4-190F
struct FmProbe {
    FmFrequency frequency;
    SignalStrength rssi{};
    SignalValidity validity{SignalValidity::Invalid};
    std::optional<RdsProgramId> pi{};
};

/// The candidate when it may replace the current station: valid, the same
/// PI, above the minimum and better by the gain.
[[nodiscard]] std::optional<FmProbe> chooseAf(
    const FmProbe& current, const FmProbe& candidate,
    const FmFollowLimits& limits) noexcept;

/// When an FM station is weak enough to search.
// uses-cert: stamp GOLD 6EBA-F1E0-7181-32C8
class FmFollowPolicy {
public:
    explicit FmFollowPolicy(const FmFollowLimits& limits) noexcept;

    /// Takes one measure of the station on air.
    void observe(SignalStrength rssi) noexcept;

    /// Whether to search now.
    [[nodiscard]] HuntNeed need(core::Instant<core::ms> now) const noexcept;

    /// The user, or following, changed station.
    void stationChanged(core::Instant<core::ms> now) noexcept;

    /// A search has ended.
    void hunted(core::Instant<core::ms> now) noexcept;

private:
    FmFollowLimits limits_;
    HuntGate gate_;
};

}  // namespace radio
