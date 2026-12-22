// uses-cert: stamp-file GOLD 2495-5141-D87A-2E72
/// @file
/// The radio: one owner of the chip that takes commands and publishes its
/// health.
#pragma once

#include <optional>

#include "radio/alive.hpp"
#include "radio/analog_window.hpp"
#include "radio/command_runner.hpp"
#include "radio/health_box.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/radio_brief.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_health.hpp"
#include "radio/radio_health_source.hpp"
#include "radio/radio_parts.hpp"

namespace radio {

/// How a command went, with the health right after it.
// uses-cert: stamp GOLD E894-4E3A-F75A-CF5E
struct CommandStatus {
    /// Ok, or why the command failed.
    RadioStatus outcome;
    /// The health published after the command.
    RadioHealth health;
};

/// Single owner of the transport and the tuners: construct it and call
/// handle() on one task only; health() and brief() may be called from any
/// task. About 7 KB with the tuners: keep it static. It never powers the
/// analog side.
// uses-cert: stamp GOLD 28C9-63BA-9F9D-B8D1
class RadioService final
    : public IRadioHealthSource, public IRadioBriefState {
public:
    /// Reads the whole image store once (kStoreScratchBytes of stack) and
    /// publishes the first health. Uses neither the bus nor the lines.
    explicit RadioService(const RadioParts& parts);

    /// Carries out one command, publishes the health and beats. AnalogOff,
    /// without using the bus, for every command but Shutdown while the
    /// analog side is off; the chip is then held in reset and forgotten.
    /// The same happens first when the analog side was powered again since
    /// the last command, and after a command during which it dropped or was
    /// powered again: that command is AnalogOff too, whatever it did. After
    /// ChipMute or Bus a booted chip is held in reset and forgotten, so the
    /// next command that needs it boots it again.
    [[nodiscard]] CommandStatus handle(const RadioCommand& command);

    /// The DAB services read since the last tune, a copy of about 2 KB.
    /// Only for the task that calls handle().
    [[nodiscard]] std::optional<ServiceList> services() const noexcept;

    /// The health as last published.
    [[nodiscard]] RadioHealth health() const override;

    /// The radio in one letter, Booting while handle() boots the chip.
    [[nodiscard]] RadioBrief brief() const override;

private:
    /// Runs the command, unless the analog side forbids it.
    [[nodiscard]] RadioStatus gated(const RadioCommand& command);

    /// Forgets the chip after a new power-on.
    void forgetAfterPowerCycle();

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
};

}  // namespace radio
