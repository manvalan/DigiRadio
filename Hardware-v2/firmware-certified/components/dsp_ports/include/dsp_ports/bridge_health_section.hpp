// uses-cert: stamp-file GOLD F42D-6AE3-E200-BE04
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
// uses-cert: stamp GOLD EB1B-5BA3-75A8-3CFE
class BridgeHealthSection final : public boot::IHealthSection {
public:
    /// The controller must outlive the section.
    // uses-cert: stamp GOLD C217-FCB8-2B36-FEAC
    explicit BridgeHealthSection(
        const dsp::BridgeController& control) noexcept
        : control_(control) {}

    /// "sigma_bridge".
    [[nodiscard]] std::string_view name() const override;

    /// {"bridge":state,"program":origin,"closed":last reason}.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const dsp::BridgeController& control_;
};

}  // namespace dsp_ports
