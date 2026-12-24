// uses-cert: stamp-file GOLD 5B93-9C41-6042-9B37
/// @file
/// Health member of the SigmaStudio+ bridge.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "dsp/bridge_controller.hpp"

namespace dsp_ports {

/// Tells whether the bridge is open and whether an external program may be
/// on the DSP. It reads the controller only, never the bus.
// uses-cert: stamp GOLD D2FF-8235-E223-B9E3
class BridgeHealthSection final : public boot::IHealthSection {
public:
    /// The controller must outlive the section.
    // uses-cert: stamp GOLD E912-71BB-B8C9-0E13
    explicit BridgeHealthSection(
        const dsp::BridgeController& control) noexcept
        : control_(control) {}

    /// "sigma_bridge".
    [[nodiscard]] boot::SectionName name() const override;

    /// {"bridge":state,"program":origin,"closed":last reason}.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const dsp::BridgeController& control_;
};

}  // namespace dsp_ports
