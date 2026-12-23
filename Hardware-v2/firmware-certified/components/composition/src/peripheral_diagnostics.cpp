// uses-cert: stamp-file GOLD 70F4-37AA-6324-87EA
/// @file
/// The peripheral registry and the self-test the confirm policy reads, made
/// once the start knows which battery is declared.

#include "composition/peripheral_diagnostics.hpp"

#include <expected>

namespace composition {

// uses-cert: stamp GOLD 5FCD-6748-EEEE-23B3
StartedPeripherals::StartedPeripherals(
    boot::ISelfTestSource& inner, const core::IMonotonicClock& clock,
    const diag::ExpectedChecks& expected) noexcept
    : registry(clock, expected), source(inner, registry)
{
}

// uses-cert: stamp GOLD A109-002E-EFC5-6137
void PeripheralDiagnostics::start(power::BatteryFitted fitted)
{
    started_.emplace(inner_, clock_, diag::expectedChecks(fitted));
}

// uses-cert: stamp GOLD 72BC-484D-8D7D-6562
platform::PlatformStatus PeripheralDiagnostics::add(
    diag::PeripheralCheck check, const diag::IDiagCheck& source)
{
    if (!started_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return started_->registry.add(check, source);
}

// uses-cert: stamp GOLD BD62-52DC-FAA2-E5C0
const diag::DiagRegistry* PeripheralDiagnostics::registry() const noexcept
{
    return started_ ? &started_->registry : nullptr;
}

// uses-cert: stamp GOLD 9255-516F-0C47-6CD9
boot::SelfTestReport PeripheralDiagnostics::report() const
{
    if (started_) {
        return started_->source.report();
    }
    boot::SelfTestReport report = inner_.report();
    report.record(boot::CheckId::Peripherals, boot::CheckResult::NotRun);
    return report;
}

// uses-cert: stamp GOLD C455-54E6-4BAF-9540
void PeripheralDiagnostics::recheck()
{
    inner_.recheck();
}

}  // namespace composition
