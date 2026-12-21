// uses-cert: stamp-file GOLD 88E1-B3AE-B9CF-5294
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
// uses-cert: stamp GOLD 8E39-9499-3D4C-ED43
class CommandRunner {
public:
    /// The collaborators must outlive the runner.
    CommandRunner(const RadioParts& parts, StoreState store) noexcept;

    /// Carries out the command.
    [[nodiscard]] RadioStatus run(const RadioCommand& command);

    /// The loaded DAB services.
    [[nodiscard]] std::optional<ServiceList> services() const noexcept;

    /// Adds band, boot and measures to the readings.
    void addReadings(RadioHealth& readings) const noexcept;

private:
    /// Boots the band.
    [[nodiscard]] RadioStatus apply(const command::Boot& boot);

    /// Boots FM when needed, then tunes.
    [[nodiscard]] RadioStatus apply(const command::TuneFm& tune);

    /// Boots DAB and sends the plan when needed, then tunes.
    [[nodiscard]] RadioStatus apply(const command::TuneDab& tune);

    /// Reads the services of the ensemble.
    [[nodiscard]] RadioStatus apply(const command::LoadServices& load);

    /// Starts a service of the list.
    [[nodiscard]] RadioStatus apply(const command::StartService& start);

    /// Stops the service that plays.
    [[nodiscard]] RadioStatus apply(const command::StopService& stop);

    /// Holds the chip in reset.
    [[nodiscard]] RadioStatus apply(const command::Shutdown& shutdown);

    RadioTuners tuners_;
    BandSwitch band_;
};

}  // namespace radio
