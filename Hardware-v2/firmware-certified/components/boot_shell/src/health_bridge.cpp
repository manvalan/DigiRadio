// uses-cert: stamp-file GOLD BA0E-7603-C5FD-5BB3
/// @file
/// Forwarding of the health reads to the bound source.

#include "boot_shell/health_bridge.hpp"

namespace boot_shell {

/// Keeps the source; the binding is made once, before the server starts.
// uses-cert: stamp GOLD 8F99-6516-A294-66D9
void HealthBridge::bind(const boot::IHealthSource& source) noexcept
{
    source_ = &source;
}

/// A read before the binding reports a zeroed health, so no check passes on
/// it by accident.
// uses-cert: stamp GOLD 4D04-BB83-C045-CF6F
boot::HealthReport HealthBridge::report() const
{
    if (source_ == nullptr) {
        return boot::HealthReport{};
    }
    return source_->report();
}

}  // namespace boot_shell
