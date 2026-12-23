// uses-cert: stamp-file GOLD 0148-4B94-5B4B-7AAA
/// @file
/// The upkeep of the services loop: the announcement on the local network
/// and the read of the release site on the long worker.
#include "wiring.hpp"

#include "services_constants.hpp"

namespace firmware {

/// The read of the site goes to the worker of the long routes, from the same
/// loop as the announcement.
// uses-cert: stamp GOLD C15B-8459-9E0A-D6AF
UpkeepSide::UpkeepSide(const ServicesParts& parts, const ServicesViews& views)
    : mdns(views.stack),
      longWork(parts.link.tasks, parts.run),
      siteRead({views.system.confirmation.gate.image, parts.link.station,
                longWork.worker, views.siteJob}),
      work(mdns.paced, siteRead)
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
