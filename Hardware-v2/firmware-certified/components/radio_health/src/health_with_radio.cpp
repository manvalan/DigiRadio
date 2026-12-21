// uses-cert: stamp-file GOLD 3A68-6EB1-0D25-DA76
/// @file
/// Completion of the board report with the radio member.

#include "radio_health/health_with_radio.hpp"

#include "radio_health/health_member.hpp"

namespace radio_health {

// uses-cert: stamp GOLD EE13-C289-5B6C-66A8
HealthWithRadio::HealthWithRadio(
    const boot::IHealthSource& board,
    const radio::IRadioHealthSource& radio,
    RadioDetail detail) noexcept
    : board_(board), radio_(radio), detail_(detail)
{
}

// uses-cert: stamp GOLD 752A-4C94-F29F-D5DA
boot::HealthReport HealthWithRadio::report() const
{
    boot::HealthReport report = board_.report();
    report.radio.tuner = renderRadioMember(radio_.health(), detail_);
    return report;
}

}  // namespace radio_health
