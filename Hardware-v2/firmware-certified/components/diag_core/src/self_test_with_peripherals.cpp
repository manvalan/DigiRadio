// uses-cert: stamp-file GOLD 624A-B218-D9A2-F655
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
// uses-cert: stamp GOLD F102-43D8-4EB1-8CF8
boot::SelfTestReport SelfTestWithPeripherals::report() const
{
    boot::SelfTestReport report = inner_.report();
    report.record(boot::CheckId::Peripherals,
                  confirmResultOf(registry_.summary(),
                                  registry_.registrations(),
                                  registry_.coverage()));
    return report;
}

// uses-cert: stamp GOLD CA33-1521-8FD3-6ABA
void SelfTestWithPeripherals::recheck()
{
    inner_.recheck();
}

}  // namespace diag
