// uses-cert: stamp-file GOLD 6709-1AAA-4783-ABFA
/// @file
/// The radio goes back to its speaker by itself.
#pragma once

#include <cstddef>
#include <optional>

#include "boot/bt_status.hpp"
#include "bt1058/bt_job_board.hpp"
#include "bt1058/bt_last_speaker.hpp"
#include "bt1058/bt_remote_cells.hpp"
#include "core/periodic.hpp"

namespace bt1058 {

/// With the module Ready and a speaker saved, submits a connection after
/// each wait of kBtAutoWaitsMs until one succeeds. It leaves alone a module
/// already connected and a user who asked to stay disconnected, and never
/// waits: it runs on the task of the module. The supply off arms it again.
// uses-cert: stamp GOLD 5675-94F3-ECCB-7807
class BtAutoReconnect final : public core::IPeriodic {
public:
    /// Uses the board, the saved speaker and the published state, which
    /// outlive it.
    BtAutoReconnect(BtJobBoard& board, const IBtLastSpeaker& store,
                    const boot::BtStatusCell& status,
                    const BtLinkStateCell& link) noexcept;

    /// Submits or collects what is due.
    void tick(core::Instant<core::ms> now) override;

private:
    void rearm();
    void conclude(core::Instant<core::ms> now);
    void tryIfDue(core::Instant<core::ms> now);
    void submit();

    BtJobBoard& board_;
    const IBtLastSpeaker& store_;
    const boot::BtStatusCell& status_;
    const BtLinkStateCell& link_;
    std::optional<BtJobId> job_;
    std::size_t tries_ = 0;
    std::optional<core::Instant<core::ms>> due_;
};

}  // namespace bt1058
