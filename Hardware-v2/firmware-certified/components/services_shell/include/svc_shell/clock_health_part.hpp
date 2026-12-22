// uses-cert: stamp-file GOLD A06C-BE20-9FCF-02A7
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
// uses-cert: stamp GOLD 26B6-55F8-4174-C26D
class ClockHealthPart final : public boot::IHealthSection {
public:
    /// The view, the source and the monotonic clock must outlive the part.
    ClockHealthPart(const svc::IClockView& clock, const SntpTimeSource& sntp,
                    const core::IMonotonicClock& time);

    [[nodiscard]] std::string_view name() const override;

    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const svc::IClockView& clock_;
    const SntpTimeSource& sntp_;
    const core::IMonotonicClock& time_;
};

}  // namespace svc_shell
