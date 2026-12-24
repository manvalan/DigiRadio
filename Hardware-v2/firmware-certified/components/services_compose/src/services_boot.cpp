// uses-cert: stamp-file GOLD F7C0-99C6-CCC2-A477
/// @file
/// Order and independence of the start-up loads.

#include "compose/services_boot.hpp"

namespace compose {

// uses-cert: stamp GOLD 3F4B-37FA-7339-C9E1
ServicesBoot::ServicesBoot(BootStores stores) noexcept : stores_(stores) {}

// uses-cert: stamp GOLD FE73-79CC-B166-E974
BootReport ServicesBoot::run()
{
    // Two statements: the order of the loads does not depend on the
    // evaluation order of an initialiser.
    const LoadOutcome stations = loadStations();
    const LoadOutcome playback = loadPlayback();
    return {stations, playback};
}

// uses-cert: stamp GOLD 4AE9-3958-8C4B-2343
LoadOutcome ServicesBoot::loadStations()
{
    return stores_.stations.load() ? LoadOutcome::Ready : LoadOutcome::Failed;
}

// uses-cert: stamp GOLD 3C9D-E662-9A7D-CFD6
LoadOutcome ServicesBoot::loadPlayback()
{
    return stores_.playback.load() ? LoadOutcome::Ready : LoadOutcome::Failed;
}

}  // namespace compose
