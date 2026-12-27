// uses-cert: stamp-file GOLD 3CB8-A317-3B3A-871F
/// @file
/// Sends the properties of a band to the chip.
#pragma once

#include <optional>

#include "radio/post_boot_setup.hpp"
#include "radio/property.hpp"
#include "radio/property_writes.hpp"
#include "radio/si_transport.hpp"

namespace radio {

/// Sends every property of the PostBootPlan, then the writes of the trial
/// image when it has some, and stops at the first error.
// uses-cert: stamp GOLD CDA6-BB4A-A08E-A9AE
class PostBootConfigurator final : public IPostBootSetup {
public:
    /// The transport must outlive the configurator.
    explicit PostBootConfigurator(SiTransport& transport) noexcept;

    /// CommandRejected, Timeout (CTS or boot limit), ChipMute or Bus.
    [[nodiscard]] RadioStatus apply(const RunningApplication& application,
                                    const BootDeadline& deadline) override;

    /// Sends these writes after the plan of their band from now on. The
    /// writes, when not null, must outlive the configurator.
    void addAfterPlan(const IPropertyWrites* writes) noexcept;

    /// Property the last apply stopped at, empty when it completed.
    [[nodiscard]] std::optional<PropertyId> failedProperty()
        const noexcept override;

private:
    /// Sends one property and checks the boot limit.
    [[nodiscard]] RadioStatus send(const Property& property,
                                   const BootDeadline& deadline);

    /// Sends the writes kept for the band.
    [[nodiscard]] RadioStatus sendWrites(Band band,
                                         const BootDeadline& deadline);

    /// Sends one write and remembers it when it fails.
    [[nodiscard]] RadioStatus sendKept(const Property& property,
                                       const BootDeadline& deadline);

    SiTransport& transport_;
    std::optional<PropertyId> failed_;
    const IPropertyWrites* writes_ = nullptr;
};

}  // namespace radio
