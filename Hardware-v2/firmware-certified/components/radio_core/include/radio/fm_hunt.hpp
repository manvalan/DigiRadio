// uses-cert: stamp-file GOLD 5795-2E6C-9C7B-3157
/// @file
/// One search of a better FM frequency, a candidate at each turn.
#pragma once

#include <cstddef>
#include <optional>

#include "radio/af_list.hpp"
#include "radio/fixed_list.hpp"
#include "radio/fm_follow_policy.hpp"
#include "radio/fm_station_identity.hpp"
#include "radio/follow_desk.hpp"
#include "radio/linking_constants.hpp"

namespace radio {

/// Tunes and measures a frequency; its PI is heard only on a usable
/// signal, waiting at most the PI wait.
[[nodiscard]] RadioResult<FmProbe> probeStation(
    FollowDesk& desk, IFmStationIdentity& station,
    const FmFrequency& frequency);

/// The frequencies of a search, at most kAfMaxCandidates.
using FmCandidateList = FixedList<FmFrequency, kAfMaxCandidates>;

/// The first alternatives inside the band, the station itself left out.
[[nodiscard]] FmCandidateList candidatesOf(const AfList& alternates,
                                           const FmFrequency& home) noexcept;

/// Mutes, tunes a candidate, hears its PI and goes home, once per turn;
/// then moves to the best one. The user hears a short gap per candidate.
// uses-cert: stamp GOLD 66B7-3D2B-6FE0-9FFF
class FmHunt {
public:
    /// The station being left, with its PI, and where to look.
    FmHunt(const FmProbe& origin, const FmCandidateList& candidates) noexcept;

    /// One turn. A failure of the chip ends the search: call abort().
    [[nodiscard]] RadioResult<HuntState> advance(
        FollowDesk& desk, IFmStationIdentity& station);

    /// Goes home and unmutes.
    void abort(FollowDesk& desk);

    /// The change made, once advance() said Switched.
    [[nodiscard]] std::optional<FmHop> hop() const noexcept;

private:
    /// Probes one candidate and comes home.
    [[nodiscard]] RadioStatus tryOne(FollowDesk& desk,
                                     IFmStationIdentity& station);

    /// Moves to the best candidate, if it still answers with the PI.
    [[nodiscard]] RadioStatus settle(FollowDesk& desk,
                                     IFmStationIdentity& station);

    FmProbe origin_;
    FmCandidateList candidates_;
    std::size_t next_ = 0;
    std::optional<FmProbe> best_{};
    std::optional<FmHop> hop_{};
};

}  // namespace radio
