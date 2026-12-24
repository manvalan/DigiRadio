// uses-cert: stamp-file GOLD 0C68-FA6F-439A-EFE4
/// @file
/// Stamps the recalled station with the time it was chosen.

#include "svc/last_station_memory.hpp"

#include <expected>

namespace svc {

// uses-cert: stamp GOLD F1C1-0F90-BC87-FDA3
LastStationMemory::LastStationMemory(IListenerChoice& choice,
                                     const IMillisClock& clock)
    : choice_(choice), clock_(clock)
{
}

// uses-cert: stamp GOLD A1BA-2A1B-AA8D-DE8C
std::expected<void, PlaybackError> LastStationMemory::remember(
    const TuneTarget& target)
{
    return choice_.chooseStation(target, clock_.now());
}

}  // namespace svc
