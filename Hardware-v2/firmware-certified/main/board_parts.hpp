// uses-cert: stamp-file GOLD 7ADF-60BF-0D85-279C
/// @file
/// Parts of the board that the start steps feed: the members of the health
/// route the web side owns, and the self-test with the platform steps.
#pragma once

#include "ble_maint/record_health_section.hpp"
#include "boot/run_condition.hpp"
#include "boot/recovery_section.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "boot_shell/periodic_task.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/app_identity_cache.hpp"
#include "composition/platform_steps.hpp"
#include "composition/power_side.hpp"
#include "diag/diag_registry.hpp"
#include "diag/expected_checks.hpp"
#include "diag/self_test_with_peripherals.hpp"
#include "platform_side.hpp"
#include "power_shell/nvs_analog_preference.hpp"
#include "power_shell/nvs_battery_fitment.hpp"

namespace firmware {

struct Foundations;
struct Link;
struct StorageSeams;

/// Members of the health route that the web side owns: the identity the
/// app reads, the recovery section and the password record section.
// uses-cert: stamp GOLD 41EB-1E3F-8177-3103
struct HealthMembers {
    /// Reads the running image and binds the recovery section to the
    /// safe-return state of the start.
    explicit HealthMembers(const Foundations& base);

    /// Identity the app reads in the card: image now, EEPROM identifier
    /// recorded by the start step that reads the EEPROM.
    composition::AppIdentityCache identity;
    /// "recovery" section of the health route, which holds it.
    boot::RecoverySection recovery;
    /// Health member of the password record, written by the BLE service.
    ble_maint::RecordHealthSection record;
};

/// What the self-test and the platform steps are built over.
// uses-cert: stamp GOLD 9F90-6407-2EE5-0009
struct DiagnosticsParts {
    /// NVS seam, read by the self-test.
    StorageSeams& storage;
    /// Persistence, link and platform.
    Foundations& base;
    /// Identity cache of the web side, where the EEPROM identifier goes.
    composition::AppIdentityCache& identity;
};

/// Self-test of the board and the platform steps of the start.
// uses-cert: stamp GOLD D947-79F0-EEBF-DEE5
struct Diagnostics {
    /// Builds the self-test, the registry and the platform steps.
    explicit Diagnostics(const DiagnosticsParts& parts);

    /// Self-test runner of chapter 1.
    boot_shell::SelfTestRunner checks;
    /// Checks this start expects: all of them until the start reads the
    /// declared battery, so nothing is left out by mistake.
    diag::ExpectedChecks expected;
    /// Registry of the peripheral checks. A peripheral that no step
    /// registered reads NotRun, so the image cannot confirm without it.
    diag::DiagRegistry registry;
    /// What the confirm policy reads: the runner plus the peripheral summary.
    diag::SelfTestWithPeripherals confirmChecks;
    /// Checks the platform steps record.
    composition::PlatformChecks platformChecks;
    /// The platform steps of the start.
    composition::PlatformSteps platformSteps;
};

/// The power stores and the power side: the declared battery, the stored
/// preference, the dispatcher of the preset token and the side itself.
// uses-cert: stamp GOLD 1ECB-55B3-5C5C-C038
struct PowerStores {
    /// Builds the stores over the NVS seam and the side over the platform.
    PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs);

    /// The declared battery, in NVS.
    power_shell::NvsBatteryFitment fitment;
    /// The automatic power-on preference, in NVS.
    power_shell::NvsAnalogPreference preference;
    /// Gives the token of the boot preset when the policy allows it.
    commands::CommandDispatcher dispatcher;
    /// Charge keeper, power monitor and analog control.
    composition::PowerSide side;
};

/// What the services task is built over.
// uses-cert: stamp GOLD A3FB-AAC3-69F5-EEC2
struct ServicesParts {
    /// The platform: charger, gauge, alert line and gate.
    PlatformSide& platform;
    /// NVS seam of the power stores.
    StorageSeams& storage;
    /// Heartbeats, clock, delay and task seam of the task.
    Link& link;
    /// Stop condition of the loop; the board never stops it.
    const boot::IRunCondition& run;
};

/// The services task and the power side it ticks.
// uses-cert: stamp GOLD 6E8E-9A45-60D1-F170
struct Services {
    /// Builds the power side and the task; starts nothing.
    explicit Services(const ServicesParts& parts);

    /// The power side.
    PowerStores power;
    /// The services loop, its own supervised task.
    boot_shell::PeriodicTask task;
};

}  // namespace firmware
