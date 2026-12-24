// uses-cert: stamp-file GOLD 31AA-5A22-A860-11BA
/// @file
/// The upkeep of the services loop: the announcement on the local network
/// and the read of the release site on the long worker.
#include "wiring.hpp"

#include "services_constants.hpp"

namespace firmware {

/// The read of the site and the installer go to the worker of the long
/// routes, from the same loop as the announcement.
// uses-cert: stamp GOLD 0C30-965B-B00A-2BAD
UpkeepSide::UpkeepSide(const ServicesParts& parts, const ServicesViews& views)
    : mdns(views.stack),
      longWork(parts.link.tasks, parts.run),
      siteRead({views.system.confirmation.gate.image, parts.link.station,
                longWork.worker, views.siteJob}),
      recovery(parts, views, longWork.worker),
      reads(mdns.paced, siteRead),
      work(reads, recovery.schedule.paced)
{
}

/// The name is read from the station address once the stack runs.
// uses-cert: stamp GOLD 6F26-F9F5-D3EC-EEF9
MdnsSide::MdnsSide(const boot::NetworkStackStatusCell& stack) noexcept
    : announcement(api, mac, stack),
      paced(announcement, kMdnsRetryPeriod)
{
}

}  // namespace firmware
