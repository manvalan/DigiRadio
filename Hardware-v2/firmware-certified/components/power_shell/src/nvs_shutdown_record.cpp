// uses-cert: stamp-file GOLD DDF3-5A9B-D5FF-BC4C
/// @file
/// Reads and writes of the cause of the last shutdown: every session is
/// closed on every path.
#include "power_shell/nvs_shutdown_record.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"

namespace power_shell {

namespace {

/// A namespace or key never written means no shutdown.
// uses-cert: stamp GOLD FBB7-5EB6-500E-3BD6
std::expected<power::ShutdownCause, platform::PlatformError> noneOrFailure(
    boot_shell::EspCode code) noexcept
{
    if (code == boot_shell::kEspErrNvsNotFound) {
        return power::ShutdownCause::None;
    }
    return std::unexpected(platform::PlatformError::Driver);
}

}  // namespace

// uses-cert: stamp GOLD DDCD-139D-8783-A55A
platform::PlatformStatus NvsShutdownRecord::load()
{
    const auto stored = read();
    if (!stored) {
        return std::unexpected(stored.error());
    }
    found_ = *stored;
    if (*stored == power::ShutdownCause::None) {
        return {};
    }
    return record(power::ShutdownCause::None);
}

// uses-cert: stamp GOLD 3E35-5929-7A71-0AAE
platform::PlatformStatus NvsShutdownRecord::record(
    power::ShutdownCause cause)
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    const bool stored =
        nvs_.setU8(*session, kShutdownCauseKey, storedValueOf(cause))
            .has_value() &&
        nvs_.commit(*session).has_value();
    nvs_.close(*session);
    if (!stored) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

// uses-cert: stamp GOLD 6215-7954-51D2-E455
power::ShutdownCause NvsShutdownRecord::last() const
{
    return found_;
}

std::expected<power::ShutdownCause, platform::PlatformError>
// uses-cert: stamp GOLD F1BE-608D-3A26-DDC7
NvsShutdownRecord::read() const
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadOnly);
    if (!session) {
        return noneOrFailure(session.error());
    }
    const auto stored = nvs_.getU8(*session, kShutdownCauseKey);
    nvs_.close(*session);
    if (!stored) {
        return noneOrFailure(stored.error());
    }
    return causeOf(*stored);
}

}  // namespace power_shell
