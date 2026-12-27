// uses-cert: stamp-file GOLD 83D0-75AB-5CB6-55D1
/// @file
/// The light sleep asked by the long press.
#include "composition/sleep_coordinator.hpp"

namespace composition {

// uses-cert: stamp GOLD B7B6-1B01-A61E-A65C
SleepCoordinator::SleepCoordinator(const SleepPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 86E8-8890-8786-1C8F
std::expected<void, power::SleepRefusal> SleepCoordinator::ask(
    core::Instant<core::ms> /*now*/)
{
    return {};
}

// uses-cert: stamp GOLD F04A-6A8E-F970-69E1
void SleepCoordinator::tick(core::Instant<core::ms> /*now*/) {}

// uses-cert: stamp GOLD B823-7A47-B3F0-E5B4
SleepPhase SleepCoordinator::phase() const noexcept
{
    return phase_;
}

// uses-cert: stamp GOLD 9313-3101-0EF6-6F50
std::optional<power::SleepRefusal> SleepCoordinator::lastRefusal()
    const noexcept
{
    return lastRefusal_;
}

// uses-cert: stamp GOLD D7E1-069B-DEAA-F53C
std::optional<SleepFailure> SleepCoordinator::lastFailure() const noexcept
{
    return lastFailure_;
}

}  // namespace composition
