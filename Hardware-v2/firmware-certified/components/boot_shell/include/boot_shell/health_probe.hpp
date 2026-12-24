// uses-cert: stamp-file GOLD 68F2-CB25-2D1F-7F57
/// @file
/// Loopback probe of the HTTP server, which feeds the HttpLoopback self-test.
#pragma once

#include "boot/self_test_report.hpp"
#include "boot_shell/esp_http_api.hpp"

namespace boot_shell {

/// Sends one GET to the health route of the board and reports whether it
/// answered. The GET only reads: the health route changes no state.
// uses-cert: stamp GOLD 3880-1EAE-0DAD-A6BD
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
