// uses-cert: stamp-file GOLD 2154-B09F-1A52-FDE0
/// @file
/// Completion of the board report with the radio member.

#include "radio_health/health_with_radio.hpp"

#include "radio_health/health_member.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 7480-A0A4-EAC9-A93C
HealthWithRadio::HealthWithRadio(
    const boot::IHealthSource& board,
    const radio::IRadioHealthSource& radio) noexcept
    : board_(board), radio_(radio)
{
}

// uses-cert: stamp GOLD 0658-8326-78F7-1051
boot::HealthReport HealthWithRadio::report() const
{
    boot::HealthReport report = board_.report();
    report.radio.tuner = renderRadioMember(radio_.health());
    return report;
}

}  // namespace radio_health
