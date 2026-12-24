// uses-cert: stamp-file GOLD 5520-839F-9D19-9898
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
// uses-cert: stamp GOLD BA25-ABA8-F888-CB83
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
// uses-cert: stamp GOLD 47F3-6E75-18D3-F1BD
class SiteReadPeriodic final : public core::IPeriodic {
public:
    /// Binds the work to its collaborators.
    // uses-cert: stamp GOLD C01C-A68B-0E29-0064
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
