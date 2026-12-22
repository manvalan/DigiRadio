// uses-cert: stamp-file GOLD 00EA-997C-E471-344A
/// @file
/// Carries out the radio commands on the chip.
#pragma once

#include "radio/radio_publications.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/radio_health.hpp"

namespace radio {

/// Does what a command says. It does not ask about the analog side: the
/// service calls it only when the chip may be used.
// uses-cert: stamp GOLD 281C-E7BF-6695-D356
class CommandRunner {
public:
    /// The hardware must outlive the runner.
    explicit CommandRunner(RadioHardware& radio) noexcept;

    /// Carries out the command.
    [[nodiscard]] RadioStatus run(const RadioCommand& command);

    /// The DAB services and the FM RDS.
    [[nodiscard]] RadioPublications publications() const noexcept;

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

    RadioHardware& radio_;
};

}  // namespace radio
