// uses-cert: stamp-file GOLD 5D05-5801-66AE-ECAF
/// @file
/// Health report of the board completed with the radio member.
#pragma once

#include "boot/health_source.hpp"
#include "radio/radio_health_source.hpp"
#include "radio_health/radio_detail.hpp"

namespace radio_health {

/// Adds the radio to the report of another source. The composition root
/// puts one between each health endpoint and the source of the board: Full
/// for the web route, Brief for the maintenance BLE.
// uses-cert: stamp GOLD 8373-2CFF-C345-426F
class HealthWithRadio final : public boot::IHealthSource {
public:
    /// Reads the sources it is given, which must outlive this one, and
    /// writes the radio with that detail.
    HealthWithRadio(const boot::IHealthSource& board,
                    const radio::IRadioHealthSource& radio,
                    RadioDetail detail) noexcept;

    /// The report of the board with the radio member of this instant.
    [[nodiscard]] boot::HealthReport report() const override;

private:
    const boot::IHealthSource& board_;
    const radio::IRadioHealthSource& radio_;
    RadioDetail detail_;
};

}  // namespace radio_health
