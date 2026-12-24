// uses-cert: stamp-file GOLD 0AF3-9BD0-2FBF-AD0A
/// @file
/// Whether the start-up made the charging safe.
#pragma once

#include <optional>

#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"

namespace power {

/// Outcome of PowerBoot::run(), kept for the whole run of the device. It can
/// only be built from that outcome.
// uses-cert: stamp GOLD 720D-7015-29B3-C4E7
class ChargeSafety {
public:
    /// Takes the result of the start-up: safe when it succeeded.
    // uses-cert: stamp GOLD 3F6C-A29C-590E-6744
    [[nodiscard]] static ChargeSafety fromBoot(
        const platform::PlatformResult<StartupReport>& boot) noexcept
    {
        return boot.has_value() ? ChargeSafety{std::nullopt}
                                : ChargeSafety{boot.error()};
    }

    /// Error of the start-up; nothing when the charging is safe.
    // uses-cert: stamp GOLD B3FE-6CCF-0CD2-50FB
    [[nodiscard]] std::optional<platform::PlatformError> failure()
        const noexcept
    {
        return failure_;
    }

private:
    // uses-cert: stamp GOLD 5CDE-7352-46E4-7D2F
    explicit ChargeSafety(
        std::optional<platform::PlatformError> failure) noexcept
        : failure_{failure}
    {
    }

    std::optional<platform::PlatformError> failure_;
};

}  // namespace power
