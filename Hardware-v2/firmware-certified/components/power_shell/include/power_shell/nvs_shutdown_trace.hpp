// uses-cert: stamp-file GOLD 9898-B6B2-04D6-422E
/// @file
/// The trace of the last battery shutdown, stored in NVS.
#pragma once

#include <optional>

#include "boot_shell/esp_nvs_api.hpp"
#include "platform/platform_error.hpp"
#include "power/ship_ports.hpp"

namespace power_shell {

/// The trace in the platform namespace, which the recovery does not erase,
/// as the eight bytes of encodeTrace. A missing or unreadable trace proves
/// nothing: it is not "no shutdown".
// uses-cert: stamp GOLD 079B-B398-9218-1D8D
class NvsShutdownTrace final : public power::IShutdownTrace {
public:
    /// Uses the NVS seam without opening it yet.
    // uses-cert: stamp GOLD 7573-8718-5C62-7890
    explicit NvsShutdownTrace(boot_shell::IEspNvsApi& nvs) noexcept
        : nvs_{nvs}
    {
    }

    /// Stores and commits the trace over the one before.
    [[nodiscard]] platform::PlatformStatus record(
        const power::ShutdownTrace& trace) override;

    /// The stored trace; nothing when none, short or not a trace.
    [[nodiscard]] std::optional<power::ShutdownTrace> last() const override;

private:
    boot_shell::IEspNvsApi& nvs_;
};

}  // namespace power_shell
