// uses-cert: stamp-file GOLD A795-B611-9FC6-2033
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

/// The store, checked through a buffer on the stack.
// uses-cert: stamp GOLD 4A8E-2399-F372-001C
StoreReport inspectOnce(const IFlashReader& flash)
{
    std::array<std::uint8_t, kStoreScratchBytes> scratch{};
    return inspectStore(flash, scratch);
}

}  // namespace

// uses-cert: stamp GOLD 7621-BDAB-0ACE-1380
RadioService::RadioService(const RadioParts& parts)
    : window_(parts.window),
      alive_(parts.alive),
      crystal_(parts.operations.calibration.settings),
      box_(inspectOnce(parts.flash)),
      hardware_(parts, box_),
      runner_(hardware_),
      operations_(hardware_, parts.operations)
{
    publish();
}

// uses-cert: stamp GOLD 63DB-2FE4-D22B-5944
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

// uses-cert: stamp GOLD B83C-7146-EA3D-0504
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

// uses-cert: stamp GOLD DC6E-AF1A-162B-30BA
RadioPublications RadioService::publications() const noexcept
{
    return runner_.publications();
}

// uses-cert: stamp GOLD 04B0-72FF-B9A6-D31A
RadioHealth RadioService::health() const
{
    return box_.health();
}

// uses-cert: stamp GOLD F67A-0F33-511F-60FB
RadioBrief RadioService::brief() const
{
    return box_.brief();
}

// uses-cert: stamp GOLD 2EA2-8463-D0A9-5DA4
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

// uses-cert: stamp GOLD 3F50-8F86-00A5-05B2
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

// uses-cert: stamp GOLD F3F2-2787-4312-AFE0
ScanActivity RadioService::scanActivity() const noexcept
{
    return operations_.activity();
}

// uses-cert: stamp GOLD BE76-3C2E-DE55-03C5
void RadioService::forgetChip()
{
    window_.open();
    operations_.scans().drop();
    // The state is forgotten even when the reset line fails: the caller
    // gets the outcome of its own command.
    static_cast<void>(runner_.run(command::Shutdown{}));
}

// uses-cert: stamp GOLD A229-7C37-E460-5661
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

// uses-cert: stamp GOLD 7F32-8074-8F13-99F6
void RadioService::publish()
{
    RadioHealth readings{.analog = window_.isOn() ? AnalogSupply::On
                                              : AnalogSupply::Off};
    runner_.addReadings(readings);
    readings.crystal = crystal_.current();
    box_.publish(readings);
}

}  // namespace radio
