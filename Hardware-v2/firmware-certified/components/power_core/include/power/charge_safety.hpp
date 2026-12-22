// uses-cert: stamp-file GOLD 802C-5F12-C268-06C7
/// @file
/// Whether the start-up made the charging safe.
#pragma once

#include <optional>

#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"

namespace power {

/// Outcome of PowerBoot::run(), kept for the whole run of the device. It can
/// only be built from that outcome.
// uses-cert: stamp GOLD A37B-FB82-A7E6-078E
class ChargeSafety {
public:
    /// Takes the result of the start-up: safe when it succeeded.
    // uses-cert: stamp GOLD D736-DC01-69CD-565D
    [[nodiscard]] static ChargeSafety fromBoot(
        const platform::PlatformResult<StartupReport>& boot) noexcept
    {
        return boot.has_value() ? ChargeSafety{std::nullopt}
                                : ChargeSafety{boot.error()};
    }

    /// Error of the start-up; nothing when the charging is safe.
    // uses-cert: stamp GOLD 75EC-A225-833B-82B6
    [[nodiscard]] std::optional<platform::PlatformError> failure()
        const noexcept
    {
        return failure_;
    }

private:
    // uses-cert: stamp GOLD E83E-CF47-0439-FE7F
    explicit ChargeSafety(
        std::optional<platform::PlatformError> failure) noexcept
        : failure_{failure}
    {
    }

    std::optional<platform::PlatformError> failure_;
};

}  // namespace power
