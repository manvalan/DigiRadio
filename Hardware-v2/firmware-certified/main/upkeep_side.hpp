// uses-cert: stamp-file GOLD 7248-F12E-A2CC-C190
/// @file
/// The long worker and the slow works of the services loop that are not of
/// the services.
#pragma once

#include "boot/periodic_compose.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/idf_deferring_api.hpp"
#include "net_shell/idf_mdns_api.hpp"
#include "net_shell/idf_work_signal.hpp"
#include "net_shell/long_worker_task.hpp"
#include "recovery_wiring.hpp"
#include "composition/mdns_periodic.hpp"
#include "composition/site_read_periodic.hpp"
#include "composition/sta_mac.hpp"

namespace firmware {

struct ServicesParts;
struct ServicesViews;

/// The worker that completes the long routes and the way a request waits
/// for it.
// uses-cert: stamp GOLD 30EF-F99E-8CCE-904F
struct LongSide {
    /// Builds the worker over the board tasks; it starts with the API.
    LongSide(boot_shell::IEspTaskApi& tasks,
             const boot::IRunCondition& run) noexcept;

    /// Wakes the worker.
    net_shell::IdfWorkSignal signal;
    /// The task of the long work.
    net_shell::LongWorkerTask worker;
    /// Holds a request while it is completed.
    boot_shell::IdfDeferringApi deferring;
};

/// The announcement of the board on the local network, tried again at a slow
/// pace until it succeeds.
// uses-cert: stamp GOLD 0691-8953-B7BB-D4CD
struct MdnsSide {
    /// Builds the announcement over the status of the network stack.
    explicit MdnsSide(const boot::NetworkStackStatusCell& stack) noexcept;

    /// The mDNS responder.
    net_shell::IdfMdnsApi api;
    /// The station address the name is made of.
    composition::IdfStaMac mac;
    /// Announces once the stack runs.
    composition::MdnsPeriodic announcement;
    /// Spaces the attempts of the announcement.
    boot::ThrottledPeriodic paced;
};

/// The slow works of the services loop that are not of the services: the
/// announcement, the read of the release site and the installer of the
/// recovery image, with the long worker that runs them and the long routes.
// uses-cert: stamp GOLD 1CB7-6802-1311-CAC6
struct UpkeepSide {
    /// Builds them; starts nothing.
    UpkeepSide(const ServicesParts& parts, const ServicesViews& views);

    /// The announcement on the local network.
    MdnsSide mdns;
    /// The worker of the long routes and of the read of the site.
    LongSide longWork;
    /// Submits the read while the image is on trial and the network is up.
    composition::SiteReadPeriodic siteRead;
    /// The installer of the recovery image.
    RecoverySide recovery;
    /// The announcement, then the read.
    boot::PeriodicPair reads;
    /// Those two, then the installer.
    boot::PeriodicPair work;
};

}  // namespace firmware
