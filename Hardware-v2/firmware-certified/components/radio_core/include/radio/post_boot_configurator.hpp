// uses-cert: stamp-file GOLD C41E-CFB1-5C5A-C87B
/// @file
/// Sends the properties of a band to the chip.
#pragma once

#include <optional>

#include "radio/post_boot_plan.hpp"
#include "radio/post_boot_setup.hpp"
#include "radio/property.hpp"
#include "radio/si_transport.hpp"

namespace radio {

/// Sends every property of the PostBootPlan, the DAB front end from the
/// source, and stops at the first error.
// uses-cert: stamp GOLD 761D-F00E-3AEB-EDD9
class PostBootConfigurator final : public IPostBootSetup {
public:
    /// Both must outlive the configurator.
    PostBootConfigurator(SiTransport& transport,
                         const IVaractorSource& dab) noexcept;

    /// CommandRejected, Timeout (CTS or boot limit), ChipMute or Bus.
    [[nodiscard]] RadioStatus apply(const RunningApplication& application,
                                    const BootDeadline& deadline) override;

    /// Property the last apply stopped at, empty when it completed.
    [[nodiscard]] std::optional<PropertyId> failedProperty()
        const noexcept override;

private:
    /// Sends the properties of the band and checks the boot limit.
    [[nodiscard]] RadioStatus sendAll(Band band, const VaractorLine& dab,
                                      const BootDeadline& deadline);

    /// Sends one property and checks the boot limit.
    [[nodiscard]] RadioStatus send(const Property& property,
                                   const BootDeadline& deadline);

    SiTransport& transport_;
    const IVaractorSource& dab_;
    std::optional<PropertyId> failed_;
};

}  // namespace radio
