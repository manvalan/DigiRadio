// uses-cert: stamp-file GOLD 8E82-F5B4-3709-38FB
/// @file
/// The radio service.

#include "radio/radio_service.hpp"

#include <array>
#include <cstdint>
#include <variant>

#include "radio/scan_commands.hpp"
#include "radio/service_constants.hpp"
#include "radio/store_inspector.hpp"

namespace radio {

namespace {

/// Whether the outcome says that the chip can no longer be talked to.
// uses-cert: stamp GOLD 83C0-0023-5F06-0BC1
bool isUnreachable(const RadioStatus& outcome)
{
    return !outcome && (outcome.error() == RadioError::ChipMute ||
                        outcome.error() == RadioError::Bus);
}

/// Whether a command leaves the last failure as it is when it works.
// uses-cert: stamp GOLD F6CE-689B-B434-F0E9
bool isSideCommand(const RadioCommand& command)
{
    return std::holds_alternative<command::Refresh>(command) ||
           std::holds_alternative<command::Calibration>(command) ||
           std::holds_alternative<command::AdvanceScan>(command);
}

/// Whether the command of a user takes the radio from a scan.
// uses-cert: stamp GOLD C7A2-BD20-26FA-B625
bool takesOver(const RadioCommand& command)
{
    return !isScanCommand(command) && !isSideCommand(command);
}

}  // namespace

// uses-cert: stamp GOLD E4C9-9CC2-5999-B203
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      crystal_(parts.operations.calibration.settings),
      box_(parts.images.choose()),
      hardware_(parts, box_),
      runner_(hardware_),
      operations_(hardware_, parts.operations)
{
    publish();
}

// uses-cert: stamp GOLD 0A03-0E91-313E-2C5A
CommandStatus RadioService::handle(const RadioCommand& command)
{
    // A new power-on leaves a chip that knows nothing.
    if (!window_.isCurrent()) {
        forgetChip();
    }
    std::optional<CalibrationOutcome> calibration;
    const RadioStatus outcome = gated(command, calibration);
    forgetUnreachableChip(outcome);
    // A refresh, a calibration or a turn of a scan that works says
    // nothing about the command that failed.
    if (isSideCommand(command)) {
        box_.noteFailure(outcome);
    } else {
        box_.record(outcome);
    }
    publish();
    alive_.beat();
    return {outcome, box_.health(), calibration};
}

// uses-cert: stamp GOLD 7AA8-A683-0744-4705
RadioStatus RadioService::poll(IChipWork& work)
{
    RadioStatus outcome = std::unexpected(RadioError::AnalogOff);
    if (window_.isUsable()) {
        outcome = work.run(hardware_);
    }
    if (window_.isUsable()) {
        forgetUnreachableChip(outcome);
    } else {
        forgetChip();
        outcome = std::unexpected(RadioError::AnalogOff);
    }
    publish();
    return outcome;
}

// uses-cert: stamp GOLD D6E5-ECC8-F164-A75E
RadioPublications RadioService::publications() const noexcept
{
    return runner_.publications();
}

// uses-cert: stamp GOLD C519-0CB4-0D7E-645E
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 1C43-7B36-02F2-118A
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD 6320-122F-2156-354E
RadioStatus RadioService::gated(
    const RadioCommand& command,
    std::optional<CalibrationOutcome>& calibration)
{
    if (std::holds_alternative<command::Shutdown>(command)) {
        // The user wins over a scan; the chip is about to be in reset.
        operations_.scans().drop();
        return runner_.run(command);
    }
    if (window_.isUsable()) {
        const RadioStatus outcome = execute(command, calibration);
        // Read again: a drop during the command leaves nothing to trust,
        // not even a success.
        if (window_.isUsable()) {
            return outcome;
        }
    }
    forgetChip();
    if (std::holds_alternative<command::Calibration>(command)) {
        calibration = std::unexpected(XtalError::AnalogOff);
    }
    return std::unexpected(RadioError::AnalogOff);
}

// uses-cert: stamp GOLD 2103-5314-7861-25DE
RadioStatus RadioService::execute(
    const RadioCommand& command,
    std::optional<CalibrationOutcome>& calibration)
{
    if (isScanCommand(command)) {
        return ScanCommands(operations_.scans()).run(command);
    }
    if (const auto* request = std::get_if<command::Calibration>(&command)) {
        return operations_.calibrate(*request, calibration);
    }
    if (takesOver(command)) {
        operations_.scans().discard();
    }
    return runner_.run(command);
}

// uses-cert: stamp GOLD 6480-D39D-13E7-0B34
ScanActivity RadioService::scanActivity() const noexcept
{
    return operations_.activity();
}

// uses-cert: stamp GOLD CB51-FA56-B34C-5A4F
void RadioService::forgetChip()
{
    window_.open();
    operations_.scans().drop();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD D0EA-345B-0F54-EFAE
void RadioService::forgetUnreachableChip(const RadioStatus& outcome)
{
    RadioHealth readings{};
    runner_.addReadings(readings);
    // A boot that failed already holds the chip in reset and keeps the band
    // it was asked for.
    if (isUnreachable(outcome) && readings.chip.run == ChipRun::Booted) {
        forgetChip();
    }
}

// uses-cert: stamp GOLD C01A-E1AB-6475-D834
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn() ? AnalogSupply::On
                                              : AnalogSupply::Off};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
