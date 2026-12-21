// uses-cert: stamp-file GOLD AC42-A2A2-408E-CAC1
/// @file
/// Linear fade-in in dB.

#include "svc/alarm_ramp.hpp"

#include <cstdint>

#include "svc/alarm_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD EEA4-E2E2-E2E6-28E3
int rampDb(int targetDb, std::uint32_t elapsedMs,
           std::uint32_t rampMs) noexcept
{
    if (elapsedMs >= rampMs || targetDb <= kAlarmRampStartDb) {
        return targetDb;
    }
    const auto span = static_cast<std::uint64_t>(
        static_cast<std::int64_t>(targetDb) - kAlarmRampStartDb);
    const std::uint64_t risen = span * elapsedMs / rampMs;
    return kAlarmRampStartDb + static_cast<int>(risen);
}

}  // namespace svc
