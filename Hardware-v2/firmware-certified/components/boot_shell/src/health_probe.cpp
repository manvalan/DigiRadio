// uses-cert: stamp-file GOLD DC92-7051-A413-D1F9
/// @file
/// Loopback probe of the health route: one GET, one verdict.

#include "boot_shell/health_probe.hpp"

#include "boot/http_constants.hpp"
#include "boot/self_test_report.hpp"
#include "boot_shell/esp_http_api.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD B4A6-954F-DA57-8615
HealthProbe::HealthProbe(const IEspHttpApi& http) noexcept : http_(http) {}

// uses-cert: stamp GOLD 4739-5D99-2C54-D387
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
