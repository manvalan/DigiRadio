// uses-cert: stamp-file GOLD 5431-62D3-61B0-CC7C
/// @file
/// The peripheral registry and the self-test the confirm policy reads, made
/// once the start knows which battery is declared.
#pragma once

#include <optional>

#include "boot/self_test_source.hpp"
#include "core/monotonic_clock.hpp"
#include "diag/diag_registry.hpp"
#include "diag/expected_checks.hpp"
#include "diag/self_test_with_peripherals.hpp"
#include "platform/platform_error.hpp"
#include "power/i_battery_fitment.hpp"

namespace composition {

/// The registry and the self-test with its peripheral summary, once built.
// uses-cert: stamp GOLD 916C-C231-2681-E7E3
struct StartedPeripherals {
    /// Builds the registry for the expected checks and the summary over it.
    StartedPeripherals(boot::ISelfTestSource& inner,
                       const core::IMonotonicClock& clock,
                       const diag::ExpectedChecks& expected) noexcept;

    /// The peripheral checks of this start.
    diag::DiagRegistry registry;
    /// The self-test plus the peripheral summary.
    diag::SelfTestWithPeripherals source;
};

/// What the confirm policy and the diagnostics read about the peripherals.
/// Which checks are expected depends on the declared battery, which is in
/// NVS: start() builds the registry once the start has read it. Before
/// start() the peripheral summary is NotRun, so nothing confirms.
// uses-cert: stamp GOLD E8D7-0B94-9A18-9ADB
class PeripheralDiagnostics final : public boot::ISelfTestSource {
public:
    /// Takes the boot self-test and the clock; both outlive this object.
    // uses-cert: stamp GOLD EFD6-2F56-C1EA-F62B
    PeripheralDiagnostics(boot::ISelfTestSource& inner,
                          const core::IMonotonicClock& clock) noexcept
        : inner_{inner}, clock_{clock}
    {
    }

    /// Builds the registry for the checks the declared battery and the parts
    /// of the image need. Called once, before any task reads the report.
    void start(power::BatteryFitted fitted, diag::FilesystemPart filesystem);

    /// Registers a peripheral check. Driver before start().
    [[nodiscard]] platform::PlatformStatus add(diag::PeripheralCheck check,
                                               const diag::IDiagCheck& source);

    /// The registry, or null before start().
    [[nodiscard]] const diag::DiagRegistry* registry() const noexcept;

    /// The self-test with the peripheral summary; before start() the summary
    /// is NotRun.
    [[nodiscard]] boot::SelfTestReport report() const override;

    /// Runs the self-test again.
    void recheck() override;

private:
    boot::ISelfTestSource& inner_;
    const core::IMonotonicClock& clock_;
    std::optional<StartedPeripherals> started_;
};

}  // namespace composition
