// uses-cert: stamp-file GOLD 94F2-48FE-482D-5442
/// @file
/// Order and independence of the start-up loads.

#include "compose/services_boot.hpp"

namespace compose {

// uses-cert: stamp GOLD D334-3158-5455-7AB1
ServicesBoot::ServicesBoot(BootStores stores) noexcept : stores_(stores) {}

// uses-cert: stamp GOLD 06EE-B978-1BA7-10BF
BootReport ServicesBoot::run()
{
    // Two statements: the order of the loads does not depend on the
    // evaluation order of an initialiser.
    const LoadOutcome stations = loadStations();
    const LoadOutcome playback = loadPlayback();
    return {stations, playback};
}

// uses-cert: stamp GOLD EE6F-AFA4-F65A-1D91
LoadOutcome ServicesBoot::loadStations()
{
    return stores_.stations.load() ? LoadOutcome::Ready : LoadOutcome::Failed;
}

// uses-cert: stamp GOLD B984-91C5-DC6F-5B34
LoadOutcome ServicesBoot::loadPlayback()
{
    return stores_.playback.load() ? LoadOutcome::Ready : LoadOutcome::Failed;
}

}  // namespace compose
