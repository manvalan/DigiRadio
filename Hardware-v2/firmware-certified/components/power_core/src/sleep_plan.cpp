// uses-cert: stamp-file GOLD 52F1-3083-2FF6-1EE7
/// @file
/// The decision of the light sleep.
#include "power/sleep_plan.hpp"

namespace power {

// uses-cert: stamp GOLD 063C-B8B6-896D-609E
std::expected<SleepPlan, SleepRefusal> planSleep(
    const SleepFacts& /*facts*/) noexcept
{
    return SleepPlan{};
}

}  // namespace power
