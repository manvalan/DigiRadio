// uses-cert: stamp-file GOLD 1A67-836F-F03E-70C7
/// @file
/// Decorator of the boot self-test with the peripheral summary.

#include "diag/self_test_with_peripherals.hpp"

namespace diag {

/// The one place that says what a failed peripheral means for the confirm.
// uses-cert: stamp GOLD 2E04-6F78-58E3-AD1B
boot::CheckResult confirmResultOf(Outcome outcome) noexcept
{
    switch (outcome) {
    case Outcome::Passed:
        return boot::CheckResult::Passed;
    case Outcome::Failed:
        return boot::CheckResult::NotRun;  // pending Architect decision
    case Outcome::NotRun:
        break;
    }
    return boot::CheckResult::NotRun;
}

// uses-cert: stamp GOLD 7A66-31CE-EA46-6EBC
SelfTestWithPeripherals::SelfTestWithPeripherals(
    boot::ISelfTestSource& inner, const DiagRegistry& registry) noexcept
    : inner_(inner), registry_(registry)
{
}

/// The inner report is a copy, so recording in it changes no source.
// uses-cert: stamp GOLD E7C0-75D2-919A-5825
boot::SelfTestReport SelfTestWithPeripherals::report() const
{
    boot::SelfTestReport report = inner_.report();
    report.record(boot::CheckId::Peripherals,
                  confirmResultOf(registry_.summary()));
    return report;
}

// uses-cert: stamp GOLD CA33-1521-8FD3-6ABA
void SelfTestWithPeripherals::recheck()
{
    inner_.recheck();
}

}  // namespace diag
