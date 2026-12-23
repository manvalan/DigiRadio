// uses-cert: stamp-file GOLD 7DE4-E64F-F6F0-1A97
/// @file
/// Decorator of the boot self-test with the peripheral summary.

#include "diag/self_test_with_peripherals.hpp"

namespace diag {

/// The one place that says what the registry means for the confirm. Only a
/// pass is a pass; a refused registration wins over every outcome.
// uses-cert: stamp GOLD 36A2-F74D-606F-269E
boot::CheckResult confirmResultOf(Outcome outcome,
                                  Registrations registrations) noexcept
{
    if (registrations == Registrations::Refused) {
        return boot::CheckResult::Failed;
    }
    return outcome == Outcome::Passed ? boot::CheckResult::Passed
                                      : boot::CheckResult::NotRun;
}

// uses-cert: stamp GOLD 7A66-31CE-EA46-6EBC
SelfTestWithPeripherals::SelfTestWithPeripherals(
    boot::ISelfTestSource& inner, const DiagRegistry& registry) noexcept
    : inner_(inner), registry_(registry)
{
}

/// The inner report is a copy, so recording in it changes no source.
// uses-cert: stamp GOLD C66F-649C-4863-0825
boot::SelfTestReport SelfTestWithPeripherals::report() const
{
    boot::SelfTestReport report = inner_.report();
    const Outcome peripherals = registry_.summary();
    report.record(boot::CheckId::Peripherals,
                  confirmResultOf(peripherals, registry_.registrations()));
    if (peripherals == Outcome::Failed) {
        report.holdConfirm();
    }
    return report;
}

// uses-cert: stamp GOLD CA33-1521-8FD3-6ABA
void SelfTestWithPeripherals::recheck()
{
    inner_.recheck();
}

}  // namespace diag
