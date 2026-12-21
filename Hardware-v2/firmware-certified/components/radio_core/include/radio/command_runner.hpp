// uses-cert: stamp-file GOLD BAB2-9063-65F1-B7EC
/// @file
/// Carries out the radio commands on the chip.
#pragma once

#include "radio/band_switch.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_health.hpp"
#include "radio/radio_parts.hpp"
#include "radio/radio_tuners.hpp"
#include "radio/store_report.hpp"

namespace radio {

/// Does what a command says. It does not ask about the analog side: the
/// service calls it only when the chip may be used.
// uses-cert: stamp GOLD BE55-E292-3EC2-FB6D
class CommandRunner {
public:
    /// The collaborators must outlive the runner.
    CommandRunner(const RadioParts& parts, StoreState store) noexcept;

    /// Carries out the command.
    [[nodiscard]] RadioStatus run(const RadioCommand& command);

    /// Adds band, boot and measures to the readings.
    void addReadings(RadioHealth& readings) const noexcept;

private:
    /// Boots the band.
    [[nodiscard]] RadioStatus apply(const command::Boot& boot);

    /// Boots FM when needed, then tunes.
    [[nodiscard]] RadioStatus apply(const command::TuneFm& tune);

    /// Boots DAB and sends the plan when needed, then tunes.
    [[nodiscard]] RadioStatus apply(const command::TuneDab& tune);

    /// Holds the chip in reset.
    [[nodiscard]] RadioStatus apply(const command::Shutdown& shutdown);

    RadioTuners tuners_;
    BandSwitch band_;
};

}  // namespace radio
