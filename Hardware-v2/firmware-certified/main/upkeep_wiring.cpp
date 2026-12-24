// uses-cert: stamp-file GOLD 26EB-D0CE-79E5-E321
/// @file
/// The upkeep of the services loop: the announcement on the local network
/// and the read of the release site on the long worker.
#include "wiring.hpp"

#include "services_constants.hpp"

namespace firmware {

/// The read of the site goes to the worker of the long routes, from the same
/// loop as the announcement.
// uses-cert: stamp GOLD 449A-7B54-5BE6-794E
UpkeepSide::UpkeepSide(const ServicesParts& parts, const ServicesViews& views)
    : mdns(views.stack),
      longWork(parts.link.tasks, parts.run),
      siteRead({views.system.confirmation.gate.image, parts.link.station,
                longWork.worker, views.siteJob}),
      work(mdns.paced, siteRead)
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
