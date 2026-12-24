// uses-cert: stamp-file GOLD CD94-DE1D-9608-3A0E
/// @file
/// Port of the configuration that follows BOOT.
#pragma once

#include <optional>

#include "radio/boot_deadline.hpp"
#include "radio/property_constants.hpp"
#include "radio/radio_error.hpp"
#include "radio/running_application.hpp"

namespace radio {

/// Configures an application that has just started.
// uses-cert: stamp GOLD 492F-3AA6-FA16-2C21
class IPostBootSetup {
public:
    /// Lets the concrete setup release its resources.
    virtual ~IPostBootSetup() = default;

    /// Configures the application within the boot limit.
    [[nodiscard]] virtual RadioStatus apply(
        const RunningApplication& application,
        const BootDeadline& deadline) = 0;

    /// Property the last apply stopped at, empty when it completed.
    [[nodiscard]] virtual std::optional<PropertyId> failedProperty()
        const noexcept = 0;
};

}  // namespace radio
