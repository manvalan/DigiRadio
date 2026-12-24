// uses-cert: stamp-file GOLD CD82-DCD1-58E3-2454
/// @file
/// The upkeep of the services loop: the announcement on the local network
/// and the read of the release site on the long worker.
#include "wiring.hpp"

#include "services_constants.hpp"

namespace firmware {

/// The read of the site and the installer go to the worker of the long
/// routes, from the same loop as the announcement.
// uses-cert: stamp GOLD DCFC-F007-981E-FC31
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
// uses-cert: stamp GOLD 2C6E-13D1-AD55-39B6
MdnsSide::MdnsSide(const boot::NetworkStackStatusCell& stack) noexcept
    : announcement(api, mac, stack),
      paced(announcement, kMdnsRetryPeriod)
{
}

}  // namespace firmware
