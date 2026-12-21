// uses-cert: stamp-file GOLD 3073-94CF-5C8F-4893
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
// uses-cert: stamp GOLD C5E8-2673-B0FE-111E
class CommandRunner {
public:
    /// The collaborators must outlive the runner.
    CommandRunner(const RadioParts& parts, const StoreReport& store) noexcept;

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

    /// Measures the tuned channel again.
    [[nodiscard]] RadioStatus apply(const command::Refresh& refresh);

    /// Holds the chip in reset.
    [[nodiscard]] RadioStatus apply(const command::Shutdown& shutdown);

    RadioTuners tuners_;
    BandSwitch band_;
};

}  // namespace radio
