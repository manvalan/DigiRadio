// uses-cert: stamp-file GOLD CE86-6FD2-924D-CE68
/// @file
/// Order of the power start-up.
#include "power/power_boot.hpp"

namespace power {

// uses-cert: stamp GOLD 567A-925D-67B7-2A9F
platform::PlatformResult<StartupReport> PowerBoot::run()
{
    const platform::PlatformStatus safe = parts_.gate.bootSafe();
    const auto report = parts_.charger.configureSafeCharge(parts_.limit);
    if (!safe.has_value()) {
        return std::unexpected(safe.error());
    }
    return report;
}

}  // namespace power
