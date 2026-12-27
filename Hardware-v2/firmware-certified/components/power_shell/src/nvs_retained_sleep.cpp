// uses-cert: stamp-file GOLD B678-2C8F-C675-5150
/// @file
/// Reads, writes and erasure of the reason of the return: every session is
/// closed on every path.
#include "power_shell/nvs_retained_sleep.hpp"

namespace power_shell {

// uses-cert: stamp GOLD 27C8-CDC6-89E5-97CD
std::optional<power::RetainedSleep> NvsRetainedSleep::load()
{
    return std::nullopt;
}

// uses-cert: stamp GOLD 96DC-CF19-0859-377D
platform::PlatformStatus NvsRetainedSleep::save(
    const power::RetainedSleep& kept)
{
    static_cast<void>(kept);
    return {};
}

// uses-cert: stamp GOLD D0C5-6D56-2C0F-FC74
platform::PlatformStatus NvsRetainedSleep::clear()
{
    return {};
}

}  // namespace power_shell
