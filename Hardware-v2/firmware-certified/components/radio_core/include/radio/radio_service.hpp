// uses-cert: stamp-file GOLD F146-2981-CC78-F50F
/// @file
/// The radio: one owner of the chip that takes commands and publishes its
/// health.
#pragma once

#include <optional>

#include "radio/alive.hpp"
#include "radio/analog_window.hpp"
#include "radio/calibration_outcome.hpp"
#include "radio/chip_work.hpp"
#include "radio/command_runner.hpp"
#include "radio/radio_operations.hpp"
#include "radio/health_box.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/radio_brief.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_health.hpp"
#include "radio/radio_health_source.hpp"
#include "radio/radio_parts.hpp"
#include "radio/radio_publications.hpp"

namespace radio {

/// How a command went, with the health right after it.
// uses-cert: stamp GOLD 1CF2-B4BB-F1FC-CB5A
struct CommandStatus {
    /// Ok, or why the command failed.
    RadioStatus outcome;
    /// The health published after the command.
    RadioHealth health;
    /// What a calibration command answered; empty for the others.
    std::optional<CalibrationOutcome> calibration{};
};

/// Single owner of the transport and the tuners: construct it and call
/// handle() on one task only; health() and brief() may be called from any
/// task. About 7 KB with the tuners: keep it static. It never powers the
/// analog side.
// uses-cert: stamp GOLD 3020-7662-E471-ABCA
class RadioService final
    : public IRadioHealthSource, public IRadioBriefState {
public:
    /// Makes the first choice of the images and publishes the first health.
    /// Uses neither the bus nor the lines.
    explicit RadioService(const RadioParts& parts);

    /// Carries out one command, publishes the health and beats. AnalogOff,
    /// without using the bus, for every command but Shutdown while the
    /// analog side is off; the chip is then held in reset and forgotten.
    /// The same happens first when the analog side was powered again since
    /// the last command, and after a command during which it dropped or was
    /// powered again: that command is AnalogOff too, whatever it did. After
    /// ChipMute or Bus a booted chip is held in reset and forgotten, so the
    /// next command that needs it boots it again. During a scan a command
    /// of a person ends it; a tune of the resume is refused Busy without
    /// touching the chip and the scan goes on.
    [[nodiscard]] CommandStatus handle(const RadioCommand& command);

    /// Lends the chip to a periodic job, only for the task that calls
    /// handle(). AnalogOff, without running it, while the analog side is off
    /// or was powered again since the last command; the chip is then held in
    /// reset and forgotten. So it is after a job during which the section
    /// dropped. The outcome of the job is not the last error of the health.
    [[nodiscard]] RadioStatus poll(IChipWork& work);

    /// The services and the RDS, copies of about 3 KB. Only for the task
    /// that calls handle().
    [[nodiscard]] RadioPublications publications() const noexcept;

    /// Whether a scan runs and needs turns (command::AdvanceScan).
    [[nodiscard]] ScanActivity scanActivity() const noexcept;

    /// The health as last published.
    [[nodiscard]] RadioHealth health() const override;

    /// The radio in one letter, Booting while handle() boots the chip.
    [[nodiscard]] RadioBrief brief() const override;

private:
    /// Runs the command, unless the analog side forbids it.
    [[nodiscard]] RadioStatus gated(
        const RadioCommand& command,
        std::optional<CalibrationOutcome>& calibration);

    /// Gives the command to the runner or to the calibrator.
    [[nodiscard]] RadioStatus execute(
        const RadioCommand& command,
        std::optional<CalibrationOutcome>& calibration);

    /// Holds the chip in reset, forgets it and opens the window of now.
    void forgetChip();

    /// Forgets a booted chip that this outcome shows as out of reach.
    void forgetUnreachableChip(const RadioStatus& outcome);

    /// Publishes what is known now.
    void publish();

    AnalogWindow& window_;
    IAlive& alive_;
    const CrystalSettings& crystal_;
    HealthBox box_;
    RadioHardware hardware_;
    CommandRunner runner_;
    RadioOperations operations_;
};

}  // namespace radio
