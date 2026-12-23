// uses-cert: stamp-file GOLD 84F2-317B-06A1-A1BB
/// @file
/// The read of the release site, submitted from a periodic task.
#pragma once

#include "boot/boot_state_query.hpp"
#include "boot/wifi.hpp"
#include "composition/site_read_job.hpp"
#include "composition/site_read_schedule.hpp"
#include "core/periodic.hpp"
#include "net_shell/background_job.hpp"

namespace composition {

/// Collaborators of the work, which must outlive it.
// uses-cert: stamp GOLD 0420-0574-4B19-A4FC
struct SiteReadParts {
    /// State of the running image: only a trial asks the site.
    const boot::IBootStateQuery& image;
    /// The station: nothing is asked before the network is up.
    const boot::IWifi& station;
    /// The slot of the long worker.
    net_shell::IJobSlot& slot;
    /// The read itself.
    SiteReadJob& job;
};

/// Submits the read while the image is on trial, the network is up and the
/// schedule says so. It never blocks: the read runs on the long worker.
// uses-cert: stamp GOLD 040D-B879-FBA6-DA3C
class SiteReadPeriodic final : public core::IPeriodic {
public:
    /// Binds the work to its collaborators.
    // uses-cert: stamp GOLD DAF0-2395-F356-DEF3
    explicit SiteReadPeriodic(SiteReadParts parts) noexcept : parts_(parts) {}

    /// Submits the read when it is due.
    void tick(core::Instant<core::ms> now) override;

private:
    /// Whether there is a trial to approve and a network to ask through.
    [[nodiscard]] bool canAsk() const;

    SiteReadParts parts_;
    SiteReadSchedule schedule_;
};

}  // namespace composition
