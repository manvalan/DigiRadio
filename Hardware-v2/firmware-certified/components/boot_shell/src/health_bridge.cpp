// uses-cert: stamp-file GOLD 16A7-0F63-BA75-1B0A
/// @file
/// Forwarding of the health reads to the bound source.

#include "boot_shell/health_bridge.hpp"

namespace boot_shell {

/// Keeps the source; the binding is made once, before the server starts.
// uses-cert: stamp GOLD 8724-EAFB-4703-CA02
void HealthBridge::bind(const boot::IHealthSource& source) noexcept
{
    source_ = &source;
}

/// A read before the binding reports a zeroed health, so no check passes on
/// it by accident.
// uses-cert: stamp GOLD 006E-65CB-44E1-ACEA
boot::HealthReport HealthBridge::report() const
{
    if (source_ == nullptr) {
        return boot::HealthReport{};
    }
    return source_->report();
}

}  // namespace boot_shell
