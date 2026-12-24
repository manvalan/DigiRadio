// uses-cert: stamp-file GOLD C3B9-226A-5280-B17D
/// @file
/// Decorator of the boot self-test with the peripheral summary.

#include "diag/self_test_with_peripherals.hpp"

namespace diag {

/// The one place that says what the registry means for the confirm. Only a
/// pass is a pass; a refused or missing registration wins over every
/// outcome.
// uses-cert: stamp GOLD DB9C-6B37-66A1-A02F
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

// uses-cert: stamp GOLD 4FD1-632B-2C2C-D011
SelfTestWithPeripherals::SelfTestWithPeripherals(
    boot::ISelfTestSource& inner, const DiagRegistry& registry) noexcept
    : inner_(inner), registry_(registry)
{
}

/// The inner report is a copy, so recording in it changes no source.
// uses-cert: stamp GOLD D0EA-C1CA-8FA0-AD5C
boot::SelfTestReport SelfTestWithPeripherals::report() const
{
    boot::SelfTestReport report = inner_.report();
    report.record(boot::CheckId::Peripherals,
                  confirmResultOf(registry_.summary(),
                                  registry_.registrations(),
                                  registry_.coverage()));
    return report;
}

// uses-cert: stamp GOLD FF74-7AEE-6FA0-CA30
void SelfTestWithPeripherals::recheck()
{
    inner_.recheck();
}

}  // namespace diag
