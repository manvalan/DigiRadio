// uses-cert: stamp-file GOLD 2F3A-AA73-1B7A-3A07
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
// uses-cert: stamp GOLD 2FB3-BE4F-3CA4-8DE9
bool isUnreachable(const RadioStatus& outcome)
{
    return !outcome && (outcome.error() == RadioError::ChipMute ||
                        outcome.error() == RadioError::Bus);
}

/// Whether a command leaves the last failure as it is when it works.
// uses-cert: stamp GOLD 7BB2-F123-AD42-E4D7
bool isSideCommand(const RadioCommand& command)
{
    return std::holds_alternative<command::Refresh>(command) ||
           std::holds_alternative<command::Calibration>(command) ||
           std::holds_alternative<command::ChipProperty>(command) ||
           std::holds_alternative<command::AdvanceScan>(command);
}

/// Whether the command of a user takes the radio from a scan.
// uses-cert: stamp GOLD 9B70-CDB3-2002-691B
bool takesOver(const RadioCommand& command)
{
    return !isScanCommand(command) && !isSideCommand(command);
}

/// What a property command answered; empty for the other commands.
// uses-cert: stamp GOLD BE71-FE08-CE41-B374
std::optional<ChipAnswer> answerOf(const RadioCommand& command,
                                   const RadioOperations& operations)
{
    if (!std::holds_alternative<command::ChipProperty>(command)) {
        return std::nullopt;
    }
    return operations.propertyAnswer();
}

}  // namespace

// uses-cert: stamp GOLD D001-E5E9-E4A9-3616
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

// uses-cert: stamp GOLD BD97-DE2D-D957-084F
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
    return {outcome, box_.health(), calibration,
            answerOf(command, operations_)};
}

// uses-cert: stamp GOLD 1F93-0EF0-B212-4C93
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

// uses-cert: stamp GOLD 0AAA-0D5F-8E84-992D
RadioPublications RadioService::publications() const noexcept
{
    return runner_.publications();
}

// uses-cert: stamp GOLD 6FD2-BCC2-42B5-783F
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD 1B7A-FF4D-7EC9-D22C
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD 2A13-9CD8-6B70-F361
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

// uses-cert: stamp GOLD F648-1D9D-5619-05EA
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
    if (const auto* request = std::get_if<command::ChipProperty>(&command)) {
        return operations_.property(*request);
    }
    if (takesOver(command)) {
        operations_.scans().discard();
    }
    return runner_.run(command);
}

// uses-cert: stamp GOLD BA4E-34CB-2E6F-2CD3
ScanActivity RadioService::scanActivity() const noexcept
{
    return operations_.activity();
}

// uses-cert: stamp GOLD EE3D-30BC-E446-5FDA
void RadioService::forgetChip()
{
    window_.open();
    operations_.scans().drop();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD 62FF-7F0A-FC8B-05E9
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

// uses-cert: stamp GOLD 94A9-65CC-8249-8031
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn() ? AnalogSupply::On
                                              : AnalogSupply::Off};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
