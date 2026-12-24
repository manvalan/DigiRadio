// uses-cert: stamp-file GOLD A492-8D24-A27C-B132
/// @file
/// Member "clock" of the health section of the services.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "core/monotonic_clock.hpp"
#include "svc/clock_view.hpp"
#include "svc_shell/sntp_time_source.hpp"

namespace svc_shell {

/// Shows whether the time is known, from whom, since when, and how the SNTP
/// client is. It reads cached values only.
// uses-cert: stamp GOLD F2E0-C712-F556-A1CD
class ClockHealthPart final : public boot::IHealthSection {
public:
    /// The view, the source and the monotonic clock must outlive the part.
    ClockHealthPart(const svc::IClockView& clock, const SntpTimeSource& sntp,
                    const core::IMonotonicClock& time);

    /// "clock".
    [[nodiscard]] boot::SectionName name() const override;

    /// Short enough for the share of the part.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const svc::IClockView& clock_;
    const SntpTimeSource& sntp_;
    const core::IMonotonicClock& time_;
};

}  // namespace svc_shell
