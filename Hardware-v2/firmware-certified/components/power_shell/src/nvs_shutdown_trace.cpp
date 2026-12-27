// uses-cert: stamp-file GOLD E2E2-07A1-C11C-5B9F
/// @file
/// Reads and writes of the shutdown trace: every session is closed on every
/// path.
#include "power_shell/nvs_shutdown_trace.hpp"

#include "boot_shell/nvs_namespaces.hpp"
#include "power/ship_mode.hpp"
#include "power_shell/power_shell_constants.hpp"

namespace power_shell {

// uses-cert: stamp GOLD 1E27-AA0E-3813-EC4B
platform::PlatformStatus NvsShutdownTrace::record(
    const power::ShutdownTrace& trace)
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    const power::ShutdownTraceBlob blob = power::encodeTrace(trace);
    const bool stored =
        nvs_.setBlob(*session, kShutdownTraceKey, blob).has_value() &&
        nvs_.commit(*session).has_value();
    nvs_.close(*session);
    if (!stored) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

// uses-cert: stamp GOLD 9275-B2F1-93DD-E507
std::optional<power::ShutdownTrace> NvsShutdownTrace::last() const
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadOnly);
    if (!session) {
        return std::nullopt;
    }
    power::ShutdownTraceBlob blob{};
    const auto read = nvs_.getBlob(*session, kShutdownTraceKey, blob);
    nvs_.close(*session);
    if (!read || *read != blob.size()) {
        return std::nullopt;
    }
    return power::decodeTrace(blob);
}

}  // namespace power_shell
