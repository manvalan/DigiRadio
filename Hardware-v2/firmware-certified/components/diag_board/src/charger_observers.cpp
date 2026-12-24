// uses-cert: stamp-file GOLD 9527-00B6-8452-AFAF
/// @file
/// Fan out of a charger reading.

#include "diag_board/charger_observers.hpp"

namespace diag {

// uses-cert: stamp GOLD 15B3-A51C-85E4-747C
void ChargerObservers::onStatus(
    const platform::PlatformResult<power::ChargerStatus>& status,
    std::uint32_t nowMs)
{
    first_.onStatus(status, nowMs);
    second_.onStatus(status, nowMs);
}

}  // namespace diag
