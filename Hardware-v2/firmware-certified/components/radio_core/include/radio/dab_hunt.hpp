// uses-cert: stamp-file GOLD 472F-843D-EBCA-7175
/// @file
/// One search of the DAB programme elsewhere, a step at each turn.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "radio/dab_link_store.hpp"
#include "radio/fm_station_identity.hpp"
#include "radio/follow_desk.hpp"
#include "radio/follow_types.hpp"
#include "radio/listening.hpp"

namespace radio {

/// Step of the probe of a candidate.
enum class DabProbeStage : std::uint8_t {
    Tune,
    AwaitTune,
    AwaitList,
    Play,
    Verify
};

/// Tries the candidates in order and stays on the first that is good. The
/// chip is muted until then; with none, the origin is given back.
// uses-cert: stamp GOLD D10B-0990-D14B-2CE4
class DabHunt {
public:
    /// What to give back, where to look and the least DAB reception.
    DabHunt(const Listening& origin, const FollowCandidates& list,
            core::Ratio<core::percent> least) noexcept;

    /// One turn. A failure of the chip ends the search: call abort().
    [[nodiscard]] RadioResult<HuntState> advance(
        FollowDesk& desk, IFmStationIdentity& station);

    /// Gives the origin back and unmutes.
    void abort(FollowDesk& desk);

    /// What was playing when the search started.
    [[nodiscard]] const Listening& origin() const noexcept;

    /// The candidate taken, once advance() said Switched.
    [[nodiscard]] std::optional<FollowCandidate> taken() const noexcept;

private:
    /// Starts the current candidate, or gives up after the last.
    [[nodiscard]] RadioStatus start(FollowDesk& desk,
                                    IFmStationIdentity& station);

    /// Mutes and sends the DAB tune of a candidate.
    [[nodiscard]] RadioStatus tuneTo(FollowDesk& desk,
                                     const DabCandidate& candidate);

    /// Probes an FM candidate in one turn.
    [[nodiscard]] RadioStatus tryFm(FollowDesk& desk,
                                    IFmStationIdentity& station,
                                    const FmCandidate& candidate);

    /// Waits for the end of the DAB tune.
    [[nodiscard]] RadioStatus awaitTune(FollowDesk& desk);

    /// Waits for the list and plays the service.
    [[nodiscard]] RadioStatus awaitList(FollowDesk& desk);

    /// Measures the service playing and keeps it when good.
    [[nodiscard]] RadioStatus verify(FollowDesk& desk);

    /// Moves to the next candidate.
    void drop() noexcept;

    Listening origin_;
    FollowCandidates list_;
    core::Ratio<core::percent> least_;
    std::size_t next_ = 0;
    DabProbeStage stage_ = DabProbeStage::Tune;
    std::size_t looks_ = 0;
    std::optional<HuntState> end_{};
};

}  // namespace radio
