// uses-cert: stamp-file GOLD D392-6D12-7D75-4A23
/// @file
/// Part "sleep" of the "services" health section.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "svc/sleep_ports.hpp"

namespace svc_shell {

/// Phase, seconds left and failed commands of the sleep.
// uses-cert: stamp GOLD 23B7-BC7B-8126-CF44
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
