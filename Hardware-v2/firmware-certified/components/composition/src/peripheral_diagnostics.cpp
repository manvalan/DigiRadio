// uses-cert: stamp-file GOLD 2E4F-BF56-FCC6-E0D3
/// @file
/// The peripheral registry and the self-test the confirm policy reads, made
/// once the start knows which battery is declared.

#include "composition/peripheral_diagnostics.hpp"

#include <expected>

namespace composition {

// uses-cert: stamp GOLD 6F75-4477-65FE-0736
StartedPeripherals::StartedPeripherals(
    boot::ISelfTestSource& inner, const core::IMonotonicClock& clock,
    const diag::ExpectedChecks& expected) noexcept
    : registry(clock, expected), source(inner, registry)
{
}

// uses-cert: stamp GOLD C93F-37ED-368E-5AE2
void PeripheralDiagnostics::start(power::BatteryFitted fitted)
{
    started_.emplace(inner_, clock_, diag::expectedChecks(fitted));
}

// uses-cert: stamp GOLD F3A2-9CA2-64B4-51A0
platform::PlatformStatus PeripheralDiagnostics::add(
    diag::PeripheralCheck check, const diag::IDiagCheck& source)
{
    if (!started_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return started_->registry.add(check, source);
}

// uses-cert: stamp GOLD 9A59-E6C8-0BAA-68A4
const diag::DiagRegistry* PeripheralDiagnostics::registry() const noexcept
{
    return started_ ? &started_->registry : nullptr;
}

// uses-cert: stamp GOLD D1D9-53D6-2638-1534
boot::SelfTestReport PeripheralDiagnostics::report() const
{
    if (started_) {
        return started_->source.report();
    }
    boot::SelfTestReport report = inner_.report();
    report.record(boot::CheckId::Peripherals, boot::CheckResult::NotRun);
    return report;
}

// uses-cert: stamp GOLD B7F3-1E0A-2936-3C09
void PeripheralDiagnostics::recheck()
{
    inner_.recheck();
}

}  // namespace composition
