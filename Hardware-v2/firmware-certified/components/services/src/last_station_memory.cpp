// uses-cert: stamp-file GOLD 0C50-CB1D-B0AE-E675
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

// uses-cert: stamp GOLD 38DC-2027-E321-CF44
std::expected<void, PlaybackError> LastStationMemory::remember(
    const TuneTarget& target)
{
    return choice_.chooseStation(target, clock_.now());
}

}  // namespace svc
