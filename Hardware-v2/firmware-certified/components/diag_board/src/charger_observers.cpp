// uses-cert: stamp-file GOLD 0137-B43A-BC29-2781
/// @file
/// Fan out of a charger reading.

#include "diag_board/charger_observers.hpp"

namespace diag {

// uses-cert: stamp GOLD 7FCC-CCD2-536E-E81F
void ChargerObservers::onStatus(
    const platform::PlatformResult<power::ChargerStatus>& status,
    std::uint32_t nowMs)
{
    first_.onStatus(status, nowMs);
    second_.onStatus(status, nowMs);
}

}  // namespace diag
