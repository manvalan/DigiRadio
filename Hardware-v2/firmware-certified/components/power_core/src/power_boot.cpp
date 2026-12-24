// uses-cert: stamp-file GOLD 553F-9A67-8C22-7F7E
/// @file
/// Order of the power start-up.
#include "power/power_boot.hpp"

namespace power {

// uses-cert: stamp GOLD C3E2-E63E-F2BB-D7B3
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
