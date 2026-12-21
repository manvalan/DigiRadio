// uses-cert: stamp-file GOLD FA74-838A-C11E-DE12
/// @file
/// Health report of the board completed with the radio member.
#pragma once

#include "boot/health_source.hpp"
#include "radio/radio_health_source.hpp"

namespace radio_health {

/// Adds the radio to the report of another source. The composition root
/// puts one between the web health endpoint and the source of the board.
// uses-cert: stamp GOLD FE96-C7A8-E76B-4DBD
class HealthWithRadio final : public boot::IHealthSource {
public:
    /// Reads the sources it is given, which must outlive this one.
    HealthWithRadio(const boot::IHealthSource& board,
                    const radio::IRadioHealthSource& radio) noexcept;

    /// The report of the board with the radio member of this instant.
    [[nodiscard]] boot::HealthReport report() const override;

private:
    const boot::IHealthSource& board_;
    const radio::IRadioHealthSource& radio_;
};

}  // namespace radio_health
