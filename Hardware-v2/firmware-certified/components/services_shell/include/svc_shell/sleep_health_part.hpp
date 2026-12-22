// uses-cert: stamp-file GOLD 306C-D30A-5EE7-86B9
/// @file
/// Part "sleep" of the "services" health section.
#pragma once

#include <optional>
#include <string>

#include "boot/health_section.hpp"
#include "svc/sleep_ports.hpp"

namespace svc_shell {

/// Phase, seconds left and failed commands of the sleep.
// uses-cert: stamp GOLD 466B-678C-6CB7-68CA
class SleepHealthPart final : public boot::IHealthSection {
public:
    /// The control must outlive the part and answer from any task.
    explicit SleepHealthPart(const svc::ISleepControl& control) noexcept;

    /// "sleep".
    [[nodiscard]] boot::SectionName name() const override;

    /// Short enough for the share of the part.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const svc::ISleepControl& control_;
};

}  // namespace svc_shell
