// uses-cert: stamp-file GOLD 1288-1805-F139-0BE4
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

// uses-cert: stamp GOLD 83EE-42A6-285F-8926
void PeripheralDiagnostics::start(power::BatteryFitted fitted,
                                  diag::FilesystemPart filesystem)
{
    started_.emplace(inner_, clock_,
                     diag::expectedChecks(fitted, filesystem));
}

// uses-cert: stamp GOLD 87A5-4DEA-CB20-62F4
platform::PlatformStatus PeripheralDiagnostics::add(
    diag::PeripheralCheck check, const diag::IDiagCheck& source)
{
    if (!started_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return started_->registry.add(check, source);
}

// uses-cert: stamp GOLD 4873-80D3-8948-576B
const diag::DiagRegistry* PeripheralDiagnostics::registry() const noexcept
{
    return started_ ? &started_->registry : nullptr;
}

// uses-cert: stamp GOLD 36E4-65AF-9469-5923
boot::SelfTestReport PeripheralDiagnostics::report() const
{
    if (started_) {
        return started_->source.report();
    }
    boot::SelfTestReport report = inner_.report();
    report.record(boot::CheckId::Peripherals, boot::CheckResult::NotRun);
    return report;
}

// uses-cert: stamp GOLD C3D6-E469-B393-41F6
void PeripheralDiagnostics::recheck()
{
    inner_.recheck();
}

}  // namespace composition
