// uses-cert: stamp-file GOLD 7BD6-FA57-693F-63A4
/// @file
/// The start steps of the platform: safe power, safe charge, identifier.
#pragma once

#include "composition/app_identity_cache.hpp"
#include "composition/step_check.hpp"
#include "power/power_boot.hpp"
#include "storage/eeprom24.hpp"

namespace composition {

/// The checks the platform steps record, one for each diag entry.
// uses-cert: stamp GOLD 4F77-D6CB-64F5-8842
struct PlatformChecks {
    /// The charger: safe charge configured and read back.
    StepCheck charger;
    /// The factory identifier of the EEPROM.
    StepCheck eui64;
};

/// What the steps run on; every part outlives the steps.
// uses-cert: stamp GOLD 4F19-745F-7C8A-3CA9
struct PlatformStepParts {
    /// Safe power of the analog domain, then the safe charge.
    power::PowerBoot& power;
    /// The EEPROM that holds the identifier.
    storage::Eeprom24& eeprom;
    /// Where the outcome of each step goes.
    PlatformChecks& checks;
    /// Where the identifier goes for the health card.
    AppIdentityCache& identity;
};

/// Runs the platform steps of the start in order: the power boot (analog
/// domain off and floated, charge configured and left off), then the read
/// of the identifier. Each step runs even when an earlier one failed, and
/// each outcome goes to its check; nothing here confirms the image or
/// switches the analog domain on, and nothing is written to the EEPROM.
// uses-cert: stamp GOLD 7FDD-F4E2-AF47-5C05
class PlatformSteps {
public:
    /// Keeps the parts.
    explicit PlatformSteps(const PlatformStepParts& parts) noexcept;

    /// Runs the steps once, in the start, before the tasks.
    void run();

    /// The outcome of the power boot; Driver before run().
    [[nodiscard]] const platform::PlatformResult<power::StartupReport>&
    startup() const noexcept;

private:
    PlatformStepParts parts_;
    platform::PlatformResult<power::StartupReport> startup_;
};

}  // namespace composition
