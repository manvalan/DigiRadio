// uses-cert: stamp-file GOLD 5105-F87C-5946-009D
/// @file
/// Sends the properties of a band to the chip.
#pragma once

#include <optional>

#include "radio/post_boot_setup.hpp"
#include "radio/property.hpp"
#include "radio/si_transport.hpp"

namespace radio {

/// Sends every property of the PostBootPlan and stops at the first error.
// uses-cert: stamp GOLD C0A3-5E59-61F6-0A73
class PostBootConfigurator final : public IPostBootSetup {
public:
    /// The transport must outlive the configurator.
    explicit PostBootConfigurator(SiTransport& transport) noexcept;

    /// CommandRejected, Timeout (CTS or boot limit), ChipMute or Bus.
    [[nodiscard]] RadioStatus apply(const RunningApplication& application,
                                    const BootDeadline& deadline) override;

    /// Property the last apply stopped at, empty when it completed.
    [[nodiscard]] std::optional<PropertyId> failedProperty()
        const noexcept override;

private:
    /// Sends one property and checks the boot limit.
    [[nodiscard]] RadioStatus send(const Property& property,
                                   const BootDeadline& deadline);

    SiTransport& transport_;
    std::optional<PropertyId> failed_;
};

}  // namespace radio
