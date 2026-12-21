// uses-cert: stamp-file GOLD F4AC-2180-8C8F-E6D6
/// @file
/// Health source that is bound after the objects that need it were built.
#pragma once

#include "boot/health_report.hpp"
#include "boot/health_source.hpp"

namespace boot_shell {

/// Forwards the health reads to a source bound later. The HTTP server answers
/// the health route through this bridge, while the board health source needs
/// the server: the bridge breaks that cycle of construction. Until a source is
/// bound, every read reports a zeroed health, which no decision accepts.
// uses-cert: stamp GOLD 00A3-4259-AFA3-956A
class HealthBridge final : public boot::IHealthSource {
public:
    /// Binds the source the reads are forwarded to; it must outlive the
    /// bridge.
    void bind(const boot::IHealthSource& source) noexcept;

    /// Health of the bound source, or a zeroed report when none is bound.
    [[nodiscard]] boot::HealthReport report() const override;

private:
    const boot::IHealthSource* source_ = nullptr;
};

}  // namespace boot_shell
