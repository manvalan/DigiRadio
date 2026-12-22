// uses-cert: stamp-file GOLD 1E0F-5594-29BD-20B1
/// @file
/// Part "sleep" of the "services" health section.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "svc/sleep_ports.hpp"

namespace svc_shell {

/// Phase, seconds left and failed commands of the sleep.
// uses-cert: stamp GOLD 588E-C106-2F03-B143
class SleepHealthPart final : public boot::IHealthSection {
public:
    /// The control must outlive the part and answer from any task.
    explicit SleepHealthPart(const svc::ISleepControl& control) noexcept;

    /// "sleep".
    [[nodiscard]] std::string_view name() const override;

    /// Short enough for the share of the part.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const svc::ISleepControl& control_;
};

}  // namespace svc_shell
