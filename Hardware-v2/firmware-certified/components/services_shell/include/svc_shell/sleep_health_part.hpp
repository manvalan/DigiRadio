// uses-cert: stamp-file GOLD 3A4D-C59D-E1E8-6D43
/// @file
/// Part "sleep" of the "services" health section.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "svc/sleep_ports.hpp"

namespace svc_shell {

/// Phase, seconds left and failed commands of the sleep.
// uses-cert: stamp GOLD A18C-083E-07D9-BCF1
class SleepHealthPart final : public boot::IHealthSection {
public:
    /// The control must outlive the part and answer from any task.
    explicit SleepHealthPart(const svc::ISleepControl& control) noexcept;

    /// "sleep".
    [[nodiscard]] boot::SectionName name() const override;

    /// Short enough for the share of the part.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const svc::ISleepControl& control_;
};

}  // namespace svc_shell
