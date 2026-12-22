// uses-cert: stamp-file GOLD 34F4-4752-5FA4-2402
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
// uses-cert: stamp GOLD 37A4-0A89-B92D-29F8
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
