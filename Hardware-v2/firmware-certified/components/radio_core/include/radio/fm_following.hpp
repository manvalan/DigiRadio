// uses-cert: stamp-file GOLD 88A7-087E-E8BD-754F
/// @file
/// FM following, one turn at a time.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "radio/fm_follow_policy.hpp"
#include "radio/fm_hunt.hpp"
#include "radio/fm_station_identity.hpp"
#include "radio/follow_desk.hpp"
#include "radio/follow_types.hpp"

namespace radio {

/// Watches the FM station on air and searches when it grows weak.
// uses-cert: stamp GOLD C8A7-F5BD-FF88-B039
class FmFollowing {
public:
    /// Both must outlive the object.
    FmFollowing(IFmStationIdentity& station, IFollowLog& log) noexcept;

    /// One turn, only while FM runs.
    [[nodiscard]] RadioStatus step(FollowDesk& desk,
                                   core::Instant<core::ms> now);

    /// Ends a search, going home.
    void interrupt(FollowDesk& desk);

    /// Forgets a search without using the chip.
    void cancel() noexcept;

    /// Whether a search runs.
    [[nodiscard]] bool isHunting() const noexcept;

private:
    /// Measures the station and starts a search when it is time.
    [[nodiscard]] RadioStatus watch(FollowDesk& desk,
                                    core::Instant<core::ms> now);

    /// One turn of the search.
    [[nodiscard]] RadioStatus search(FollowDesk& desk,
                                     core::Instant<core::ms> now);

    /// Counts a search that ended and rests.
    void finish(core::Instant<core::ms> now);

    /// Starts a search, when the station names alternatives.
    void begin(const FmProbe& origin, core::Instant<core::ms> now);

    /// Notes a change of station of the user's.
    void track(const Listening& tuned, core::Instant<core::ms> now);

    FmFollowPolicy policy_{kFmFollowLimits};
    std::optional<FmHunt> hunt_{};
    IFmStationIdentity& station_;
    IFollowLog& log_;
    std::optional<FmFrequency> last_{};
};

}  // namespace radio
