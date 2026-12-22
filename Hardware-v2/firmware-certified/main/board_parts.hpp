// uses-cert: stamp-file GOLD E019-A13A-EBBC-7093
/// @file
/// Parts of the board that the start steps feed: the members of the health
/// route the web side owns, and the self-test with the platform steps.
#pragma once

#include "ble_maint/record_health_section.hpp"
#include "boot/recovery_section.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "composition/app_identity_cache.hpp"
#include "composition/platform_steps.hpp"
#include "diag/diag_registry.hpp"
#include "diag/self_test_with_peripherals.hpp"

namespace firmware {

struct Foundations;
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
// uses-cert: stamp GOLD 396E-15B4-6CD0-EBCF
struct Diagnostics {
    /// Builds the self-test, the registry and the platform steps.
    explicit Diagnostics(const DiagnosticsParts& parts);

    /// Self-test runner of chapter 1.
    boot_shell::SelfTestRunner checks;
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

}  // namespace firmware
