// uses-cert: stamp-file GOLD F58B-7913-A597-17C3
/// @file
/// Stamps the recalled station with the time it was chosen.

#include "svc/last_station_memory.hpp"

#include <expected>

namespace svc {

// uses-cert: stamp GOLD 137D-709D-68E2-3A9B
LastStationMemory::LastStationMemory(IListenerChoice& choice,
                                     const IMillisClock& clock)
    : choice_(choice), clock_(clock)
{
}

// uses-cert: stamp GOLD 3FE2-B015-29FE-EFB6
std::expected<void, PlaybackError> LastStationMemory::remember(
    const TuneTarget& target)
{
    return choice_.chooseStation(target, clock_.nowMs());
}

}  // namespace svc
