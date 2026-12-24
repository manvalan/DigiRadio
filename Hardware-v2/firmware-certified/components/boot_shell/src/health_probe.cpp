// uses-cert: stamp-file GOLD 9697-D2B5-881D-F023
/// @file
/// Loopback probe of the health route: one GET, one verdict.

#include "boot_shell/health_probe.hpp"

#include "boot/http_constants.hpp"
#include "boot/self_test_report.hpp"
#include "boot_shell/esp_http_api.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD D4BF-C3AF-C203-2DC3
HealthProbe::HealthProbe(const IEspHttpApi& http) noexcept : http_(http) {}

// uses-cert: stamp GOLD 1EE7-56AB-3919-6231
boot::CheckResult HealthProbe::probe() const
{
    const auto status = http_.requestStatus(
        boot::kHttpPort.value().value(), boot::kHealthPath);
    if (status.has_value() && *status == boot::kHttpStatusOk) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::Failed;
}

}  // namespace boot_shell
