// uses-cert: stamp-file GOLD 49A9-52F6-E951-7DF8
/// @file
/// Decorator of the boot self-test with the peripheral summary.

#include "diag/self_test_with_peripherals.hpp"

namespace diag {

/// The one place that says what the registry means for the confirm. Only a
/// pass is a pass; a refused or missing registration wins over every
/// outcome.
// uses-cert: stamp GOLD 8FF0-5D98-EF8C-1BAE
boot::CheckResult confirmResultOf(Outcome outcome,
                                  Registrations registrations,
                                  Coverage coverage) noexcept
{
    if (registrations == Registrations::Refused
        || coverage == Coverage::Missing) {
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
// uses-cert: stamp GOLD 66CA-4621-FDF8-4A74
boot::SelfTestReport SelfTestWithPeripherals::report() const
{
    boot::SelfTestReport report = inner_.report();
    const Outcome peripherals = registry_.summary();
    report.record(boot::CheckId::Peripherals,
                  confirmResultOf(peripherals, registry_.registrations(),
                                  registry_.coverage()));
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
