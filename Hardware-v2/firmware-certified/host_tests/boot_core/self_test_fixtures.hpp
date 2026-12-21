// uses-cert: stamp-file GOLD CF1B-4BA5-8AAB-12FD
/// @file
/// Shared fixtures of the self-test and boot policy host tests.
#pragma once

#include <array>

#include "boot/boot_constants.hpp"
#include "boot/self_test_report.hpp"

namespace fixtures {

/// Every check the boot path records, one entry per CheckId.
inline constexpr std::array<boot::CheckId, boot::kCheckCount> kAllChecks = {
    boot::CheckId::Nvs,          boot::CheckId::Wifi,
    boot::CheckId::HttpLoopback, boot::CheckId::TaskHeartbeat,
    boot::CheckId::GuardWrite,   boot::CheckId::SafeSlotPresent};

/// A report in which every check has passed.
// uses-cert: stamp GOLD 3067-D320-A2F0-35D8
inline boot::SelfTestReport passedReport()
{
    boot::SelfTestReport report;
    for (const auto check : kAllChecks) {
        report.record(check, boot::CheckResult::Passed);
    }
    return report;
}

}  // namespace fixtures
