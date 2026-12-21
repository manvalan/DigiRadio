// uses-cert: stamp-file GOLD FE94-6B09-D01C-E98A
/// @file
/// Loopback probe of the HTTP server, which feeds the HttpLoopback self-test.
#pragma once

#include "boot/self_test_report.hpp"
#include "boot_shell/esp_http_api.hpp"

namespace boot_shell {

/// Sends one GET to the health route of the board and reports whether it
/// answered. The GET only reads: the health route changes no state.
// uses-cert: stamp GOLD 4420-BEB5-843D-791D
class HealthProbe final {
public:
    /// Probes through the HTTP seam, which must outlive the probe.
    explicit HealthProbe(const IEspHttpApi& http) noexcept;

    /// Passed when the health route answers OK, Failed otherwise.
    [[nodiscard]] boot::CheckResult probe() const;

private:
    const IEspHttpApi& http_;
};

}  // namespace boot_shell
