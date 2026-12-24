// uses-cert: stamp-file GOLD 34FD-8084-CCDF-240D
/// @file
/// DAB following and the return to DAB, one turn at a time.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "radio/dab_follow_policy.hpp"
#include "radio/dab_hunt.hpp"
#include "radio/dab_link_reader.hpp"
#include "radio/dab_link_store.hpp"
#include "radio/dab_return.hpp"
#include "radio/fm_station_identity.hpp"
#include "radio/follow_desk.hpp"
#include "radio/follow_types.hpp"

namespace radio {

/// What one turn works with.
// uses-cert: stamp GOLD F00C-9480-7E09-1BAD
struct DabTurn {
    FollowDesk& desk;
    core::Instant<core::ms> now;
    DabReturnInterval back;
};

/// Watches the DAB service on air, searches it elsewhere when lost, and
/// brings the radio back from the FM that took its place.
// uses-cert: stamp GOLD 628C-F95D-7CC7-DEDE
class DabFollowing {
public:
    /// Both must outlive the object.
    DabFollowing(IFmStationIdentity& station, IFollowLog& log) noexcept;

    /// One turn.
    [[nodiscard]] RadioStatus step(const DabTurn& turn);

    /// Ends a search, giving the origin back.
    void interrupt(FollowDesk& desk);

    /// Forgets a search without using the chip.
    void cancel() noexcept;

    /// The user chose: no return to the DAB programme.
    void release();

    /// Whether a search runs.
    [[nodiscard]] bool isHunting() const noexcept;

private:
    /// Measures the service and reads its linking or starts a search.
    [[nodiscard]] RadioStatus watch(FollowDesk& desk,
                                    core::Instant<core::ms> now);

    /// Reads the linking when it is missing, old or changed.
    [[nodiscard]] RadioStatus readLinks(FollowDesk& desk,
                                        core::Instant<core::ms> now);

    /// Starts a search of the service playing.
    void begin(const Listening& playing, core::Instant<core::ms> now);

    /// On FM in place of DAB: tries the return when due.
    void tryReturn(const DabTurn& turn);

    /// One turn of the search.
    [[nodiscard]] RadioStatus search(FollowDesk& desk,
                                     core::Instant<core::ms> now);

    /// Counts how a search ended.
    void finish(core::Instant<core::ms> now);

    DabFollowPolicy policy_{};
    DabLinkStore links_{};
    DabLinkReader reader_{};
    std::optional<DabHunt> hunt_{};
    DabReturnPolicy back_{};
    IFmStationIdentity& station_;
    IFollowLog& log_;
};

}  // namespace radio
